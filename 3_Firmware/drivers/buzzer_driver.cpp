#include <Arduino.h>
#include "buzzer_driver.h"

static int buzzerPin;

void Buzzer_Init(int pin) {
    buzzerPin = pin;
    pinMode(buzzerPin, OUTPUT);
    digitalWrite(buzzerPin, LOW);
}

void Buzzer_Set(bool state) {
    digitalWrite(buzzerPin, state ? HIGH : LOW);
}
