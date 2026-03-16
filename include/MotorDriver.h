#ifndef MOTOR_DRIVER_H
#define MOTOR_DRIVER_H

#include <Arduino.h>

void motorInit();
void motorSet(int leftSpeed, int rightSpeed);
void motorStop();

#endif // MOTOR_DRIVER_H
