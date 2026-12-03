# Arduino Nano Pulse Oximeter & EKG Monitor

Dual-mode biomedical signal monitor built on an **Arduino Nano** using a **MAX30102** optical pulse oximeter sensor, an **AD8232** single-lead EKG module, and a **1" (128×64) SSD1306 OLED** display. A single push button toggles between a live scrolling EKG waveform and a 20-second heart rate (BPM) and blood oxygen (SpO2) measurement.

## Features

- **Real-Time EKG Plotter:** Samples the AD8232 analog output at 100 Hz (10 ms intervals) and renders a continuous scrolling waveform on the OLED at 25 FPS over 400 kHz I2C.
- **20-Second Pulse Oximeter Mode:** Computes heart rate (BPM) and SpO2 directly on the microcontroller using an exponential moving average (EMA) filter to isolate AC pulsatile components from DC baselines, paired with threshold-based beat detection and R-ratio SpO2 calculation.
- **Custom OLED UI & Error Handling:** Features a graphical progress bar, live detected-beat counter during measurement, final result summary screen, and automatic error reporting if finger contact is lost or unstable (< 5 valid beats detected).
- **Single-Button Mode Switching:** Debounced tactile button on pin `D2` switches cleanly between EKG mode and pulse oximeter mode.

## Hardware & Wiring

### Components
- Arduino Nano (ATmega328P)
- MAX30102 Pulse Oximeter & Heart-Rate Sensor Module
- AD8232 Single-Lead Heart Rate Monitor Module + Electrode Pads
- 1" (128×64) SSD1306 I2C OLED Display (I2C address `0x3C`)
- Momentary Push Button

### Pinout

| Component | Module Pin | Arduino Nano Pin | Notes |
| :--- | :--- | :--- | :--- |
| **MAX30102** | `VIN` | `5V` | Check breakout regulator (3.3V or 5V) |
| **MAX30102** | `SDA` / `SCL` | `A4` / `A5` | Shared 400 kHz I2C bus |
| **SSD1306 OLED** | `VCC` | `3.3V` or `5V` | I2C address `0x3C` |
| **SSD1306 OLED** | `SDA` / `SCL` | `A4` / `A5` | Shared 400 kHz I2C bus |
| **AD8232 EKG** | `3.3V` | `3.3V` | Recommended operating voltage |
| **AD8232 EKG** | `OUTPUT` | `A0` | Analog EKG waveform signal |
| **Push Button** | `Signal` | `D2` | Configured with internal `INPUT_PULLUP` |
| **All Modules** | `GND` | `GND` | Common ground |

## Required Libraries

Install the following libraries via the Arduino IDE Library Manager:
- **Adafruit GFX Library**
- **Adafruit SSD1306**
- **SparkFun MAX3010x Pulse and Proximity Sensor Library** (`MAX30105.h`)

## Getting Started

1. Connect the sensors, OLED display, and push button to the Arduino Nano according to the wiring table above.
2. Install the required libraries in the Arduino IDE.
3. Open `pulsox_ekg.ino`, select **Arduino Nano** under **Tools → Board**, and upload the firmware.
4. Once `SYSTEM READY` appears on the screen, press the button on **D2** at any time to switch between the live EKG waveform and the 20-second SpO2/BPM measurement.

## Disclaimer

> **Educational Use Only:** This project is an open-source hardware and embedded signal-processing prototype created for educational and demonstration purposes. It is **not** a certified medical device and must not be used for medical diagnosis or clinical monitoring.
