# Detection Logic

## Overview
Three parallel detection layers run simultaneously on every 2-second cycle.
Results are fused into a single alert level: GREEN → YELLOW → ORANGE → RED.

---

## Detection Layers

### Layer 1 — Temperature Divergence

Detects uneven heating between cells (early thermal runaway sign).

```c
float tempDivergence = maxCellTemp - minCellTemp;

// Thresholds
if (tempDivergence > 5.0f) → ORANGE
if (tempDivergence > 3.0f) → YELLOW
```

| Threshold | Alert |
|-----------|-------|
| ΔT > 3°C | 🟡 YELLOW |
| ΔT > 5°C | 🟠 ORANGE |

---

### Layer 2 — Mechanical Swelling Detection

Detects physical cell expansion (5+ hours before thermal runaway).

```c
float swelling = (V_current - V_baseline) / V_baseline * 100.0f;

// Thresholds
if (swelling > 60.0f && maxTemp > 55.0f) → RED
if (swelling > 40.0f)                    → ORANGE
if (swelling > 20.0f)                    → YELLOW
```

| Threshold | Alert |
|-----------|-------|
| Swelling > 20% | 🟡 YELLOW |
| Swelling > 40% | 🟠 ORANGE |
| Swelling > 60% + Temp > 55°C | 🔴 RED |

---

### Layer 3 — Thermal Fingerprint Deviation

Detects gradual degradation per cell (2–3 weeks early warning).

```c
float deviation = fabs(cellAvgTemp[i] - thermalFingerprint[i])
                  / thermalFingerprint[i] * 100.0f;

if (deviation > 10.0f) → YELLOW
```

| Threshold | Alert |
|-----------|-------|
| Deviation > 10% | 🟡 YELLOW |

---

## Alert Fusion Algorithm

```c
AlertLevel computeAlert() {
    float maxSwelling   = max(swellingCurrent);[1]
    float maxFingerprint = max(fingerprintDeviation);[1]
    float maxTemp        = max(cellAvgTemp);[1]

    // RED — highest priority
    if (maxTemp >= 55.0f && maxSwelling >= 60.0f)
        return RED;

    // ORANGE
    if (maxSwelling >= 40.0f || tempDivergence >= 5.0f)
        return ORANGE;

    // YELLOW
    if (maxSwelling >= 20.0f || tempDivergence >= 3.0f
        || maxFingerprint >= 10.0f)
        return YELLOW;

    // GREEN — all normal
    return GREEN;
}
```

---

## Alert Behavior

| Alert | Condition | LED | Buzzer | Cloud |
|-------|-----------|-----|--------|-------|
| 🟢 GREEN | All normal | Green ON | OFF | HTTP 30s |
| 🟡 YELLOW | Any layer soft trigger | Orange ON | OFF | HTTP 30s |
| 🟠 ORANGE | Any layer hard trigger | Orange BLINK | 3 beeps (700Hz) | MQTT immediate |
| 🔴 RED | Temp >55°C AND Swell >60% | Red ON | Continuous (1000Hz) | MQTT immediate |

---

## Time-to-Critical Prediction

Linear model to estimate minutes until RED state:

```c
float predictTimeToCritical(float currentTemp, float heatingRate) {
    if (heatingRate <= 0) return -1.0f;  // not heating
    return (55.0f - currentTemp) / heatingRate;  // minutes
}
// heatingRate = (currentTemp - prevTemp) / 2.0  (°C per second → per minute)
```
