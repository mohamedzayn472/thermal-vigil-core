#ifndef INA219_DRIVER_H
#define INA219_DRIVER_H

void INA219_Init();
float INA219_GetVoltage();
float INA219_GetCurrent();
float INA219_GetPower();

#endif
