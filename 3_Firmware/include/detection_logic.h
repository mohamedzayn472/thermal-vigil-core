#ifndef DETECTION_LOGIC_H
#define DETECTION_LOGIC_H

int getAlertLevel(float t1, float t2, float force, float current);
void handleBuzzer(int alertLevel);

#endif
