#pragma once
#include <Arduino.h>
// Đo độ trễ: wait = từ lúc bấm đến lúc bắt đầu vẽ, draw = thời gian vẽ
void statsAdd(const char* screen, bool full, uint32_t wait, uint32_t draw);
void statsOpen(uint32_t ms);          // thời gian mở và chia trang sách
void statsReport(String lines[5]);
