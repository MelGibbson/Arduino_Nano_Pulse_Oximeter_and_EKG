/*
  Raw Data Acquisition Firmware for LabVIEW (Pulse Oximeter + ECG)
  Streams formatted CSV sensor packets over Serial (115200 baud) for real-time
  signal processing and visualization in LabVIEW.

  Hardware Connections (Arduino Nano):
  - MAX30102: SDA -> A4, SCL -> A5, VCC -> 5V (or 3.3V), GND -> GND
  - AD8232:   OUTPUT -> A0, 3.3V -> 3.3V, GND -> GND
  - Button:   D2 -> GND (uses internal INPUT_PULLUP)

  Serial Packet Protocol (115200 baud):
  - Pulse Oximeter mode: "1,<IR_raw>,<RED_raw>\n"
  - ECG mode:            "2,<ECG_raw>,0\n"
*/

#include <Wire.h>
#include "MAX30105.h"

#define BUTTON_PIN 2
#define ECG_PIN A0

MAX30105 max30102;

// Operating modes: 0 = standby, 1 = pulse oximeter, 2 = ECG
int operatingMode = 0;

// Push button state & double-click detection variables
bool lastButtonState = HIGH;
unsigned long pressTime = 0;
int clickCount = 0;
const unsigned long DOUBLE_CLICK_TIMEOUT = 400; // Max interval between clicks (ms)
const unsigned long DEBOUNCE_DELAY = 50;        // Contact debounce threshold (ms)
unsigned long lastStateChangeTime = 0;

// ECG sampling timer variables
unsigned long lastEcgSampleTime = 0;
const int ECG_SAMPLE_INTERVAL = 10; // 10 ms interval (100 Hz sampling rate)

void setup() {
  Serial.begin(115200);
  pinMode(BUTTON_PIN, INPUT_PULLUP);
  pinMode(ECG_PIN, INPUT);

  Wire.begin();

  // Initialize MAX30102 pulse oximeter sensor
  if (!max30102.begin(Wire, I2C_SPEED_STANDARD)) {
    // Halt execution if the sensor is not detected
    while (1);
  }

  // Configure MAX30102 (LED brightness, sample average, mode, sample rate, pulse width, ADC range)
  max30102.setup(40, 4, 2, 100, 411, 4096);
}

void loop() {
  // 1. BUTTON HANDLING (Single click = Pulse Oximeter, Double click = ECG, Any click = Stop)
  bool currentButtonState = digitalRead(BUTTON_PIN);

  // Detect falling edge with software debouncing
  if (currentButtonState == LOW && lastButtonState == HIGH && (millis() - lastStateChangeTime > DEBOUNCE_DELAY)) {
    lastStateChangeTime = millis();

    if (operatingMode != 0) {
      // Stop any active measurement on button press
      operatingMode = 0;
      clickCount = 0;
    } else {
      // Count clicks while in standby mode
      if (clickCount == 0) {
        pressTime = millis();
        clickCount = 1;
      } else if (millis() - pressTime < DOUBLE_CLICK_TIMEOUT) {
        clickCount = 2; // Fast second click detected
      }
    }
  }
  lastButtonState = currentButtonState;

  // Evaluate click count to switch operating mode
  if (operatingMode == 0 && clickCount == 1 && (millis() - pressTime > DOUBLE_CLICK_TIMEOUT)) {
    operatingMode = 1;     // Start pulse oximeter mode
    clickCount = 0;
    max30102.clearFIFO();  // Flush stale sensor samples
  }

  if (operatingMode == 0 && clickCount == 2) {
    operatingMode = 2;     // Start ECG mode
    clickCount = 0;
  }

  // 2. DATA ACQUISITION & SERIAL STREAMING FOR LABVIEW
  if (operatingMode == 1) {
    // Pulse Oximeter Mode
    max30102.check();
    while (max30102.available()) {
      long ir_raw = max30102.getIR();   // Infrared LED raw value
      long red_raw = max30102.getRed(); // Red LED raw value
      max30102.nextSample();

      // Format CSV packet for LabVIEW: "1,IR,RED"
      Serial.print("1,");
      Serial.print(ir_raw);
      Serial.print(",");
      Serial.println(red_raw);
    }
  } 
  else if (operatingMode == 2) {
    // ECG Mode
    if (millis() - lastEcgSampleTime >= ECG_SAMPLE_INTERVAL) {
      lastEcgSampleTime = millis();
      int ecg_raw = analogRead(ECG_PIN);

      // Format CSV packet for LabVIEW: "2,ECG,0"
      Serial.print("2,");
      Serial.print(ecg_raw);
      Serial.println(",0");
    }
  }
}
