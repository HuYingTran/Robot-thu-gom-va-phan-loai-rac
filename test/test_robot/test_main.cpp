#include <Arduino.h>
#include <unity.h>

#include "UltrasonicArray.h"

void setUp() {}
void tearDown() {}

// Test 1: kiểm tra số lượng cảm biến được khai báo
void test_ultrasonic_count() {
  TEST_ASSERT_EQUAL_UINT8(6, ULTRA_COUNT);
}

// Test 2: đảm bảo hàm ultrasonicReadIndex xử lý index sai an toàn
void test_ultrasonic_out_of_range() {
  long d = ultrasonicReadIndex(100);  // index > ULTRA_COUNT
  TEST_ASSERT_INT32_WITHIN(10, 400, d);  // giá trị trả về khoảng 400 cm ("không đo được")
}

void setup() {
  UNITY_BEGIN();

  RUN_TEST(test_ultrasonic_count);
  RUN_TEST(test_ultrasonic_out_of_range);

  UNITY_END();
}

void loop() {
  // Không dùng trong unit test
}
