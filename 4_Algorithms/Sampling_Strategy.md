# Sampling Strategy

## Overview
The VSDSquadron ULTRA samples all sensors every **2 seconds** over a continuous loop.
All processing happens at the edge — no cloud dependency for alert decisions.

---

## Sensor Sampling

| Sensor | Type | Sample Rate | Interface |
|--------|------|-------------|-----------|
| NTC Thermistor ×8 | Temperature | Every 2s | ADS1015 #1 via I²C (0x48) |
| FSR402 ×4 | Swelling Pressure | Every 2s | ADS1015 #2 via I²C (0x49) |

---

## Sampling Cycle (Every 2 Seconds)

```text
START
  │
  ├── Step 1 → Read 8× NTC via ADS1015 #1 (AIN0–AIN3 × 2 chips)
  │            Convert ADC value → Resistance → °C (Steinhart-Hart)
  │            Compute cellAvgTemp = avg of 2 sensors per cell[1]
  │
  ├── Step 2 → Read 4× FSR402 via ADS1015 #2 (AIN0–AIN3)
  │            Convert ADC value → Voltage → Swelling %
  │
  ├── Step 3 → Compute temperature divergence
  │            tempDivergence = max(cellAvgTemp) − min(cellAvgTemp)
  │
  ├── Step 4 → Update thermal fingerprint deviation per cell
  │
  ├── Step 5 → Run fusion algorithm → assign alert level
  │
  ├── Step 6 → Trigger local alerts (LED + Buzzer)
  │
  └── Step 7 → Send JSON to cloud
               (MQTT if ORANGE/RED, HTTP every 30s if GREEN/YELLOW)
```

---

## NTC ADC → Temperature Conversion

```c
float adcToTemp(int16_t adcVal) {
    float voltage    = adcVal * (3.3f / 32768.0f);
    float resistance = 10000.0f * voltage / (3.3f - voltage);
    float tempK      = 1.0f / (log(resistance / 10000.0f) / 3950.0f
                       + 1.0f / 298.15f);
    return tempK - 273.15f;  // °C
}
```

---

## FSR ADC → Swelling % Conversion

```c
float adcToSwelling(int16_t adcVal, float baseline) {
    float voltage = adcVal * (3.3f / 32768.0f);
    if (baseline <= 0) return 0.0f;
    return ((voltage - baseline) / baseline) * 100.0f;
}
```

---

## Baseline Learning
- On boot, the system samples all sensors for the **first 30 seconds**
- Average readings stored as `swellingBaseline[4]` and `thermalFingerprint[4]`
- All swelling % and fingerprint deviations calculated relative to this baseline

---

## Timing Summary

| Event | Interval |
|-------|----------|
| Sensor sampling | Every 2 seconds |
| Baseline learning | First 30 seconds on boot |
| Cloud HTTP send | Every 30 seconds |
| Cloud MQTT send | Immediately on ORANGE / RED |
