#include <Arduino.h>
#include "MotorDriver.h"

// ================= SƠ ĐỒ NỐI DÂY L298N =================
// ESP32 DevKit V1  ----  Module L298N
//  IN1 (chiều motor TRÁI 1) <- GPIO23  (IN1_PIN)
//  IN2 (chiều motor TRÁI 2) <- GPIO22  (IN2_PIN)
//  IN3 (chiều motor PHẢI 1) <- GPIO21  (IN3_PIN)
//  IN4 (chiều motor PHẢI 2) <- GPIO19  (IN4_PIN)
//  ENA (PWM tốc độ motor TRÁI)  <- GPIO5  (ENA_PIN)
//  ENB (PWM tốc độ motor PHẢI) <- GPIO18 (ENB_PIN)
//  12V, GND: theo nguồn động cơ, GND chung với ESP32
// =======================================================

static const uint8_t IN1_PIN = 23;
static const uint8_t IN2_PIN = 22;
static const uint8_t IN3_PIN = 21;
static const uint8_t IN4_PIN = 19;
static const uint8_t ENA_PIN = 5;
static const uint8_t ENB_PIN = 18;
static const uint8_t ENA_PWM_CH = 0;
static const uint8_t ENB_PWM_CH = 1;
static const uint32_t PWM_FREQ_HZ = 20000;
static const uint8_t PWM_RES_BITS = 8;
static const int MIN_EFFECTIVE_PWM = 200;

static int s_lastLeftCmd = 0;
static int s_lastRightCmd = 0;

static const char *motionNameFromCmd(int leftCmd, int rightCmd) {
  if (leftCmd == 0 && rightCmd == 0) return "STOP";
  if (leftCmd > 0 && rightCmd > 0) return "FORWARD";
  if (leftCmd < 0 && rightCmd < 0) return "BACKWARD";
  if (leftCmd < 0 && rightCmd > 0) return "TURN_LEFT";
  if (leftCmd > 0 && rightCmd < 0) return "TURN_RIGHT";
  if (leftCmd == 0 && rightCmd > 0) return "PIVOT_RIGHT_FWD";
  if (leftCmd == 0 && rightCmd < 0) return "PIVOT_RIGHT_BACK";
  if (leftCmd > 0 && rightCmd == 0) return "PIVOT_LEFT_FWD";
  if (leftCmd < 0 && rightCmd == 0) return "PIVOT_LEFT_BACK";
  return "UNKNOWN";
}

static int cmdSign(int value) {
  if (value > 0) return 1;
  if (value < 0) return -1;
  return 0;
}

static int speedToPwm(int speedCmd) {
  int pwm = abs(speedCmd);
  if (pwm == 0) {
    return 0;
  }

  // Bu ma sat tinh: lenh khac 0 se duoc day len muc PWM toi thieu de banh bat dau quay.
  if (pwm < MIN_EFFECTIVE_PWM) {
    pwm = MIN_EFFECTIVE_PWM;
  }
  return constrain(pwm, 0, 255);
}

static void printMotionIfChanged(int leftSpeed, int rightSpeed) {
  const int leftCmd = cmdSign(leftSpeed);
  const int rightCmd = cmdSign(rightSpeed);

  if (leftCmd == s_lastLeftCmd && rightCmd == s_lastRightCmd) {
    return;
  }

  s_lastLeftCmd = leftCmd;
  s_lastRightCmd = rightCmd;

  Serial.print("[MOTOR] ");
  Serial.print(motionNameFromCmd(leftCmd, rightCmd));
  Serial.print(" | L=");
  Serial.print(leftSpeed);
  Serial.print(" R=");
  Serial.println(rightSpeed);
}

void motorInit() {
  pinMode(IN1_PIN, OUTPUT);
  pinMode(IN2_PIN, OUTPUT);
  pinMode(IN3_PIN, OUTPUT);
  pinMode(IN4_PIN, OUTPUT);

  ledcSetup(ENA_PWM_CH, PWM_FREQ_HZ, PWM_RES_BITS);
  ledcSetup(ENB_PWM_CH, PWM_FREQ_HZ, PWM_RES_BITS);
  ledcAttachPin(ENA_PIN, ENA_PWM_CH);
  ledcAttachPin(ENB_PIN, ENB_PWM_CH);

  motorStop();
}

void motorSet(int leftSpeed, int rightSpeed) {
  leftSpeed = constrain(leftSpeed, -255, 255);
  rightSpeed = constrain(rightSpeed, -255, 255);

  printMotionIfChanged(leftSpeed, rightSpeed);

  if (leftSpeed >= 0) {
    digitalWrite(IN1_PIN, HIGH);
    digitalWrite(IN2_PIN, LOW);
  } else {
    digitalWrite(IN1_PIN, LOW);
    digitalWrite(IN2_PIN, HIGH);
  }

  if (rightSpeed >= 0) {
    digitalWrite(IN3_PIN, HIGH);
    digitalWrite(IN4_PIN, LOW);
  } else {
    digitalWrite(IN3_PIN, LOW);
    digitalWrite(IN4_PIN, HIGH);
  }

  ledcWrite(ENA_PWM_CH, speedToPwm(leftSpeed));
  ledcWrite(ENB_PWM_CH, speedToPwm(rightSpeed));

  // Neu toc do = 0 thi tha troi 2 chan dieu huong de dong co dung chac hon.
  if (leftSpeed == 0) {
    digitalWrite(IN1_PIN, LOW);
    digitalWrite(IN2_PIN, LOW);
  }
  if (rightSpeed == 0) {
    digitalWrite(IN3_PIN, LOW);
    digitalWrite(IN4_PIN, LOW);
  }
}

void motorStop() {
  ledcWrite(ENA_PWM_CH, 0);
  ledcWrite(ENB_PWM_CH, 0);

  digitalWrite(IN1_PIN, LOW);
  digitalWrite(IN2_PIN, LOW);
  digitalWrite(IN3_PIN, LOW);
  digitalWrite(IN4_PIN, LOW);

  printMotionIfChanged(0, 0);
}
