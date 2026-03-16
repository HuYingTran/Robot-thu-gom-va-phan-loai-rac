#include <Arduino.h>
#include "MotorDriver.h"

// ================= SƠ ĐỒ NỐI DÂY L298N =================
// ESP32 DevKit V1  ----  Module L298N
//  ENA (tốc độ motor TRÁI)  <- GPIO23  (ENA_PIN)
//  IN1 (chiều motor TRÁI 1) <- GPIO22  (IN1_PIN)
//  IN2 (chiều motor TRÁI 2) <- GPIO21  (IN2_PIN)
//  IN3 (chiều motor PHẢI 1) <- GPIO19  (IN3_PIN)
//  IN4 (chiều motor PHẢI 2) <- GPIO18  (IN4_PIN)
//  ENB (tốc độ motor PHẢI)  <- GPIO5   (ENB_PIN)
//  12V, GND: theo nguồn động cơ, GND chung với ESP32
// =======================================================

static const uint8_t ENA_PIN = 23;  // PWM bên trái
static const uint8_t IN1_PIN = 22;
static const uint8_t IN2_PIN = 21;
static const uint8_t IN3_PIN = 19;
static const uint8_t IN4_PIN = 18;
static const uint8_t ENB_PIN = 5;   // PWM bên phải

void motorInit() {
  pinMode(ENA_PIN, OUTPUT);
  pinMode(IN1_PIN, OUTPUT);
  pinMode(IN2_PIN, OUTPUT);
  pinMode(IN3_PIN, OUTPUT);
  pinMode(IN4_PIN, OUTPUT);
  pinMode(ENB_PIN, OUTPUT);
}

void motorSet(int leftSpeed, int rightSpeed) {
  leftSpeed = constrain(leftSpeed, -255, 255);
  rightSpeed = constrain(rightSpeed, -255, 255);

  if (leftSpeed >= 0) {
    digitalWrite(IN1_PIN, HIGH);
    digitalWrite(IN2_PIN, LOW);
    analogWrite(ENA_PIN, leftSpeed);
  } else {
    digitalWrite(IN1_PIN, LOW);
    digitalWrite(IN2_PIN, HIGH);
    analogWrite(ENA_PIN, -leftSpeed);
  }

  if (rightSpeed >= 0) {
    digitalWrite(IN3_PIN, HIGH);
    digitalWrite(IN4_PIN, LOW);
    analogWrite(ENB_PIN, rightSpeed);
  } else {
    digitalWrite(IN3_PIN, LOW);
    digitalWrite(IN4_PIN, HIGH);
    analogWrite(ENB_PIN, -rightSpeed);
  }
}

void motorStop() {
  analogWrite(ENA_PIN, 0);
  analogWrite(ENB_PIN, 0);
}
