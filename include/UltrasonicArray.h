#ifndef ULTRASONIC_ARRAY_H
#define ULTRASONIC_ARRAY_H

#include <Arduino.h>

const uint8_t ULTRA_COUNT = 6;  // số cảm biến HC-SR04

void ultrasonicInit();
void ultrasonicReadAll(long *distances);  // mảng có ít nhất ULTRA_COUNT phần tử
long ultrasonicReadIndex(uint8_t index);

#endif // ULTRASONIC_ARRAY_H
