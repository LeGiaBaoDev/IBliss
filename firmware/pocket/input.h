#pragma once
struct Input {
  int steps;                  // xoay encoder + Prev/Next
  bool back, home, select;
};
void inputBegin();
Input inputRead();
