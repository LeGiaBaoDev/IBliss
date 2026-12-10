#pragma once
#include <Arduino.h>
struct Input {
  int steps;                  // xoay encoder + Prev/Next
  bool back, home, select;
  uint32_t at;                // millis() của thao tác sớm nhất đang chờ, 0 nếu không có
};
void inputBegin();
Input inputRead();
