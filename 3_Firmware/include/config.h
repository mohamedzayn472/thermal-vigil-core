#ifndef CONFIG_H
#define CONFIG_H

// -------- PIN DEFINITIONS --------
#define FSR_PIN     A0
#define NTC1_PIN    A1
#define NTC2_PIN    A2
#define BUZZER_PIN  2

// -------- CONSTANTS --------
#define NUM_SAMPLES       10
#define GLITCH_THRESHOLD  4000

#define RED_TEMP_THRESHOLD    55.0
#define RED_FORCE_THRESHOLD   60.0
#define RED_CURRENT_THRESHOLD 300.0

#define ADC_AT_3V3 1634.0

// Thermistor constants
#define BETA    3977.0
#define R_FIXED 10000.0
#define R0      10000.0
#define T0      298.15

#endif
