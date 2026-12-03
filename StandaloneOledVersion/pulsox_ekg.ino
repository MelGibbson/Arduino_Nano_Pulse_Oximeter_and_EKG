/*
  Program for measuring heart rate (BPM) and blood oxygen saturation (SpO2)
  using the MAX30102 sensor and plotting a real-time ECG waveform via AD8232.

  OLED Pin   | Arduino Pin
  VCC       -> 5V
  GND       -> GND
  SDA       -> A4
  SCL       -> A5
  ______________________
  MAX30102   | Arduino Pin
  GND       -> GND
  SDA       -> A4
  SCL       -> A5
  VCC       -> 5V
  ________________________
  AD8232 ECG | Arduino Pin
  3.3V      -> 3.3V
  GND       -> GND
  OUTPUT    -> A0
  SDN       -> 3.3V
  ______________________
  Push Button
  D2        -> GND
*/

#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include "MAX30105.h"

// HARDWARE CONFIGURATION
#define I2C_ADDRESS 0x3C
#define BUTTON_PIN 2
#define ECG_OUTPUT A0
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET -1

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);
MAX30105 max30102;

// SYSTEM STATE VARIABLES
bool ecgMode = true; // true = live ECG waveform, false = 20-second pulse oximeter measurement
bool lastButtonState = HIGH;

// ECG PLOTTER VARIABLES
int xPos = 0;
int lastY = 32;
unsigned long lastEcgSample = 0;
unsigned long lastScreenRefresh = 0;

// MAX30102 ALGORITHM VARIABLES
float ir_dc = 0, red_dc = 0;
float ir_ac = 0, red_ac = 0;
long lastBeatTime = 0;
bool beatDetected = false;
float threshold = 25.0; // Beat detection sensitivity threshold

const unsigned long MEASUREMENT_DURATION = 20000; // 20-second measurement window
unsigned long startTime = 0;
float totalBPM = 0, totalSpO2 = 0;
int beatCount = 0;
bool isMeasuring = false;

// Draws the graphical progress bar on the OLED display
void drawProgressBar(int percent) {
  display.setTextSize(1);
  display.setCursor(0, 40);
  display.print(F("Progress: "));
  display.print(percent);
  display.print(F("%"));

  // Draw outer frame (x, y, width, height)
  display.drawRect(0, 50, 128, 12, WHITE);

  // Fill inner bar proportionally to completion percentage
  int fillWidth = map(percent, 0, 100, 0, 124);
  display.fillRect(2, 52, fillWidth, 8, WHITE);
}

// Resets accumulators and starts a new 20-second measurement timer
void startNewMeasurement() {
  totalBPM = 0;
  totalSpO2 = 0;
  beatCount = 0;
  isMeasuring = true;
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
  Wire.setClock(400000); // Fast 400 kHz I2C for smooth OLED refresh

  if (!display.begin(SSD1306_SWITCHCAPVCC, I2C_ADDRESS)) {
    Serial.println(F("OLED initialization failed"));
    for (;;);
  }
  display.clearDisplay();
  display.setTextColor(WHITE);

  display.setTextSize(1);
  display.setCursor(10, 20);
  display.println(F("Initializing..."));
  display.display();

  if (!max30102.begin(Wire, I2C_SPEED_FAST)) {
    display.clearDisplay();
    display.setCursor(0, 0);
    display.println(F("MAX30102 Error!"));
    display.display();
    while (1);
  }
  max30102.setup(40, 4, 2, 100, 411, 4096);

  // Pre-seed the DC baseline filter
  for (int i = 0; i < 100; i++) {
    ir_dc = max30102.getIR();
    red_dc = max30102.getRed();
  }

  display.clearDisplay();
  display.setCursor(0, 0);
  display.println(F("SYSTEM READY"));
  display.println(F("Press D2 to"));
  display.println(F("switch mode."));
  display.display();
  delay(2000);
  display.clearDisplay();
}

void loop() {
  unsigned long currentTime = millis();

  // 1. BUTTON HANDLING (Toggle ECG <-> Pulse Oximeter)
  bool buttonState = digitalRead(BUTTON_PIN);
  if (buttonState == LOW && lastButtonState == HIGH) {
    delay(50); // Debounce delay
    ecgMode = !ecgMode;

    display.clearDisplay();
    if (ecgMode) {
      xPos = 0; // Reset ECG waveform cursor
    } else {
      startNewMeasurement(); // Start 20-second SpO2/BPM measurement
    }
    display.display();
  }
  lastButtonState = buttonState;

  // 2. MAIN OPERATING MODES
  if (ecgMode) {

    // ECG MODE (Live Scrolling Waveform)
    if (currentTime - lastEcgSample >= 10) {
      lastEcgSample = currentTime;

      int rawEcg = analogRead(ECG_OUTPUT);
      int yPos = map(rawEcg, 200, 800, 63, 0);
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

    // PULSE OXIMETER MODE
    if (isMeasuring) {
      max30102.check();

      while (max30102.available()) {
        long ir_raw = max30102.getIR();
        long red_raw = max30102.getRed();
        max30102.nextSample();

        // Exponential moving average (EMA) filter to separate DC and AC components
        ir_dc = (ir_dc * 0.95) + (ir_raw * 0.05);
        red_dc = (red_dc * 0.95) + (red_raw * 0.05);
        float current_ir_ac = ir_raw - ir_dc;
        float current_red_ac = red_raw - red_dc;

        if (current_ir_ac > threshold && !beatDetected) {
          beatDetected = true;
          long timeDifference = currentTime - lastBeatTime;

          // Accept physiological heart rates between 40 BPM (1500 ms) and 200 BPM (300 ms)
          if (timeDifference > 300 && timeDifference < 1500) {
            float currentBPM = 60000.0 / timeDifference;

            ir_ac = current_ir_ac;
            red_ac = current_red_ac;
            float R = (red_ac / red_dc) / (ir_ac / ir_dc);
            float currentSpO2 = 110.0 - (25.0 * R);
            if (currentSpO2 > 99.0) currentSpO2 = 99.0;

            if (currentSpO2 > 50.0) {
              totalBPM += currentBPM;
              totalSpO2 += currentSpO2;
              beatCount++;
            }
          }
          lastBeatTime = currentTime;
        }

        if (current_ir_ac < 0) {
          beatDetected = false;
        }
      }

      // Smooth UI update during measurement (every 250 ms)
      if (currentTime - lastScreenRefresh > 250) {
        lastScreenRefresh = currentTime;
        unsigned long elapsed = currentTime - startTime;

        int progress = (elapsed * 100) / MEASUREMENT_DURATION;
        if (progress > 100) progress = 100;

        display.clearDisplay();
        display.setTextSize(2);
        display.setCursor(0, 0);
        display.println(F("MEASURING"));

        display.setTextSize(1);
        display.setCursor(0, 25);
        display.print(F("Detected beats: "));
        display.print(beatCount);

        drawProgressBar(progress);
        display.display();

        // End of 20-second measurement window
        if (elapsed >= MEASUREMENT_DURATION) {
          isMeasuring = false;
          display.clearDisplay();
          display.setTextSize(2);

          if (beatCount >= 5) {
            display.setCursor(0, 0);  display.println(F("RESULT:"));
            display.setCursor(0, 25); display.print(F("BPM: "));  display.println((int)(totalBPM / beatCount));
            display.setCursor(0, 45); display.print(F("SpO2:")); display.print((int)(totalSpO2 / beatCount)); display.println(F("%"));
          } else {
            display.setCursor(0, 0);  display.println(F("ERROR!"));
            display.setTextSize(1);
            display.setCursor(0, 25); display.println(F("Finger moved or"));
            display.setCursor(0, 35); display.println(F("pressure too high."));
          }
          display.display();
        }
      }
    }
    // When !isMeasuring, the screen holds the final result until D2 is pressed again
  }
}
