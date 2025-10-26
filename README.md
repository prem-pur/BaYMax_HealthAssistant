# BaYMax Health Assistant

## Overview
BaYMax Health Assistant is an Arduino-based health monitoring and smart medicine dispensing system. It monitors weight, temperature, humidity, and door status, and triggers alarms when the medicine is due.

---

## Features
- Real-time weight measurement using **HX711 load cell**
- Temperature and humidity monitoring with **DHT11 sensor**
- Smart medicine dispensing with **ultrasonic door detection**
- Alarm system using a **buzzer**
- Time-based trigger using **DS3231 RTC**
- LCD display (16x2) to show health data and door status
- Serial interface to set alarm time and reset the system

---

## Hardware Required
- Arduino Uno or compatible board
- HX711 Load Cell & Weight Sensor
- DHT11 Temperature & Humidity Sensor
- DS3231 RTC Module
- 16x2 I2C LCD
- Ultrasonic Sensor (HC-SR04)
- Buzzer
- Jumper wires, breadboard, and power supply

---

## Wiring
- **HX711**: DT → 2, SCK → 3
- **DHT11**: Data → 4
- **Buzzer**: → 8
- **Ultrasonic**: TRIG → 11, ECHO → 12
- **LCD**: I2C SDA/SCL → A4/A5 (Uno)
- **RTC DS3231**: I2C SDA/SCL → A4/A5

---

## Usage
1. Open `BaYMax_HealthAssistant.ino` in Arduino IDE.
2. Install required libraries:
   - HX711
   - DHT sensor library
   - RTClib
   - LiquidCrystal_I2C
3. Upload code to the Arduino.
4. Open Serial Monitor to enter alarm trigger time in `HHMM` format.
5. Monitor LCD for weight, temperature, humidity, and door status.

### Serial Commands
- Set alarm: `HHMM` (e.g., `1430` → 2:30 PM)
- Reset system: `reset`

---

## License
This project is licensed under the MIT License.

