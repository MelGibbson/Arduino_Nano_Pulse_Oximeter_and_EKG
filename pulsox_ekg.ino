/*
Program do pomiaru tętna i saturacji krwi za pomocą MAX30102 oraz wyświetlania wykresu EKG.

oled pin | arduino pin
vcc        ->   5v
gnd        ->  gnd
sda        ->  a4
sdl        ->  a5
______________________
pulsox pin | arduino pin
gnd          ->  gnd
sda          ->  a4
sdl          ->  a5
vcc          ->  5v
________________________
ekg pin | arduino pin
3.3V      ->  3.3V
gnd       ->  gnd
output    ->  a0
sdn       ->  3.3V
______________________
button 
D2 -> gnd      
*/

#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include "MAX30105.h"

//KONFIGURACJA SPRZĘTU 
#define I2C_ADDRESS 0x3C
#define BUTTON_PIN 2
#define ECG_OUTPUT A0
#define SCREEN_WIDTH 128 
#define SCREEN_HEIGHT 64 
#define OLED_RESET -1 

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);
MAX30105 max30102;

// ZMIENNE GŁÓWNE (SYSTEMOWE) 
bool trybEKG = true; // true = pokazuje wykres EKG, false = 20-sekundowy pomiar z palca
bool ostatniStanPrzycisku = HIGH;

// ZMIENNE DLA EKG 
int xPos = 0;
int lastY = 32; 
unsigned long lastEcgSample = 0;
unsigned long lastScreenRefresh = 0;

// ZMIENNE ALGORYTMU MAX30102 
float ir_dc = 0, red_dc = 0;
float ir_ac = 0, red_ac = 0;
long lastBeatTime = 0;
bool beatDetected = false;
float threshold = 25.0; // Próg czułości

const unsigned long CZAS_POMIARU = 20000; // 20 sekund pomiaru
unsigned long startTime = 0;
float sumaBPM = 0, sumaSpO2 = 0;
int liczbaUderzen = 0; 
bool trwaPomiar = false;

// Funkcja rysująca pasek postępu
void rysujPasekGraficzny(int procent) {
  display.setTextSize(1);
  display.setCursor(0, 40);
  display.print("Postep: ");
  display.print(procent);
  display.print("%");

  // Rysujemy ramkę paska (x, y, szerokość, wysokość)
  display.drawRect(0, 50, 128, 12, WHITE); 
  
  // Wypełniamy środek w zależności od procentów
  int szerokoscWypelnienia = map(procent, 0, 100, 0, 124);
  display.fillRect(2, 52, szerokoscWypelnienia, 8, WHITE);
}

// Funkcja resetująca dane i odpalająca stoper na nowe 20s
void startNowyPomiar() {
  sumaBPM = 0; 
  sumaSpO2 = 0; 
  liczbaUderzen = 0;
  trwaPomiar = true;
  startTime = millis();
  lastScreenRefresh = millis();
  lastBeatTime = millis();
  max30102.clearFIFO();
  display.clearDisplay();
}

void setup() {
  Serial.begin(115200);
  pinMode(BUTTON_PIN, INPUT_PULLUP);

  Wire.begin();
  Wire.setClock(400000); // Szybkie odświeżanie ekranu graficznego

  if(!display.begin(SSD1306_SWITCHCAPVCC, I2C_ADDRESS)) {
    Serial.println(F("OLED fail"));
    for(;;);
  }
  display.clearDisplay();
  display.setTextColor(WHITE);

  display.setTextSize(1);
  display.setCursor(10, 20);
  display.println(F("Inicjalizacja..."));
  display.display();

  if (!max30102.begin(Wire, I2C_SPEED_FAST)) {
    display.clearDisplay();
    display.setCursor(0,0);
    display.println(F("Blad MAX30102!"));
    display.display();
    while (1);
  }
  max30102.setup(40, 4, 2, 100, 411, 4096); 

  // Wstępne napełnienie filtra
  for(int i=0; i<100; i++) {
    ir_dc = max30102.getIR();
    red_dc = max30102.getRed();
  }

  display.clearDisplay();
  display.setCursor(0,0);
  display.println(F("SYSTEM GOTOWY"));
  display.println(F("Kliknij D2 aby"));
  display.println(F("zmienic tryb."));
  display.display();
  delay(2000);
  display.clearDisplay();
}

void loop() {
  unsigned long currentTime = millis();

  // 1. OBSŁUGA PRZYCISKU (Przełączanie EKG <-> Pulsoksymetr)
  bool stanPrzycisku = digitalRead(BUTTON_PIN);
  if (stanPrzycisku == LOW && ostatniStanPrzycisku == HIGH) {
    delay(50); // Debouncing
    trybEKG = !trybEKG; // Zmiana trybu
    
    display.clearDisplay();
    if(trybEKG) {
      xPos = 0; // Przygotowanie wykresu EKG
    } else {
      startNowyPomiar(); // Uruchamia Twój algorytm 20s
    }
    display.display();
  }
  ostatniStanPrzycisku = stanPrzycisku;


  // 2. GŁÓWNA LOGIKA TRYBÓW
  if (trybEKG) {
    
    // TRYB EKG (Wykres Rysowany na Żywo)
    if (currentTime - lastEcgSample >= 10) {
      lastEcgSample = currentTime;
      
      int suroweEcg = analogRead(ECG_OUTPUT);
      int yPos = map(suroweEcg, 200, 800, 63, 0); 
      yPos = constrain(yPos, 0, 63); 

      if (xPos > 0) {
        display.drawLine(xPos - 1, lastY, xPos, yPos, WHITE);
      }
      
      lastY = yPos;
      xPos++;

      if (xPos >= SCREEN_WIDTH) {
        xPos = 0;
        display.clearDisplay();
      }
    }

    if (currentTime - lastScreenRefresh >= 40) {
      lastScreenRefresh = currentTime;
      display.display();
    }

  } else {
    
    // TRYB PULSOKSYMETR 
    if (trwaPomiar) {
      max30102.check(); 

      while (max30102.available()) {
        long ir_raw = max30102.getIR();
        long red_raw = max30102.getRed();
        max30102.nextSample();

        ir_dc = (ir_dc * 0.95) + (ir_raw * 0.05);
        red_dc = (red_dc * 0.95) + (red_raw * 0.05);
        float current_ir_ac = ir_raw - ir_dc;
        float current_red_ac = red_raw - red_dc;

        if (current_ir_ac > threshold && !beatDetected) {
          beatDetected = true;
          long timeDifference = currentTime - lastBeatTime;

          if (timeDifference > 300 && timeDifference < 1500) {
            float aktualneBPM = 60000.0 / timeDifference;
            
            ir_ac = current_ir_ac;
            red_ac = current_red_ac;
            float R = (red_ac / red_dc) / (ir_ac / ir_dc);
            float aktualneSpO2 = 110.0 - (25.0 * R);
            if (aktualneSpO2 > 99.0) aktualneSpO2 = 99.0;

            if (aktualneSpO2 > 50.0) {
              sumaBPM += aktualneBPM;
              sumaSpO2 += aktualneSpO2;
              liczbaUderzen++; 
            }
          }
          lastBeatTime = currentTime;
        }

        if (current_ir_ac < 0) {
          beatDetected = false; 
        }
      } 

      // Płynna aktualizacja ekranu w trakcie pomiaru (co 250ms)
      if (currentTime - lastScreenRefresh > 250) {
        lastScreenRefresh = currentTime;
        unsigned long uplynelo = currentTime - startTime;
        
        int postep = (uplynelo * 100) / CZAS_POMIARU;
        if (postep > 100) postep = 100;

        display.clearDisplay();
        display.setTextSize(2);
        display.setCursor(0, 0);
        display.println(F("POMIAR..."));
        
        display.setTextSize(1);
        display.setCursor(0, 25);
        display.print(F("Zlapane pulsy: ")); 
        display.print(liczbaUderzen);
        
        rysujPasekGraficzny(postep); // nowy, śliczny pasek!
        display.display();

        // Koniec czasu 20 sekund
        if (uplynelo >= CZAS_POMIARU) {
          trwaPomiar = false;
          display.clearDisplay();
          display.setTextSize(2);

          if (liczbaUderzen >= 5) {
            display.setCursor(0, 0);  display.println(F("WYNIK:"));
            display.setCursor(0, 25); display.print(F("BPM: "));  display.println((int)(sumaBPM / liczbaUderzen));
            display.setCursor(0, 45); display.print(F("SpO2:")); display.print((int)(sumaSpO2 / liczbaUderzen)); display.println(F("%"));
          } else {
            display.setCursor(0, 0);  display.println(F("BLAD!"));
            display.setTextSize(1);
            display.setCursor(0, 25); display.println(F("Palec uciekl lub"));
            display.setCursor(0, 35); display.println(F("zbyt mocny docisk."));
          }
          display.display();
        }
      }
    } 
    // Jeśli !trwaPomiar, ekran po prostu trzyma wyświetlony ostateczny wynik,
    // dopóki użytkownik nie naciśnie przycisku D2.
  }
}