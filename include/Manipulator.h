#ifndef MANIPULATOR_H
#define MANIPULATOR_H

#include <Arduino.h>

void manipulatorInit();
void manipulatorUpdate();       // gọi trong loop khi ở trạng thái rảnh (có thể để trống)
bool metalIsDetected();         // true nếu cảm biến kim loại phát hiện kim loại
void manipulatorPickupAndSort();  // chu trình gắp và phân loại rác

#endif // MANIPULATOR_H
