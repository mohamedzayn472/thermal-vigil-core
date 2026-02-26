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
