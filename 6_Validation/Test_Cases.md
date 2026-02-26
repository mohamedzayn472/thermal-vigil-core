# System Validation Test Cases

## TC-01: Normal Operation
Temp < 40°C
Current < 100mA
Swell < 20%
Expected Alert: GREEN

---

## TC-02: Thermal Divergence
Temp1 = 45°C
Temp2 = 52°C
Expected Alert: ORANGE

---

## TC-03: Overcurrent Condition
Current > 300mA
Expected Alert: RED

---

## TC-04: Swell Critical
Force > 60%
Expected Alert: RED

---

## TC-05: Fingerprint Degradation
High divergence sustained
Expected: SOH reduction
