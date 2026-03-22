#include <Arduino.h>
#include "UltrasonicArray.h"

// ================= SƠ ĐỒ NỐI DÂY CẢM BIẾN HC-SR04 =================
// Mỗi cảm biến dùng 2 chân: TRIG (ra) và ECHO (vào) nối với ESP32.
//  - Sensor 0 (D0)  = cảm biến TRƯỚC (tránh vật cản):
//        TRIG -> GPIO13,  ECHO -> GPIO25
//  - Sensor 1 (D1)  = cảm biến TRÁI:
//        TRIG -> GPIO12,  ECHO -> GPIO32
//  - Sensor 2 (D2)  = cảm biến PHẢI:
//        TRIG -> GPIO14,  ECHO -> GPIO35
//  - Sensor 3 (D3)  = cảm biến RÁC PHÍA TRƯỚC GẦN (khi phát hiện rác để gắp):
//        TRIG -> GPIO27,  ECHO -> GPIO34
//  - Sensor 4 (D4)  = cảm biến MỨC THÙNG KIM LOẠI:
//        TRIG -> GPIO26,  ECHO -> GPIO39
//  - Sensor 5 (D5)  = cảm biến MỨC THÙNG THƯỜNG:
//        TRIG -> GPIO33,  ECHO -> GPIO36
// VCC -> 5V (hoặc 3.3V tùy module), GND chung với ESP32.
// ==================================================================

static const uint8_t trigPins[ULTRA_COUNT] = {13, 12, 14, 27, 26, 33};
static const uint8_t echoPins[ULTRA_COUNT] = {25, 32, 35, 34, 39, 36};

static long readDistanceCm(uint8_t trigPin, uint8_t echoPin) {
  digitalWrite(trigPin, LOW);
  delayMicroseconds(2);
  digitalWrite(trigPin, HIGH);
  delayMicroseconds(10);
  digitalWrite(trigPin, LOW);
  long duration = pulseIn(echoPin, HIGH, 30000);
  if (duration == 0) {
    return 400;
  }
  long distance = duration * 0.034 / 2;
  return distance;
}

void ultrasonicInit() {
  for (uint8_t i = 0; i < ULTRA_COUNT; i++) {
    pinMode(trigPins[i], OUTPUT);
    pinMode(echoPins[i], INPUT);
  }
}

void ultrasonicReadAll(long *distances) {
  if (!distances) return;
  for (uint8_t i = 0; i < ULTRA_COUNT; i++) {
    distances[i] = readDistanceCm(trigPins[i], echoPins[i]);
  }
}

long ultrasonicReadIndex(uint8_t index) {
  if (index >= ULTRA_COUNT) return 400;
  return readDistanceCm(trigPins[index], echoPins[index]);
}
