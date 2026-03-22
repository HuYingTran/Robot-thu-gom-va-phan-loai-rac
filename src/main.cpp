#include <Arduino.h>

#include "MotorDriver.h"
#include "UltrasonicArray.h"
#include "Manipulator.h"

// Tham số điều khiển chuyển động
const int OBSTACLE_DISTANCE_CM = 20;      // < 20 cm coi như có vật cản
const int FORWARD_SPEED = 120;            // tốc độ đi thẳng (0..255)
const int TURN_SPEED = 110;               // tốc độ khi quay (0..255)
const int BACK_SPEED = 100;               // tốc độ khi lùi (0..255)
const int TRASH_DETECT_DISTANCE_CM = 15;  // khoảng cách cảm biến rác để bắt đầu gắp

// 2 cảm biến khoảng cách kiểm tra mức rác trong thùng (D4, D5)
// Khi khoảng cách tới cảm biến nhỏ hơn ngưỡng thì coi như thùng đầy
//  - D4 (Ultrasonic 4) = thùng kim loại
//  - D5 (Ultrasonic 5) = thùng rác thường
// Chân báo đầy BIN_FULL_ALARM_PIN xuất mức HIGH khi một trong 2 thùng đầy
//  ESP32 GPIO3  -> qua trở / transistor -> buzzer hoặc LED báo
const int BIN_FULL_DISTANCE_CM = 6;       // chỉnh theo cơ khí
const uint8_t BIN_FULL_ALARM_PIN = 3;     // GPIO dùng để báo đầy (buzzer/LED)
const unsigned long STARTUP_HOLD_MS = 3000;

static unsigned long gStartupMs = 0;
static bool gStartupReleased = false;

void setup() {
  Serial.begin(115200);

  motorInit();
  ultrasonicInit();
  manipulatorInit();

  pinMode(BIN_FULL_ALARM_PIN, OUTPUT);
  digitalWrite(BIN_FULL_ALARM_PIN, LOW);

  gStartupMs = millis();
  Serial.println("[SYS] Startup setup state: hold 3s before run");
}

void loop() {
  if (!gStartupReleased) {
    unsigned long elapsed = millis() - gStartupMs;
    if (elapsed < STARTUP_HOLD_MS) {
      motorStop();
      manipulatorUpdate();
      static int lastShownSecond = -1;
      int remainSec = (int)((STARTUP_HOLD_MS - elapsed + 999) / 1000);
      if (remainSec != lastShownSecond) {
        Serial.print("[SYS] Setup hold: ");
        Serial.print(remainSec);
        Serial.println("s");
        lastShownSecond = remainSec;
      }
      delay(50);
      return;
    }

    gStartupReleased = true;
    Serial.println("[SYS] Startup hold done -> robot active");
  }

  long distances[ULTRA_COUNT];
  ultrasonicReadAll(distances);

  Serial.print("D0:");
  Serial.print(distances[0]);
  Serial.print("cm  D1:");
  Serial.print(distances[1]);
  Serial.print("cm  D2:");
  Serial.print(distances[2]);
  Serial.print("cm  D3:");
  Serial.print(distances[3]);
  Serial.print("cm  D4:");
  Serial.print(distances[4]);
  Serial.print("cm  D5:");
  Serial.print(distances[5]);
  Serial.println("cm");

  // Đọc trạng thái cảm biến kim loại
  bool metalDetected = metalIsDetected();
  Serial.print("Metal: ");
  Serial.println(metalDetected ? "YES" : "NO");

  int frontDistance = distances[0];
  int leftDistance = distances[1];
  int rightDistance = distances[2];
  // Cảm biến thứ 4 (index 3) đặt phía trước để phát hiện rác
  int trashFrontDistance = distances[3];
  // Cảm biến 5,6 (index 4,5) đo mức rác trong 2 thùng
  int binMetalDistance = distances[4];
  int binNonMetalDistance = distances[5];

  // Kiểm tra thùng đầy và kích hoạt chân báo
  bool binFull = (binMetalDistance < BIN_FULL_DISTANCE_CM) ||
                 (binNonMetalDistance < BIN_FULL_DISTANCE_CM);
  digitalWrite(BIN_FULL_ALARM_PIN, binFull ? HIGH : LOW);

  // Ưu tiên nhặt rác khi MỘT TRONG HAI cảm biến phía trước phát hiện vật gần.
  bool trashDetectedByFrontSensor = frontDistance < TRASH_DETECT_DISTANCE_CM;
  bool trashDetectedByTrashSensor = trashFrontDistance < TRASH_DETECT_DISTANCE_CM;
  if (trashDetectedByFrontSensor || trashDetectedByTrashSensor) {
    motorStop();
    manipulatorPickupAndSort();
  } else if (frontDistance > OBSTACLE_DISTANCE_CM) {
    // Trước trống: đi thẳng
    motorSet(FORWARD_SPEED, FORWARD_SPEED);
  } else {
    // Có vật cản phía trước
    bool leftClear = leftDistance > OBSTACLE_DISTANCE_CM;
    bool rightClear = rightDistance > OBSTACLE_DISTANCE_CM;

    if (leftClear || rightClear) {
      // Một trong hai bên trống -> quay về phía khoảng trống lớn hơn
      if (leftDistance > rightDistance) {
        motorSet(-TURN_SPEED, TURN_SPEED);  // quay trái
      } else {
        motorSet(TURN_SPEED, -TURN_SPEED);  // quay phải
      }
      delay(300);  // quay trong một khoảng thời gian rồi vòng lặp sẽ đo lại
    } else {
      // Bị vây: cả 3 hướng đều gần -> lùi lại rồi đo lại rồi rẽ
      motorSet(-BACK_SPEED, -BACK_SPEED);
      delay(400);  // lùi
      motorStop();

      // Đo lại 3 cảm biến chính
      frontDistance = ultrasonicReadIndex(0);
      leftDistance = ultrasonicReadIndex(1);
      rightDistance = ultrasonicReadIndex(2);

      if (leftDistance > rightDistance) {
        motorSet(-TURN_SPEED, TURN_SPEED);  // ưu tiên rẽ trái
      } else {
        motorSet(TURN_SPEED, -TURN_SPEED);  // hoặc rẽ phải
      }
      delay(300);
    }
  }

  // Điều khiển cụm gắp (servo) - hiện tại chỉ quét để kiểm tra hoạt động
  manipulatorUpdate();
}