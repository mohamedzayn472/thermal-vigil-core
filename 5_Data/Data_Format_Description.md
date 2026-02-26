# Battery Data Format Documentation

## Serial Input (Firmware → Flask)

temp1,temp2,force,current_mA,voltage_V,power_mW

Example:
29.57,29.97,0.00,0.320,3.230,1.034

---

## Derived Metrics (Backend Processing)

| Field | Description |
|--------|-------------|
| divergence | temp1 - temp2 |
| swell_pct | Force sensor mapped % |
| fingerprint_dev | divergence × 2 |
| soh | 100 - fingerprint_dev |
| alert | GREEN/YELLOW/ORANGE/RED |

---

## Alert Logic

RED:
- Temp > 55°C
- Current > 300mA
- Swell > 60%

ORANGE:
- Divergence > 5°C
- Swell > 40%

YELLOW:
- Divergence > 3°C

GREEN:
- Normal operation
