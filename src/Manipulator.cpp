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

// Cảm biến kim loại: output HIGH khi phát hiện kim loại
static const uint8_t METAL_SENSOR_PIN = 15;

// Các góc điều khiển (cần hiệu chỉnh theo cơ khí thực tế)
static const int ARM_UP_ANGLE = 60;         // tay gắp ở vị trí cao
static const int ARM_GRAB_ANGLE = 110;      // tay gắp hạ để gắp rác
static const int ARM_DUMP_ANGLE = 130;      // tay gắp hạ sâu để đổ rác

static const int CLAW_OPEN_ANGLE = 60;      // kẹp mở
static const int CLAW_CLOSE_ANGLE = 110;    // kẹp kẹp chặt rác

static const int BIN_NEUTRAL_ANGLE = 90;    // thùng ở vị trí trung gian
static const int BIN_METAL_ANGLE = 0;       // vị trí thùng rác kim loại
static const int BIN_NON_METAL_ANGLE = 180; // vị trí thùng rác không kim loại

void manipulatorInit() {
  for (uint8_t i = 0; i < SERVO_COUNT; i++) {
    servos[i].attach(servoPins[i]);
    servos[i].write(90);
  }
  pinMode(METAL_SENSOR_PIN, INPUT);
}

void manipulatorUpdate() {
  // Hiện tại không làm gì khi rảnh; servo giữ nguyên vị trí.
}

bool metalIsDetected() {
  int state = digitalRead(METAL_SENSOR_PIN);
  return state == HIGH;
}

void manipulatorPickupAndSort() {
  // 1) Hạ tay gắp xuống vị trí gắp, mở kẹp
  servos[0].write(ARM_GRAB_ANGLE);
  servos[1].write(CLAW_OPEN_ANGLE);
  servos[2].write(CLAW_OPEN_ANGLE);
  servos[3].write(BIN_NEUTRAL_ANGLE);
  delay(500);

  // 2) Kẹp lại để gom rác vào lồng
  servos[1].write(CLAW_CLOSE_ANGLE);
  servos[2].write(CLAW_CLOSE_ANGLE);
  delay(500);

  // 3) Nâng tay gắp lên mang rác tới vị trí kiểm tra
  servos[0].write(ARM_UP_ANGLE);
  delay(600);

  // 4) Đọc cảm biến kim loại
  bool isMetal = metalIsDetected();

  // 5) Quay thùng rác tới loại tương ứng
  if (isMetal) {
    servos[3].write(BIN_METAL_ANGLE);
  } else {
    servos[3].write(BIN_NON_METAL_ANGLE);
  }
  delay(600);

  // 6) Hạ tay gắp xuống vị trí đổ rác
  servos[0].write(ARM_DUMP_ANGLE);
  delay(500);

  // 7) Mở kẹp để thả rác vào thùng
  servos[1].write(CLAW_OPEN_ANGLE);
  servos[2].write(CLAW_OPEN_ANGLE);
  delay(500);

  // 8) Kéo tay gắp lên lại và đưa các servo về vị trí trung gian ban đầu
  servos[0].write(ARM_UP_ANGLE);
  delay(500);

  servos[1].write(CLAW_CLOSE_ANGLE);      // có thể giữ kẹp hơi đóng
  servos[2].write(CLAW_CLOSE_ANGLE);
  servos[3].write(BIN_NEUTRAL_ANGLE);
  delay(500);
}
