# 🔋 Battery Safety Monitor
### Thermal & Swelling-Based Early Warning System for Li-ion Battery Packs

[![License: MIT](https://img.shields.io/badge/License-MIT-yellow.svg)](https://opensource.org/licenses/MIT)
[![Platform: RISC-V](https://img.shields.io/badge/Platform-RISC--V-blue)](https://riscv.org/)
[![MCU: VSDSquadron ULTRA](https://img.shields.io/badge/MCU-VSDSquadron%20ULTRA-green)]()
[![Status: Active](https://img.shields.io/badge/Status-Active-brightgreen)]()

---

## 🚨 The Problem

Conventional Battery Management Systems (BMS) detect thermal runaway **only 5–10 minutes before catastrophic failure** — far too late for safe intervention in many deployment scenarios (EVs, energy storage, industrial equipment).

---

## ✅ The Solution

A **3-layer, multi-modal early warning system** that fuses thermal fingerprinting, mechanical swelling detection, and temperature divergence analysis to deliver graduated, actionable warnings far ahead of any failure event.

| Detection Layer | Warning Lead Time | Trigger Condition |
|---|---|---|
| 🔵 **Thermal Fingerprint** | **2–3 weeks** | Cell degradation deviation > 10% |
| 🟡 **Mechanical Swelling** | **5+ hours** | Pressure > 20% above baseline |
| 🔴 **Temperature Divergence** | **10–15 minutes** | Cell-to-cell ΔT > 3°C |
| ⚠️ **Critical Threshold** | **Immediate** | Temp > 55°C AND swelling > 60% |

---

## 🏗️ System Architecture

```
        2S Li-ion Battery Pack (18650 × 2)
                       │
        ┌──────────────┴──────────────┐
        │                             │
    INA219 #1                    INA219 #2
(Cell 1 V / I)              (Cell 2 V / I)
        │                             │
        └──────────── I²C Bus ────────┘
                          │
             VSDSquadron ULTRA (THEJAS32)
              RISC-V RV32IM @ 100 MHz
                          │
        ┌─────────────────┼──────────────────┐
        │                 │                  │
     NTC #1            NTC #2         Edge Processing
  (ADC CH0)          (ADC CH1)   (Filter + Fusion Logic)
                                             │
                                    Alert Output
                               (LED + Buzzer + MQTT/HTTP)

Protection: 2S BMS Module → OVP / UVP / OCP
```

---

## 🔧 Hardware

### Bill of Materials

| Component | Qty | Interface | Role |
|---|---|---|---|
| VSDSquadron ULTRA (THEJAS32 RISC-V) | 1 | USB-C | Edge compute + WiFi/BLE |
| DS18B20 Waterproof Temp Sensor | 8 (2/cell) | 1-Wire (GPIO4) | ±0.5°C cell temperature |
| FSR402 Force Sensor | 4 (inter-cell) | ADS1015 ADC | Swelling pressure detection |
| ADS1015 12-bit I²C ADC | 1 | I²C (SDA/SCL) | Reads FSR402 array |
| 2S BMS Protection Module | 1 | In-line | OVP / UVP / OCP |
| INA219 Current/Voltage Sensor | 2 | I²C | Per-cell V + I monitoring |
| RGB LED | 1 | GPIO 1–3 | Visual alert indicator |
| Buzzer | 1 | GPIO 0 | Audible alert |
| 3.3V Regulator | 1 | Power rail | Sensor power supply |

### Pin Mapping

```
GPIO4       → DS18B20 Data (4.7 kΩ pull-up to 3.3V)
I2C0_SDA    → ADS1015 SDA + INA219 SDA
I2C0_SCL    → ADS1015 SCL + INA219 SCL
GPIO0       → Buzzer
GPIO1       → LED Red
GPIO2       → LED Green
GPIO3       → LED Orange
WiFi        → HTTP (telemetry) / MQTT (alerts)
```

---

## 💻 Firmware

### Sampling Loop (Every 2 Seconds)

```
Step 1  →  Read 8× DS18B20 temperatures → compute cellAvgTemp[n]
Step 2  →  Read 4× FSR402 via ADS1015 → compute swelling % vs baseline
Step 3  →  Read 2× INA219 → log per-cell voltage + current
Step 4  →  Compare thermal fingerprint → compute deviation %
Step 5  →  Run fusion algorithm → assign alert level + timeToCritical
Step 6  →  Trigger local LED / Buzzer
Step 7  →  Publish JSON to cloud (MQTT if critical, HTTP every 30s)
```

### Alert Fusion Logic

| State | Colour | Condition |
|---|---|---|
| Normal | 🟢 GREEN | All metrics within baseline |
| Advisory | 🟡 YELLOW | Swelling > 20% **OR** ΔT > 3°C **OR** fingerprint deviation > 10% |
| Warning | 🟠 ORANGE | Swelling > 40% **OR** ΔT > 5°C |
| Critical | 🔴 RED | Temp > 55°C **AND** Swelling > 60% |

> **Hysteresis** is applied on all thresholds to prevent alert flicker.

---

## 📡 Data & Cloud Stack

### JSON Telemetry Payload

```json
{
  "timestamp": "2026-02-26T09:22:00Z",
  "cell1": {
    "temp": 38.2,
    "voltage": 3.85,
    "current": 2.1
  },
  "cell2": {
    "temp": 42.5,
    "voltage": 3.79,
    "current": 2.3
  },
  "td": 4.3,
  "swelling_percent": 23,
  "fingerprint_deviation": 9.2,
  "alert_state": "YELLOW",
  "time_to_critical_min": 45
}
```

- **Critical alerts** → MQTT broker (immediate push)
- **Normal telemetry** → HTTP POST every 30 seconds (~2 KB/payload)

### Cloud Dashboard Stack

| Layer | Technology |
|---|---|
| Backend API | Flask (Python) |
| Frontend | Chart.js |
| Time-Series DB | InfluxDB |
| Message Broker | MQTT |

---

## 📁 Repository Structure

```
battery-safety-monitor/
├── firmware/
│   ├── main.c                  # Main sampling loop
│   ├── ds18b20.c / .h          # 1-Wire temp sensor driver
│   ├── ads1015.c / .h          # I²C ADC driver (FSR402)
│   ├── ina219.c  / .h          # I²C current/voltage driver
│   ├── fusion.c  / .h          # Multi-layer alert logic
│   └── wifi_mqtt.c / .h        # Cloud communication
├── dashboard/
│   ├── app.py                  # Flask backend
│   ├── templates/
│   │   └── index.html          # Chart.js frontend
│   └── influx_writer.py        # InfluxDB ingestion
├── hardware/
│   ├── schematic.pdf           # Full circuit schematic
│   └── bom.csv                 # Bill of materials
├── docs/
│   └── architecture.md         # Detailed system design
├── LICENSE
└── README.md
```

---

## 🚀 Getting Started

### Prerequisites

- VSDSquadron ULTRA development board
- RISC-V GCC toolchain (`riscv32-unknown-elf-gcc`)
- Python 3.9+ (for cloud dashboard)
- InfluxDB 2.x + Mosquitto MQTT broker

### Firmware Build & Flash

```bash
# Clone the repository
git clone https://github.com/your-username/battery-safety-monitor.git
cd battery-safety-monitor/firmware

# Build
make all

# Flash via USB-C
make flash
```

### Dashboard Setup

```bash
cd dashboard
pip install -r requirements.txt

# Configure your InfluxDB + MQTT credentials
cp config.example.yaml config.yaml

# Run
python app.py
```

---

## 🧠 Why VSDSquadron ULTRA?

The THEJAS32 RISC-V core was chosen for this application because it supports the full range of required interfaces natively (GPIO, I²C, 1-Wire, ADC), includes built-in WiFi/BLE for both HTTP telemetry and MQTT alerting, runs at 100 MHz — fast enough for real-time multi-sensor fusion without a co-processor — and supports deep sleep modes for power-constrained deployments. Critically, all alert decisions are made **on-device**: cloud connectivity enhances visibility but is never a dependency for safety-critical outputs.

---

## 📊 Key Performance Targets

| Metric | Target |
|---|---|
| Sampling interval | 2 seconds |
| Temperature accuracy | ±0.5°C (DS18B20) |
| Earliest warning lead time | 2–3 weeks (fingerprint) |
| Alert-to-output latency | < 1 second (local) |
| Cloud push latency (critical) | < 2 seconds (MQTT) |
| Telemetry payload size | ~2 KB per cycle |

---


## 📄 License

This project is licensed under the MIT License — see the [LICENSE](LICENSE) file for details.

---

## ⚠️ Safety Disclaimer

This system is a **supplementary early-warning aid** and does not replace a certified Battery Management System or professional electrical safety review. Always follow local regulations and manufacturer guidelines when working with Li-ion battery packs.
