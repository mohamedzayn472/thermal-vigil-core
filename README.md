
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
| **Name**    | F Mohamed Zayn Ismail and Palaniraj M                       |                          
| **Board**   | VSDSquadron ULTRA (THEJAS32 RV32IM @100MHz)               |
| **Project** | 2S Li-ion Battery Management System                       |
| **Cost**    | ₹1,330                                                    |
| **License** | MIT                                                       |

---

## What the team demonstrated

F Mohamed Zayn Ismail wrote the sensor firmware for the VSDSquadron ULTRA. The team displayed readings on an LCD, sent them to a laptop over a wired serial connection and used a buzzer for local alerts. The project placed in the Top 15 of the VSD Squadron EV Challenge 2026.

The [published firmware](3_Firmware/src/main.ino) reads two thermistors, a force sensor and an INA219, controls the buzzer and outputs comma-separated readings at 115,200 baud. The LCD code from the demo is not included in this sketch. Wi-Fi and the cloud dashboard described in the architecture notes are proposed extensions.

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
| **Output / Dashboard**   | Serial to laptop at 115,200 baud, LCD in demo              |

## 🧠 System Architecture

![System Architecture](assets/system_architecture.png)
The architecture illustrates sensor interfacing (I2C & ADC), PWM-based thermal control, and protection logic integrated with the VSDSquadron ULTRA (THEJAS32 RV32IM @100MHz) platform.


---

## 3. What Runs on VSDSquadron ULTRA

| Parameter               | Details                                              |
|-------------------------|------------------------------------------------------|
| **Sampling Frequency**  | 1 Hz (1 sample/sec per sensor)                       |
| **Signal Conditioning** | 10kΩ voltage divider for NTC; pull-down for FSR      |
| **Filtering Method**    | Rolling average over 5 samples (NTC noise reduction) |
| **Detection Logic**     | Steinhart-Hart for temp; fault threshold alerts      |
| **Output Generated**    | Serial readings and buzzer alerts in the published sketch         |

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

C,C++ programming compiled in Arduino IDE.

```c
#include <math.h>
#include <Wire.h>
#include <Adafruit_INA219.h>

// -------- PIN DEFINITIONS --------
#define FSR_PIN     A0
#define NTC1_PIN    A1
#define NTC2_PIN    A2
#define BUZZER_PIN  2

// -------- CONSTANTS --------
#define NUM_SAMPLES       10
#define GLITCH_THRESHOLD  4000

#define RED_TEMP_THRESHOLD   55.0
#define RED_FORCE_THRESHOLD  60.0
#define RED_CURRENT_THRESHOLD 300

const float ADC_AT_3V3 = 1634.0;

const float BETA    = 3977.0;
const float R_FIXED = 10000.0;
const float R0      = 10000.0;
const float T0      = 298.15;

// -------- INA219 --------
Adafruit_INA219 ina219;

// -------- STABLE ADC FUNCTION --------
int readStableADC(int pin) {
  long sum = 0;
  int valid = 0;

  for (int i = 0; i < NUM_SAMPLES; i++) {
    int val = analogRead(pin);
    if (val < GLITCH_THRESHOLD) {
      sum += val;
      valid++;
    }
    delay(5);
  }

  if (valid == 0) return 0;
  return sum / valid;
}

// -------- THERMISTOR FUNCTION --------
float readTemperature(int pin) {
  int raw = readStableADC(pin);
  float voltage = raw * (3.3 / ADC_AT_3V3);

  if (voltage <= 0.01 || voltage >= 3.29) return 0;

  float r_ntc = R_FIXED * (voltage / (3.3 - voltage));
  float tempK = 1.0 / ((1.0 / T0) + (1.0 / BETA) * log(r_ntc / R0));
  return tempK - 273.15;
}

// -------- FSR FUNCTION --------
float readForcePercent() {
  int raw = readStableADC(FSR_PIN);
  float percent = (raw / ADC_AT_3V3) * 100.0;

  if (percent > 100) percent = 100;
  if (percent < 0) percent = 0;

  return percent;
}

// -------- ALERT LEVEL --------
int getAlertLevel(float t1, float t2, float force, float current) {
  float tMax = max(t1, t2);
  float tDiv = abs(t1 - t2);

  if (tMax >= RED_TEMP_THRESHOLD ||
      force >= RED_FORCE_THRESHOLD ||
      current >= RED_CURRENT_THRESHOLD)
    return 3;

  if (tMax >= 50.0 || force >= 40.0 || tDiv >= 5.0)
    return 2;

  if (force >= 20.0 || tDiv >= 3.0)
    return 1;

  return 0;
}

// -------- BUZZER --------
void handleBuzzer(int alertLevel) {
  static unsigned long lastBeep = 0;
  static int beepPhase = 0;

  const unsigned long BEEP_ON  = 150;
  const unsigned long BEEP_OFF = 100;
  const unsigned long PAUSE    = 800;

  unsigned long now = millis();

  if (alertLevel < 3) {
    digitalWrite(BUZZER_PIN, LOW);
    beepPhase = 0;
    return;
  }

  if (beepPhase < 6) {
    bool shouldBeOn = (beepPhase % 2 == 0);
    unsigned long duration = shouldBeOn ? BEEP_ON : BEEP_OFF;

    if (now - lastBeep >= duration) {
      digitalWrite(BUZZER_PIN, shouldBeOn ? HIGH : LOW);
      beepPhase++;
      lastBeep = now;
    }
  } else {
    digitalWrite(BUZZER_PIN, LOW);
    if (now - lastBeep >= PAUSE) {
      beepPhase = 0;
      lastBeep = now;
    }
  }
}

// -------- SETUP --------
void setup() {
  pinMode(BUZZER_PIN, OUTPUT);
  digitalWrite(BUZZER_PIN, LOW);

  Serial.begin(115200);

  Wire.begin();
  if (!ina219.begin()) {
    while (1);   // no Serial print here
  }

  ina219.setCalibration_16V_400mA();
}
// -------- LOOP --------
void loop() {

  float temp1 = readTemperature(NTC1_PIN);
  float temp2 = readTemperature(NTC2_PIN);
  float force = readForcePercent();

  float voltage = ina219.getBusVoltage_V();
  float current_mA = ina219.getCurrent_mA();
  float power_mW   = ina219.getPower_mW();
  int alert = getAlertLevel(temp1, temp2, force, current_mA);
  handleBuzzer(alert);

  // Send to dashboard
  Serial.print(temp1, 2); Serial.print(",");
  Serial.print(temp2, 2); Serial.print(",");
  Serial.print(force, 2); Serial.print(",");
  Serial.print(current_mA, 6); Serial.print(",");   // more precision
  Serial.print(voltage, 3); Serial.print(",");
  Serial.println(power_mW, 6);

  delay(500);
}
```

---

## 5. Components (BOM)

| #  | Component               | Qty   |
|----|-------------------------|-------|
|  1 | 18650 Li-ion Cells      | 1     |
| 2  | INA219 Current Sensor   | 2     | 
| 3  | NTC Thermistor 10k      | 2     |
| 4  | FSR Force Sensor        | 1     |
| 5  | 2S BMS Module           | 1     | 
| 6  | 18650 Battery Holder    | 1     | 
| 7  | MOSFET / Relay Module   | 1     | 
| 8  | USB Type-C Cable        | 1     |
| 9  | Breadboard              | 1     | 
| 10 | Jumper Wires            | 1 set |
| 11 | Resistors 10kΩ          | 4 pcs |
    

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
│   │   ├── main.ino
│   │   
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

> 🎥 www.youtube.com/watch?v=kePYrLev7BU&feature=youtu.be
---

## 🔮 Future Scope

- WiFi/BLE real-time data dashboard (ESP32-C3 on ULTRA board)
- ML-based State of Health (SoH) estimation
- CAN bus integration for EV stack
- Multi-cell expansion (4S / 6S BMS)

---

---

<div align="center">

**Built on India's RISC-V Silicon ⚡ | VSDSquadron ULTRA + THEJAS32**

⭐ Star this repo if it helped you!

</div>
