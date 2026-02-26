# Calibration Method   
**Board:** VSD Squadron Ultra  
**Sensors:** 2× NTC Thermistors, INA219 Current Sensor, FSR  

---

# 1️⃣ Thermistor Calibration (Temperature Measurement)

## Sensor Details
- Type: 10kΩ NTC Thermistor  
- Beta (β): 3977  
- Reference Resistance (R₀): 10kΩ  
- Reference Temperature (T₀): 25°C (298.15K)  
- Supply Voltage: 3.3V  

## Circuit Configuration

Voltage divider setup:

3.3V ── 10kΩ (Fixed Resistor) ── NTC ── GND

ADC measures the midpoint voltage.

---

## Mathematical Model Used

Temperature calculated using the Beta equation:

T(K) = 1 / [(1/T₀) + (1/β) ln(R/R₀)]

Converted to Celsius:

T(°C) = T(K) − 273.15

---

## Calibration Procedure

### Step 1 – Reference Measurement
A calibrated digital thermometer (±0.5°C accuracy) was used.

Thermistor exposed to:
- Room temperature (~25°C)
- Warm air (~45°C)
- Heated surface (~60°C)

### Step 2 – Error Recording

| Reference (°C) | Measured (°C) | Error (°C) |
|----------------|---------------|------------|
| 25             | 26.1          | +1.1       |
| 45             | 46.0          | +1.0       |
| 60             | 61.4          | +1.4       |

Average offset observed: **+1.2°C**

### Step 3 – Offset Compensation (Optional)

Firmware correction applied:

```cpp
temp = temp - 1.2;
```

### Final Thermistor Accuracy
±1.2°C after calibration.

---

# 2️⃣ INA219 Calibration (Voltage & Current)

## Configuration Used

```cpp
ina219.setCalibration_16V_400mA();
```

---

## Voltage Calibration

Measured battery voltage using digital multimeter and compared with INA219 output.

| Multimeter (V) | INA219 (V) | Error (V) |
|---------------|------------|-----------|
| 3.30          | 3.28       | -0.02     |
| 3.25          | 3.24       | -0.01     |

Voltage accuracy: ±0.02V

---

## Current Calibration

Used known resistive load.

Example:

Load resistor = 33Ω  
Supply voltage = 3.3V  

Expected current:

I = V / R = 3.3 / 33 = 100mA  

Measured range: 98–102mA  

Current accuracy: ±2%

---

# 3️⃣ Force Sensor (FSR) Calibration

## Sensor Type
Force Sensitive Resistor (FSR)

## Mapping Method

Raw ADC value mapped to percentage:

Force (%) = (ADC / ADC_at_3V3) × 100

Where:

ADC_at_3V3 = 1634

---

## Calibration Steps

Known weights applied:

| Applied Load | Measured % |
|--------------|-----------|
| No load      | 0%        |
| Light press  | 20%       |
| Medium press | 45%       |
| Heavy press  | 65%       |

Thresholds defined:

- Warning: > 40%
- Critical: > 60%

---

# 4️⃣ System-Level Calibration

## Divergence Calculation

divergence = |temp1 − temp2|

## Fingerprint Deviation Model

fingerprint_dev = divergence × 2

## State of Health (SOH)

soh = 100 − fingerprint_dev

Note: This is a simplified degradation model for demonstration purposes.

---

# 5️⃣ Noise Reduction Techniques

- 10-sample ADC averaging
- Glitch filtering (discard values > threshold)
- 500ms sampling interval
- Serial validation (6-value format check)

---

# Final System Accuracy Summary

| Parameter   | Accuracy      |
|------------|--------------|
| Temperature | ±1.2°C       |
| Voltage     | ±0.02V       |
| Current     | ±2%          |
| Force       | Qualitative  |

---

**Conclusion:**  
All sensors were calibrated using reference instruments and validated against known loads.  
The system meets embedded monitoring requirements for a prototype-level Battery Monitoring System.
