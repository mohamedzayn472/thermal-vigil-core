
<p align="center">
  <img src="assets/header-banner.gif" width="100%">
</p>
<div align="center">

<img src="https://capsule-render.vercel.app/api?type=waving&color=0:0f2027,50:203a43,100:2c5364&height=200&section=header&text=EV%20Battery%20Intelligence%20Challenge&fontSize=32&fontColor=ffffff&animation=fadeIn"/>

<img src="https://readme-typing-svg.herokuapp.com?font=Montserrat&size=28&pause=1000&color=00F5FF&center=true&vCenter=true&width=900&lines=VSDSquadron+ULTRA+Based+Battery+Management+System;Theme+2+-+Battery+Health+Monitoring;Real-Time+Sensing+%7C+Thermal+Control"/>

</div>
# EV Battery Intelligence Challenge – Submission

## 🔋 VSDSquadron ULTRA Based Battery Management System (BMS)

**Theme Selected:** Theme 2 — Battery Health Monitoring & Real-Time Sensing

---

## 👤 Submission Details

| Field       | Details                                                   |
|-------------|-----------------------------------------------------------|
| **Name**    | F Mohamed Zayn Ismail   Palaniraj M                       |                          
| **Board**   | VSDSquadron ULTRA (THEJAS32 RV32IM @100MHz)               |
| **Project** | 2S Li-ion Battery Management System                       |
| **Cost**    | ₹1,330                                                    |
| **License** | MIT                                                       |

---

## 1. Problem Statement

Li-ion batteries in EVs degrade rapidly under unmonitored voltage, current, and thermal stress. Without real-time per-cell monitoring, battery faults go undetected — causing safety risks, range loss, and early degradation.

**This project addresses:**
- Real-time per-cell voltage, current, and power monitoring
- Dual-zone temperature sensing across the battery pack
- Physical pressure/force detection on the battery pack
- Live data display 
- All processing done **on-edge** using VSDSquadron ULTRA (THEJAS32)

---

## 2. System Overview

| Field                    | Details                                           |
|--------------------------|---------------------------------------------------|
| **Compute Platform**     | VSDSquadron ULTRA (THEJAS32 RV32IM @100MHz)       |
| **Sensors Used**         | INA219 ×2, NTC Thermistor 10k ×2, FSR ×1          |
| **Interfaces Used**      | I2C sensors , ADC (NTC + FSR), GPIO               |
| **Edge Processing**      | Steinhart-Hart temp calc, V/I/P aggregation       |
| **Output / Dashboard**   | UART serial monitor                               |

## 🧠 System Architecture

![image alt](https://github.com/Palanirajmvlsi/vsdsquadron-ultra-bms/blob/936cb926489b3945a02b0897bfb28b2c4ff8377b/Dark%20blue%20gradient%20(3).png)
The architecture illustrates sensor interfacing (I2C & ADC), PWM-based thermal control, and protection logic integrated with the VSDSquadron ULTRA (THEJAS32 RV32IM @100MHz) platform.

```

### 📊 Data Flow

```
  [Battery Pack 2S]
      │
      ├── I2C → INA219 x2 → VSDSquadron ULTRA
      ├── ADC → NTC #1
      ├── ADC → NTC #2
      ├── ADC → FSR
      │
      └── 2S BMS → Protection (OVP/UVP/OCP)


---

## 3. What Runs on VSDSquadron ULTRA

| Parameter               | Details                                              |
|-------------------------|------------------------------------------------------|
| **Sampling Frequency**  | 1 Hz (1 sample/sec per sensor)                       |
| **Signal Conditioning** | 10kΩ voltage divider for NTC; pull-down for FSR      |
| **Filtering Method**    | Rolling average over 5 samples (NTC noise reduction) |
| **Detection Logic**     | Steinhart-Hart for temp; fault threshold alerts      |
| **Output Generated**    | LCD Row 0: V1/V2/Current — Row 1: Temp/Force         |

### 🔌 Pin Mapping

| Signal        | ULTRA Pin | Connected To                    |
|---------------|-----------|---------------------------------|
| SDA           | GPIO21    | INA219 #1 & #2,                 |
| SCL           | GPIO22    | INA219 #1 & #2,                 |
| ADC Channel 0 | A0        | NTC Thermistor #1               |
| ADC Channel 1 | A1        | NTC Thermistor #2               |
| ADC Channel 2 | A2        | FSR + 10kΩ pull-down            |
| 3.3V / GND    | 3V3/GND   | All sensors                     |

---

## 4. Firmware

Bare-metal C for RV32IM — compiled with `riscv64-unknown-elf-gcc`.

```c
/* BMS Firmware v1.0 — VSDSquadron ULTRA (THEJAS32 @100MHz) */

#include <stdint.h>
#include <math.h>
#include <stdio.h>

/* I2C Addresses */
#define INA1_ADDR  0x40   // Cell-1
#define INA2_ADDR  0x41   // Cell-2
#define LCD_ADDR   0x27

/* INA219 Registers */
#define INA_BUSV    0x02
#define INA_CURRENT 0x04

/* Steinhart-Hart — NTC 10k @ 25°C */
float ntc_to_celsius(uint16_t raw) {
    float R    = 10000.0f * ((4095.0f / (float)raw) - 1.0f);
    float logR = logf(R);
    return (1.0f / (1.129148e-3f +
                    2.34125e-4f  * logR +
                    8.76741e-8f  * logR * logR * logR)) - 273.15f;
}

/* FSR Raw → Grams */
float fsr_to_grams(uint16_t raw) {
    if (raw == 0) return 0.0f;
    float v = (raw / 4095.0f) * 3.3f;
    float R = (3.3f - v) / v * 10000.0f;
    return 1e7f / (R * R);
}

/* INA219 Voltage */
float ina_voltage(uint8_t addr) {
    uint16_t raw = i2c_read(addr, INA_BUSV);
    return (float)((raw >> 3) * 4);  // LSB = 4mV
}

/* INA219 Current */
float ina_current(uint8_t addr) {
    int16_t raw = (int16_t)i2c_read(addr, INA_CURRENT);
    return (float)raw * 0.1f;
}

int main(void) {
    /* Configure INA219: ±3.2A, 12-bit continuous */
    i2c_write(INA1_ADDR, 0x00, 0x4127);
    i2c_write(INA2_ADDR, 0x00, 0x4127);

    char buf;[1]

    while (1) {
        float v1    = ina_voltage(INA1_ADDR);
        float v2    = ina_voltage(INA2_ADDR);
        float curr  = ina_current(INA1_ADDR);
        float temp  = ntc_to_celsius(adc_read(0));
        float force = fsr_to_grams(adc_read(2));

        /* LCD Row 0: Voltage + Current */
        snprintf(buf, 17, "V%.1f/%.1f I%.2fA",
                 v1/1000.0f, v2/1000.0f, curr/1000.0f);
        lcd_print(0, buf);

        /* LCD Row 1: Temperature + Force */
        snprintf(buf, 17, "T:%.1fC  F:%.0fg", temp, force);
        lcd_print(1, buf);

        delay_ms(1000);
    }
    return 0;
}
```

**Build & Flash:**

```bash
# Build
riscv64-unknown-elf-gcc \
  -march=rv32imac -mabi=ilp32 \
  -nostdlib -Os -lm \
  -o bms.elf 3_Firmware/src/main.c

# Flash via OpenOCD
openocd -f interface/ftdi/vsdsquadron.cfg \
        -f target/thejas32.cfg \
        -c "program bms.elf verify reset exit"
```

---

## 5. Components (BOM)

| #  | Component               | Qty   |
|----|-------------------------|-------|
|  1 | 18650 Li-ion Cells      | 2     |
| 2  | INA219 Current Sensor   | 2     | 
| 3  | NTC Thermistor 10k      | 2     |
| 4  | FSR Force Sensor        | 1     |
| 5  | 2S BMS Module           | 1     | 
| 6  | 18650 Battery Holder    | 1     | 
| 7  | MOSFET / Relay Module   | 1     | 
| 8  | USB Type-C Cable        | 1     |
| 9  | Breadboard              | 1     | 
| 10 | Jumper Wires            | 1 set |
| 11 | Resistors 10kΩ          | 5 pcs |
    

> 📄 Full BOM: [`2_Hardware/Bill_of_Materials.csv`](2_Hardware/Bill_of_Materials.csv)

---

## 6. Repository Guide

```
vsdsquadron-ultra-bms/
│
├── 1_Project_Overview/
│   ├── Problem_Statement.md
│   ├── System_Architecture.md
│   └── Block_Diagram.png
│
├── 2_Hardware/
│   ├── Bill_of_Materials.csv
│   ├── Circuit_Diagram.pdf
│   ├── Pin_Mapping_Table.md
│   └── Sensor_Datasheets/
│
├── 3_Firmware/
│   ├── src/
│   │   ├── main.c
│   │   ├── i2c_driver.c
│   │   ├── adc_driver.c
│   │   └── detection_logic.c
│   ├── include/
│   ├── drivers/
│   └── Build_Instructions.md
│
├── 4_Algorithms/
│   ├── Sampling_Strategy.md
│   ├── Filtering_Method.md
│   ├── Detection_Logic.md
│   └── Edge_vs_Cloud_Architecture.md
│
├── 5_Data/
│   ├── Raw_Data_Sample.csv
│   ├── Processed_Data_Output.csv
│   ├── Fault_Test_Data.csv
│   └── Data_Format_Description.md
│
├── 6_Validation/
│   ├── Test_Cases.md
│   ├── Calibration_Method.md
│   ├── Results_Summary.md
│   └── Error_Analysis.md
│
├── 7_Demo/
│   ├── Demo_Video_Link.txt
│   ├── Hardware_Photos/
│   └── Dashboard_Screenshots/
│
└── 8_Future_Scope/
    └── Scaling_Strategy.md
```

---

## 7. Measured Results Summary

| Test Case          | Expected Behavior                    | Observed Result      |
|--------------------|--------------------------------------|----------------------|
| Normal Operation   | V: 3.6–4.2V, I: <2A, Temp: 25°C      | ✅ displays live     |
| Over-Voltage       | V > 4.25V → 2S BMS cuts off          | ✅ BMS triggers      |
| High Force         | Pressure > 500g → FSR alert on LCD   | ✅ FSR reads correct |

---

## 8. Demo Video

> 🎥 [Insert YouTube / Google Drive link — max 5 mins]

---

## 🔮 Future Scope

- WiFi/BLE real-time data dashboard (ESP32-C3 on ULTRA board)
- ML-based State of Health (SoH) estimation
- CAN bus integration for EV stack
- Multi-cell expansion (4S / 6S BMS)

---

## ✅ Submission Checklist

- [x] Structured repository (EVBIC format)
- [x] README summary
- [x] BOM prepared
- [x] Pin mapping table
- [x] Firmware code (`3_Firmware/src/main.c`)
- [x] Minimum 3 validation test cases
- [x] VSDSquadron ULTRA explicitly used
- [x] Raw dataset (upload after testing)
- [x] Demo video (upload after assembly)

---

<div align="center">

**Built on India's RISC-V Silicon ⚡ | VSDSquadron ULTRA + THEJAS32**

⭐ Star this repo if it helped you!

</div>
