# Pin Mapping Table

## 🔌 Microcontroller: VSD Squadron ULTRA

| Signal | ULTRA Pin | Connected To |
|--------|-----------|--------------|
| ADC CH0 | A0 | NTC Thermistor #1 |
| ADC CH1 | A1 | NTC Thermistor #2 |
| ADC CH2 | A2 | FSR402 + 10kΩ pull-down |
| GPIO5 | D5 | Active Buzzer |
| SDA | SDA | INA219 #1 & INA219 #2 |
| SCL | SCL | INA219 #1 & INA219 #2 |
| 3.3V | 3V3 | All Sensors VCC |
| GND | GND | Common Ground |

---

# 📡 I2C Device Addresses

| Device | I2C Address | Purpose |
|--------|------------|----------|
| INA219 Cell-1 | 0x40 | Cell 1 Voltage & Current Monitoring |
| INA219 Cell-2 | 0x41 | Cell 2 Voltage & Current Monitoring |

---

# 🔎 Hardware Overview

## Temperature Sensing
- 2 × 10kΩ NTC Thermistors
- Configured as voltage dividers
- Connected to ADC CH0 and ADC CH1

## Swelling Detection
- FSR402 force sensor
- Connected to ADC CH2
- 10kΩ pull-down resistor used

## Current & Voltage Monitoring
- 2 × INA219 modules
- I2C communication (SDA/SCL)
- 4.7kΩ pull-up resistors on I2C lines

## Alert Output
- Active buzzer
- Controlled via GPIO5
- 1kΩ series resistor

---

# ⚡ Power Configuration

- System Voltage: 3.3V
- All sensors powered from ULTRA 3V3 rail
- Common ground shared across:
  - Microcontroller
  - INA219 modules
  - Thermistors
  - FSR
  - Buzzer



- ADC channel assignments
- Temperature and swelling detection circuits
- Buzzer alert output
