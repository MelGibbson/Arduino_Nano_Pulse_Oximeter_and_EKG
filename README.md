# Arduino_Nano_Pulse_Oximeter_and_EKG
Arduino Nano pulse oximeter and EKG monitor using the MAX30102, AD8232, and a 1" OLED UI.
# Pulsoksymetr i Monitor EKG na Arduino Nano

Dwutrybowy monitor sygnałów biomedycznych zbudowany w oparciu o płytkę **Arduino Nano**, optyczny czujnik pulsoksymetru **MAX30102**, jednoodprowadzeniowy moduł EKG **AD8232** oraz wyświetlacz **OLED SSD1306 1" (128×64)**. Pojedynczy przycisk pozwala przełączać się między wykresem EKG rysowanym na żywo a 20-sekundowym pomiarem tętna (BPM) oraz saturacji krwi (SpO2).

## Funkcje

- **Wykres EKG w czasie rzeczywistym:** Próbkuje wyjście analogowe modułu AD8232 z częstotliwością 100 Hz (co 10 ms) i rysuje płynny, przewijany wykres na ekranie OLED z odświeżaniem 25 FPS przez magistralę I2C 400 kHz.
- **20-sekundowy tryb pulsoksymetru:** Oblicza tętno (BPM) oraz poziom SpO2 bezpośrednio na mikrokontrolerze za pomocą wykładniczego filtra średniej ruchomej (EMA) oddzielającego składową zmienną (AC) od stałej (DC), połączonego z progową detekcją uderzeń serca i wyznaczaniem współczynnika R.
- **Własny interfejs OLED i obsługa błędów:** Zawiera graficzny pasek postępu, licznik wykrytych uderzeń serca w trakcie pomiaru, ekran podsumowania wyników oraz automatyczny komunikat błędu w przypadku utraty lub niestabilnego kontaktu palca z czujnikiem (< 5 poprawnych uderzeń).
- **Przełączanie trybów jednym przyciskiem:** Przycisk na pinie `D2` z programową eliminacją drgań styków (debouncing) pozwala na szybkie przełączanie między trybem EKG a pomiarem pulsoksymetrycznym.

## Sprzęt i schemat połączeń

### Komponenty
- Arduino Nano (ATmega328P)
- Moduł pulsoksymetru i czujnika tętna MAX30102
- Jednoodprowadzeniowy moduł EKG AD8232 + elektrody pomiarowe
- Wyświetlacz OLED I2C SSD1306 1" (128×64, adres I2C `0x3C`)
- Przycisk chwilowy (tact switch)

### Wyprowadzenia (Pinout)

| Komponent | Pin modułu | Pin Arduino Nano | Uwagi |
| :--- | :--- | :--- | :--- |
| **MAX30102** | `VIN` | `5V` | Sprawdzić stabilizator na płytce modułu (3.3V lub 5V) |
| **MAX30102** | `SDA` / `SCL` | `A4` / `A5` | Wspólna magistrala I2C 400 kHz |
| **OLED SSD1306** | `VCC` | `3.3V` lub `5V` | Adres I2C `0x3C` |
| **OLED SSD1306** | `SDA` / `SCL` | `A4` / `A5` | Wspólna magistrala I2C 400 kHz |
| **EKG AD8232** | `3.3V` | `3.3V` | Zalecane napięcie zasilania modułu |
| **EKG AD8232** | `OUTPUT` | `A0` | Analogowy sygnał wyjściowy EKG |
| **Przycisk** | `Sygnał` | `D2` | Skonfigurowany z wewnętrznym `INPUT_PULLUP` |
| **Wszystkie moduły** | `GND` | `GND` | Wspólna masa układu |

## Wymagane biblioteki

Zainstaluj poniższe biblioteki za pomocą Menedżera Bibliotek (Library Manager) w Arduino IDE:
- **Adafruit GFX Library**
- **Adafruit SSD1306**
- **SparkFun MAX3010x Pulse and Proximity Sensor Library** (`MAX30105.h`)

## Uruchomienie

1. Podłącz czujniki, wyświetlacz OLED oraz przycisk do Arduino Nano zgodnie z powyższą tabelą połączeń.
2. Zainstaluj wymagane biblioteki w środowisku Arduino IDE.
3. Otwórz plik `pulsox_ekg.ino`, wybierz płytkę **Arduino Nano** w menu **Narzędzia → Płytka** i wgraj program.
4. Gdy na ekranie pojawi się komunikat `SYSTEM GOTOWY`, naciśnij przycisk podłączony do pinu **D2**, aby w dowolnym momencie przełączać się między wykresem EKG na żywo a 20-sekundowym pomiarem SpO2/BPM.

## Zastrzeżenie

> **Wyłącznie do celów edukacyjnych:** Projekt jest prototypem sprzętowo-programowym stworzonym w celach edukacyjnych i demonstracyjnych. Urządzenie **nie jest** certyfikowanym wyrobem medycznym i nie może być wykorzystywane do diagnozy medycznej ani monitorowania stanu zdrowia pacjentów.
