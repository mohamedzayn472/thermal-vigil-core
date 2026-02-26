# Edge vs Cloud Architecture

## Overview
All safety-critical decisions are made **at the edge** on VSDSquadron ULTRA.
The cloud dashboard is used only for visualization and logging — never for alert control.

---

## Architecture Split

```text
┌─────────────────────────────────────────────┐
│              EDGE (VSDSquadron ULTRA)       │
│                                             │
│  ✅ Sensor sampling (every 2s)              │
│  ✅ NTC → Temperature conversion            │
│  ✅ FSR402 → Swelling % computation         │
│  ✅ Moving average filtering                │
│  ✅ Thermal fingerprint tracking            │
│  ✅ Alert fusion (GREEN/YELLOW/ORANGE/RED)  │
│  ✅ LED + Buzzer control                    │
│  ✅ Time-to-critical prediction             │
│  ✅ Hysteresis (no alert flicker)           │
└─────────────────┬───────────────────────────┘
                  │ WiFi
        ┌─────────┴──────────┐
        │ MQTT (immediate)   │ ← ORANGE / RED alerts
        │ HTTP (every 30s)   │ ← Normal data
        └─────────┬──────────┘
                  │
┌─────────────────▼───────────────────────────────────────┐
│                    CLOUD DASHBOARD                     │
│                                                        │
│  📊 Thermal Heatmap (Cell 1 & Cell 2)                  │
│  📊 Swelling Bar Chart (FSR %)                         │
│  📊 Divergence Trend Graph (°C Difference)             │
│  📊 Fingerprint Health Gauges (Per Cell SOH)           │
│  📊 Real-Time Voltage Display (V)                      │
│  📊 Real-Time Current Monitoring (mA)                  │
│  📊 Real-Time Power Consumption (mW)                   │
│  📈 SOH (State of Health) Tracker                      │  
│  🔔 Alert History Log (GREEN/YELLOW/ORANGE/RED)        │
│  💾 CSV Download & Reset Controls                      │
└─────────────────────────────────────────────────────────┘
---

## Why Edge-First?

| Concern | Edge | Cloud |
|---------|------|-------|
| Latency | ✅ <1ms | ❌ 100ms–2s |
| WiFi failure | ✅ Works offline | ❌ Fails |
| Alert reliability | ✅ Always active | ❌ Network dependent |
| Power efficiency | ✅ Deep sleep capable | ❌ Always-on needed |
| Data privacy | ✅ Local processing | ⚠️ Data leaves device |

---

## Data Flow

### Normal Operation (GREEN / YELLOW)
```text
Sensors → Edge Processing → Alert Level → LED/Buzzer
                                       → HTTP JSON (every 30s) → Dashboard
```

### Critical Alert (ORANGE / RED)
```text
Sensors → Edge Processing → Alert Level → LED/Buzzer (immediate)
                                       → MQTT Publish (immediate) → Dashboard
```

---

## JSON Payload (~2KB)

```json
{
  "timestamp": "2026-02-26T11:00:00",
  "cell1": { "temp": 38.2, "voltage": 3.85 },
  "cell2": { "temp": 42.5, "voltage": 3.79 },
  "cell3": { "temp": 39.1, "voltage": 3.82 },
  "cell4": { "temp": 38.8, "voltage": 3.80 },
  "td": 4.3,
  "swelling_percent": 23.5,
  "fingerprint_deviation": 9.2,
  "alert_state": "YELLOW",
  "time_to_critical_min": 45
}
```

---

## Cloud Stack

| Layer | Technology | Purpose |
|-------|-----------|---------|
| Backend | Flask (Python) | API server + MQTT subscriber |
| Frontend | Chart.js | Real-time dashboard charts |
| Time-series DB | InfluxDB | Store sensor history |
| Message Broker | MQTT (Mosquitto) | Real-time critical alerts |
| Transport | HTTP REST | Normal 30s data push |

---

## Deep Sleep Mode (Future Scope)

When all cells are GREEN for extended period:
```text
Active sampling (2s) → GREEN for 5 min → Light sleep (10s cycle)
                     → YELLOW/ORANGE/RED → Wake immediately → Full sampling
```
