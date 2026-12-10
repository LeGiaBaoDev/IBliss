#pragma once
#include <Arduino.h>
// Sách trong flash, vị trí đang đọc và cài đặt
void libBegin();
void libScan();
int libCount();
const String& libName(int i);
bool libOpen(int i, int cols, int lines);
bool libOpenNote(int id, int cols, int lines);
bool libTurn(int steps);          // true nếu đổi trang
int libPage();
int libPageCount();
const char* libText();
int libLen();
int libPageStart();
void libForget(const String& name);

bool bigFont();
void toggleBigFont();
int refreshEvery();
void cycleRefreshEvery();
