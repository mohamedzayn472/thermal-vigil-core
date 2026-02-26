# Error Analysis & System Limitations
## Battery Safety Monitor — VSDSquadron ULTRA

> This document characterises the known error sources, mitigation strategies, and modelling assumptions present in the current implementation. Understanding these bounds is essential for interpreting alert thresholds and planning future hardware revisions.

---

## 1. Temperature Measurement Error

**Source:** NTC Thermistor tolerance  
**Magnitude:** ±1.2°C

### Breakdown

The total temperature error budget is a combination of three contributors:

| Source | Contribution |
|---|---|
| Thermistor self-tolerance (B-value spread) | ±0.8°C |
| ADC quantisation noise | ±0.2°C |
| Steinhart-Hart coefficient fitting error | ±0.2°C |
| **Total (RSS)** | **≈ ±1.2°C** |

### Impact on Alert Thresholds

The Yellow-level temperature divergence trigger fires at a cell-to-cell ΔT of **3°C**. With a worst-case combined error of ±1.2°C per sensor, the effective uncertainty on any ΔT reading is up to **±2.4°C** — meaning alerts near the 3°C boundary should be treated as advisory rather than definitive. The Orange threshold (ΔT > 5°C) has a much more comfortable signal-to-noise ratio.

### Mitigations Applied

- **Per-unit calibration offset** can be stored in firmware flash after a one-point calibration at a known reference temperature.
- **8-sensor averaging** (2 sensors per cell) reduces random noise by √2 ≈ 0.7× per cell.
- Sensors are positioned symmetrically to minimise self-heating artefacts from the MCU and protection circuit.

### Recommended Upgrade Path

Replacing NTC thermistors with **DS18B20 digital sensors** (already listed in the BOM for an alternate configuration) reduces this error to ±0.5°C and eliminates ADC noise as a contributor entirely.

---

## 2. Current Measurement Error (INA219)

**Source:** INA219 shunt resistor tolerance + ADC offset  
**Magnitude:** ±2% of full-scale reading (typical)

### Breakdown

| Error Source | Contribution |
|---|---|
| Internal ADC offset voltage | ±0.5% FSR |
| Shunt resistor tolerance (1% resistor) | ±1.0% |
| Gain error over temperature | ±0.5% |
| **Total (typical)** | **±2.0%** |

### Practical Consequences

At a typical discharge current of 2 A with a 0.1 Ω shunt, a ±2% error corresponds to **±40 mA**. For short-term current monitoring this is acceptable. However, cumulative Coulomb counting for State-of-Charge (SoC) estimation will drift if used over extended periods without periodic recalibration against a voltage-based SoC crosscheck.

### Mitigations Applied

- **Two INA219s** measure each cell independently, allowing cross-validation; large discrepancies (> 5%) flag a sensor fault condition in firmware.
- Current readings are low-pass filtered in firmware to suppress inductive switching noise from the load.

### Recommended Upgrade Path

For higher accuracy SoC integration, consider the **INA228** (16-bit, ±0.1% gain error) or the **MAX17261** dedicated fuel gauge IC, which incorporates a full Coulomb counter with temperature compensation.

---

## 3. ADC Noise (FSR402 Swelling Sensor)

**Source:** ADS1015 input-referred noise + FSR402 sensor variability  
**Mitigation:** 10-sample rolling average filter

### Breakdown

| Noise Source | Magnitude |
|---|---|
| ADS1015 input-referred noise (12-bit, PGA ×1) | ~2 LSB RMS |
| FSR402 repeatability error | ±5% of reading |
| EMI pickup on analog traces | Variable |

The FSR402 is a resistive polymer sensor whose output resistance varies significantly with temperature (~−0.5%/°C) and exhibits measurable hysteresis (±10% between loading and unloading cycles). This makes it unsuitable for precision force measurement but adequate as a **threshold-crossing swelling detector**.

### 10-Sample Averaging — Effect

A simple N-sample average reduces Gaussian noise by √N. For N = 10 this gives a noise reduction factor of ~3.16×, bringing effective ADC noise below 1 LSB. The trade-off is a **latency of 10 × 2s = 20 seconds** to a fully settled reading — acceptable given that swelling events develop over hours.

```
Raw ADC noise:       ±2 LSB
After 10-sample avg: ±0.6 LSB  (≈ ±0.5% of mid-scale reading)
```

### Mitigations Applied

- Baseline swelling pressure is captured at startup and stored in RAM; all subsequent readings are expressed as **percentage deviation from baseline** rather than absolute force, which cancels sensor-to-sensor offset variability.
- Alert thresholds (20%, 40%, 60%) are deliberately coarse relative to FSR accuracy to prevent false positives.
- Hysteresis of ±5% is applied at each threshold boundary.

### Recommended Upgrade Path

For quantitative swelling measurement, **strain gauge load cells** with a dedicated HX711 or NAU7802 24-bit ADC provide ±0.1% repeatability and negligible hysteresis.

---

## 4. Serial / UART Data Integrity

**Source:** USB-Serial framing errors, buffer overruns, or partial reads  
**Mitigation:** `len(parts) != 6` field-count validation filter

### How Failures Occur

The firmware transmits a comma-separated telemetry line every 2 seconds over USB-UART at 115200 baud. Partial frames can appear at the host if:

- The host Python process starts mid-transmission (first frame clipped)
- A USB disconnect/reconnect causes buffer corruption
- The OS serial buffer overruns under CPU load

### Current Filter Logic

```python
parts = line.strip().split(',')
if len(parts) != 6:
    continue  # discard malformed frame
```

This guard catches the most common failure mode (truncated frames) but does **not** catch:

| Failure Mode | Detected? |
|---|---|
| Truncated frame (wrong field count) | ✅ Yes |
| Corrupted numeric value (e.g. `38.2` → `38.`) | ❌ No |
| Swapped field order | ❌ No |
| Silent integer overflow in firmware | ❌ No |

### Recommended Upgrades

1. **Checksum / CRC byte** — Append a CRC-8 to each line; reject frames where the recomputed CRC does not match. This catches bit-flip corruptions that happen to preserve field count.
2. **Sequence numbers** — Include an incrementing frame counter; the host can detect dropped frames and flag gaps in the time-series.
3. **Try/except on float conversion** — Wrap `float(parts[n])` in exception handlers to silently drop frames with non-numeric fields rather than raising an unhandled exception.
4. **MQTT QoS 1** — For cloud-bound data, use MQTT QoS level 1 (at-least-once delivery) to guarantee critical alert packets are acknowledged by the broker.

---

## 5. State-of-Health (SOH) Approximation Model

**Status:** Demonstration / Research prototype  
**Classification:** Simplified empirical fingerprint — **not a validated electrochemical SOH model**

### What the Model Does

The firmware tracks a **thermal fingerprint** for each cell: the characteristic temperature-rise profile during a standardised charge or discharge pulse. Deviation from the initial fingerprint (captured at first boot / commissioning) is used as a proxy for cell degradation.

```
fingerprint_deviation (%) = |current_profile − baseline_profile| / baseline_profile × 100
```

A deviation exceeding **10%** triggers a Yellow advisory alert (~2–3 week warning horizon based on empirical observation).

### Why This Is Not True SOH

| True Electrochemical SOH | This Implementation |
|---|---|
| Measures capacity fade via full charge/discharge cycle | Measures thermal response proxy only |
| Tracks lithium inventory loss (LLI) and active material loss (LAM) | Does not distinguish degradation mechanisms |
| Requires controlled test conditions | Runs continuously in-field |
| Validated against cycle-life data | Calibrated against limited bench data |
| Outputs SOH in % with ±2–3% accuracy | Outputs a relative deviation % — no absolute SOH |

### Practical Limitations

- The fingerprint baseline **drifts** if temperature, SoC, or load current at the time of sampling differ from baseline conditions. This can produce false positives if the operating regime changes significantly.
- The model does not account for **calendar ageing** (capacity loss at rest), only cycle ageing artefacts.
- The 10% deviation threshold was selected empirically on a small sample of 18650 cells. It has **not** been validated across cell chemistries or manufacturers.

### Recommended Path to a Validated SOH Model

For production use, consider integrating one of the following approaches alongside this fingerprint method:

1. **Incremental Capacity Analysis (ICA)** — Compute dQ/dV curves from voltage/current logs during slow charge cycles; degradation modes appear as peak shifts and reductions.
2. **Electrochemical Impedance Spectroscopy (EIS)** — Inject a small AC perturbation and measure the complex impedance; highly sensitive to SEI growth and lithium plating.
3. **Data-driven models** — Train a lightweight neural network (e.g. LSTM) on cell voltage, current, and temperature history; deploy quantised model on the THEJAS32.

---

## Summary Table

| Error Source | Magnitude | Mitigated? | Residual Risk |
|---|---|---|---|
| Thermistor temperature error | ±1.2°C | Partially (averaging) | ΔT alerts near 3°C boundary are uncertain |
| INA219 current error | ±2% | Yes (dual-sensor cross-check) | SoC drift over long periods |
| ADC / FSR noise | ±5% FSR | Yes (10-sample average) | 20s settling latency |
| Serial framing errors | Occasional frame drops | Partially (field-count check) | Bit-flip corruptions undetected |
| SOH model accuracy | Unquantified | No | False positives / missed degradation |

---

> **Note:** All error bounds quoted are **typical** values under nominal operating conditions (0–40°C ambient, nominal supply voltage). Extreme temperatures, vibration, or cell venting events may cause sensor readings to fall outside characterised bounds.
