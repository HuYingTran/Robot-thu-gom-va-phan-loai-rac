#include <Arduino.h>
#include <ESP32Servo.h>
#include "Manipulator.h"

// ================= SƠ ĐỒ NỐI DÂY SERVO + CẢM BIẾN KIM LOẠI =================
// ESP32 DevKit V1  ----  Servo SG90
//  Servo 0 (tay gắp lên/xuống)   -> GPIO2
//  Servo 1 (kẹp trái / gom rác)  -> GPIO4
//  Servo 2 (kẹp phải / gom rác)  -> GPIO16
//  Servo 3 (quay thùng rác)      -> GPIO17
//  +5V và GND servo lấy từ nguồn ngoài, GND chung với ESP32.
//
// Cảm biến kim loại (module cảm biến từ / tiệm cận kim loại):
//  OUT  -> GPIO15 (METAL_SENSOR_PIN)
//  VCC  -> 5V (hoặc theo yêu cầu module)
//  GND  -> GND chung với ESP32
// ==========================================================================

// 4 servo SG90
// Quy ước: servo 0 = tay gắp lên/xuống, servo 1 và 2 = kẹp gom rác,
// servo 3 = quay thùng rác (chọn vị trí thùng kim loại / không kim loại)
static const uint8_t SERVO_COUNT = 4;
static const uint8_t servoPins[SERVO_COUNT] = {2, 4, 16, 17};
static Servo servos[SERVO_COUNT];
static int servoAngles[SERVO_COUNT] = {90, 90, 90, 90};
static const bool SERVO_INVERTED[SERVO_COUNT] = {true, true, false, false};

// Cảm biến kim loại: output HIGH khi phát hiện kim loại
static const uint8_t METAL_SENSOR_PIN = 15;

// Các góc điều khiển (cần hiệu chỉnh theo cơ khí thực tế)
static const int ARM_UP_ANGLE = 30;        // tay gắp ở vị trí mặc định
static const int ARM_STARTUP_UP_ANGLE = 30;  // vị trí chuẩn lúc khởi động (servo 0 dao chieu)
static const int ARM_GRAB_ANGLE = 110;      // tay gắp hạ để gắp rác

static const int CLAW_OPEN_ANGLE = 110;     // kẹp mở (đảo chiều theo cơ khí thực tế)
static const int CLAW_CLOSE_ANGLE = 60;     // kẹp kẹp chặt rác

static const int BIN_NEUTRAL_ANGLE = 90;    // thùng ở vị trí trung gian
static const int BIN_METAL_ANGLE = 0;       // vị trí thùng rác kim loại
static const int BIN_NON_METAL_ANGLE = 180; // vị trí thùng rác không kim loại

static const int STARTUP_ANGLES[SERVO_COUNT] = {
  ARM_STARTUP_UP_ANGLE,
  CLAW_OPEN_ANGLE,
  CLAW_OPEN_ANGLE,
  BIN_NEUTRAL_ANGLE
};

static const int SERVO_STEP_DEG = 3;
static const int SERVO_STEP_DELAY_MS = 20;

static int clampAngle(int angle) {
  if (angle < 0) {
    return 0;
  }
  if (angle > 180) {
    return 180;
  }
  return angle;
}

static int mapServoAngle(uint8_t servoIndex, int logicalAngle) {
  int clamped = clampAngle(logicalAngle);
  if (SERVO_INVERTED[servoIndex]) {
    return 180 - clamped;
  }
  return clamped;
}

static void moveServoSmooth(uint8_t servoIndex, int targetAngle) {
  int current = servoAngles[servoIndex];
  int target = clampAngle(targetAngle);
  int mappedCurrent = mapServoAngle(servoIndex, current);
  int mappedTarget = mapServoAngle(servoIndex, target);

  if (current == target) {
    servos[servoIndex].write(mappedTarget);
    return;
  }

  int step = (mappedTarget > mappedCurrent) ? SERVO_STEP_DEG : -SERVO_STEP_DEG;
  while ((step > 0 && mappedCurrent < mappedTarget) || (step < 0 && mappedCurrent > mappedTarget)) {
    mappedCurrent += step;
    if ((step > 0 && mappedCurrent > mappedTarget) || (step < 0 && mappedCurrent < mappedTarget)) {
      mappedCurrent = mappedTarget;
    }
    servos[servoIndex].write(mappedCurrent);
    delay(SERVO_STEP_DELAY_MS);
  }

  servoAngles[servoIndex] = target;
}

static void writeServoWithLog(uint8_t servoIndex, int angle, const char* action) {
  int logical = clampAngle(angle);
  int physical = mapServoAngle(servoIndex, logical);
  moveServoSmooth(servoIndex, logical);
  Serial.print("[GAP] ");
  Serial.print(action);
  Serial.print(" -> Servo ");
  Serial.print(servoIndex);
  Serial.print(" goc_dat=");
  Serial.print(logical);
  Serial.print(" do, goc_xuat=");
  Serial.print(physical);
  Serial.println(" do");
}

static void logStep(const char* step) {
  Serial.print("[GAP] ");
  Serial.println(step);
}

void manipulatorInit() {
  logStep("Khoi tao cum gap");
  for (uint8_t i = 0; i < SERVO_COUNT; i++) {
    servos[i].attach(servoPins[i]);
    delay(80);
    writeServoWithLog(i, STARTUP_ANGLES[i], "Tu the khoi dong");
  }
  pinMode(METAL_SENSOR_PIN, INPUT);
}

void manipulatorUpdate() {
  // Trang thai cho: giu tay nang/ha (servo 0) o 90 do.
  if (servoAngles[0] != ARM_STARTUP_UP_ANGLE) {
    moveServoSmooth(0, ARM_STARTUP_UP_ANGLE);
  }
}

bool metalIsDetected() {
  int state = digitalRead(METAL_SENSOR_PIN);
  return state == HIGH;
}

void manipulatorPickupAndSort() {
  logStep("Bat dau chu trinh gap va phan loai");

  // 1) Hạ tay gắp xuống
  logStep("Buoc 1: Ha tay gap xuong");
  writeServoWithLog(0, ARM_GRAB_ANGLE, "Ha tay gap");
  delay(500);

  // 2) Kẹp rác
  logStep("Buoc 2: Dong kep de giu rac");
  writeServoWithLog(1, CLAW_CLOSE_ANGLE, "Dong kep trai");
  writeServoWithLog(2, CLAW_CLOSE_ANGLE, "Dong kep phai");
  delay(500);

  // 3) Nâng rác lên, nhận diện và quay thùng tương ứng
  logStep("Buoc 3: Nang rac len, nhan dien va quay thung");
  writeServoWithLog(0, ARM_UP_ANGLE, "Nang tay gap");
  delay(600);

  bool isMetal = metalIsDetected();
  Serial.print("[GAP] Ket qua cam bien kim loai: ");
  Serial.println(isMetal ? "KIM LOAI" : "THUONG");

  if (isMetal) {
    writeServoWithLog(3, BIN_METAL_ANGLE, "Quay thung kim loai");
  } else {
    writeServoWithLog(3, BIN_NON_METAL_ANGLE, "Quay thung rac thuong");
  }
  delay(600);

  // 4) Nâng tiếp tay gắp về vị trí ban đầu
  logStep("Buoc 4: Dua tay gap ve vi tri ban dau");
  writeServoWithLog(0, ARM_STARTUP_UP_ANGLE, "Tay gap ve ban dau");
  delay(300);

  // 5) Mở tay kẹp về trạng thái ban đầu
  logStep("Buoc 5: Mo tay kep ve trang thai ban dau");
  writeServoWithLog(1, CLAW_OPEN_ANGLE, "Mo kep trai");
  writeServoWithLog(2, CLAW_OPEN_ANGLE, "Mo kep phai");
  delay(500);

  // 6) Quay thùng rác về vị trí trung gian
  logStep("Buoc 6: Dua thung rac ve trung gian");
  writeServoWithLog(3, BIN_NEUTRAL_ANGLE, "Thung ve trung tam");
  delay(500);

  logStep("Hoan tat chu trinh gap");
}
