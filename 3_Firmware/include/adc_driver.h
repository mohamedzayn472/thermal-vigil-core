#ifndef ADC_DRIVER_H
#define ADC_DRIVER_H

float readTemperature(int pin);
float readForcePercent();
int readStableADC(int pin);

#endif
