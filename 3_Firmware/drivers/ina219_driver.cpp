#include <Wire.h>
#include <Adafruit_INA219.h>
#include "ina219_driver.h"

static Adafruit_INA219 ina219;

void INA219_Init() {
    Wire.begin();
    ina219.begin();
    ina219.setCalibration_16V_400mA();
}

float INA219_GetVoltage() {
    return ina219.getBusVoltage_V();
}

float INA219_GetCurrent() {
    return ina219.getCurrent_mA();
}

float INA219_GetPower() {
    return ina219.getPower_mW();
}
