# Filtering Method

## Overview
Raw ADC readings from NTC and FSR402 sensors contain noise.
Two filtering techniques are applied before alert computation.

---

## 1. Moving Average Filter (Temperature)

Applied to each NTC reading to smooth out ADC noise.

```c
#define FILTER_SIZE 5

float tempBuffer[FILTER_SIZE] = {0};[1]
int   filterIndex = 0;

float movingAvg(float newVal, float* buf) {
    buf[filterIndex % FILTER_SIZE] = newVal;
    float sum = 0;
    for (int i = 0; i < FILTER_SIZE; i++) sum += buf[i];
    return sum / FILTER_SIZE;
}
```

**Effect:** Removes short spikes in temperature readings.
**Window:** Last 5 samples (10 seconds of data).

---

## 2. Hysteresis Filter (Alert Level)

Prevents alert flickering when sensor values hover near thresholds.

```c
// Hysteresis band = 10% of threshold value
#define HYST_TEMP   0.3f   // ±0.3°C
#define HYST_SWELL  2.0f   // ±2% swelling
#define HYST_FP     1.0f   // ±1% fingerprint deviation

AlertLevel applyHysteresis(AlertLevel newLevel, AlertLevel currentLevel) {
    // Only escalate immediately, de-escalate only after sustained recovery
    if (newLevel > currentLevel) return newLevel;         // escalate fast
    if (newLevel < currentLevel) {
        if (recoveryCount++ > 5) return newLevel;         // de-escalate after 5 cycles (10s)
        else return currentLevel;
    }
    recoveryCount = 0;
    return currentLevel;
}
```

---

## 3. Dual-Sensor Averaging (Per Cell)

Each cell has **2 NTC thermistors** (top + bottom).
Final cell temperature = average of both sensors.

```c
cellAvgTemp[i] = (tempSensor[i*2] + tempSensor[i*2+1]) / 2.0f;
```

**Benefit:** Reduces impact of single sensor fault or placement error.

---

## Filter Pipeline

```text
Raw ADC
   │
   ├──→ Steinhart-Hart → Raw °C
   │
   ├──→ Moving Average (5-sample window) → Filtered °C
   │
   ├──→ Dual Sensor Average (2 NTC/cell) → Cell Avg °C
   │
   └──→ Hysteresis on Alert Level → Final Alert
```
