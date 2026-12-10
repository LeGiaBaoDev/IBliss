#pragma once
#include <Arduino.h>
void uiBegin();
int uiCols(bool big);
int uiLines(bool big);
void uiMenu(const char* title, const String* items, int count, int sel, bool full);
void uiInfo(const char* title, const String* lines, int count);
void uiPage(bool big, bool full);
void uiClock(const char* time, const char* date, bool full);
