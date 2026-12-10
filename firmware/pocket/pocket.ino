// E-Paper Pocket: điều hướng giữa các màn hình
#include "config.h"
#include "input.h"
#include "library.h"
#include "ui.h"
#include "web.h"

enum { HOME, LIST, READER, UPLOAD, SETTINGS };
int screenId = HOME;
int homeSel = 0, bookSel = 0, setSel = 0, turns = 0;

int wrap(int value, int count) { return ((value % count) + count) % count; }

void show(bool full = false) {
  if (screenId == HOME) {
    String items[] = { "Sách", "Tải sách (Wi-Fi)", "Cài đặt" };
    uiMenu("POCKET", items, 3, homeSel, full);
  } else if (screenId == LIST) {
    static String items[MAX_BOOKS];
    for (int i = 0; i < libCount(); i++) items[i] = libName(i).substring(0, libName(i).length() - 4);
    uiMenu(libCount() ? "SÁCH" : "CHƯA CÓ SÁCH", items, libCount(), bookSel, full);
  } else if (screenId == SETTINGS) {
    String items[] = { String("Cỡ chữ: ") + (bigFont() ? "Lớn" : "Nhỏ"),
                       "Làm tươi: " + String(refreshEvery()) + " trang" };
    uiMenu("CÀI ĐẶT", items, 2, setSel, full);
  } else if (screenId == UPLOAD) {
    String lines[] = { "Wi-Fi: " AP_NAME, "Mật khẩu: " AP_PASS, "Mở: 192.168.4.1", "", "Back khi xong" };
    uiInfo("TẢI SÁCH", lines, 5);
  } else {
    uiPage(bigFont(), full);
  }
}

void setup() {
  Serial.begin(115200);
  libBegin();
  webBegin();
  inputBegin();
  uiBegin();
  show(true);
}

void loop() {
  if (screenId == UPLOAD) webLoop();
  Input in = inputRead();

  if ((in.back || in.home) && screenId != HOME) {
    if (screenId == UPLOAD) webStop();
    screenId = (!in.home && screenId == READER) ? LIST : HOME;
    show();
  } else if (screenId == HOME) {
    if (in.steps) { homeSel = wrap(homeSel + in.steps, 3); show(); }
    if (in.select) {
      if (homeSel == 0) { libScan(); if (bookSel >= libCount()) bookSel = 0; screenId = LIST; }
      else if (homeSel == 1) { webStart(); screenId = UPLOAD; }
      else screenId = SETTINGS;
      show();
    }
  } else if (screenId == LIST && libCount() > 0) {
    if (in.steps) { bookSel = wrap(bookSel + in.steps, libCount()); show(); }
    if (in.select && libOpen(bookSel, uiCols(bigFont()), uiLines(bigFont()))) {
      screenId = READER;
      show(true);
    }
  } else if (screenId == SETTINGS) {
    if (in.steps) { setSel = wrap(setSel + in.steps, 2); show(); }
    if (in.select) {
      if (setSel == 0) toggleBigFont();
      else cycleRefreshEvery();
      show();
    }
  } else if (screenId == READER && in.steps && libTurn(in.steps)) {
    show(++turns % refreshEvery() == 0);
  }
  delay(5);
}
