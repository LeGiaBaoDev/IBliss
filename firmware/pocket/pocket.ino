// E-Paper Pocket: điều hướng giữa các màn hình
#include <time.h>
#include "config.h"
#include "input.h"
#include "library.h"
#include "net.h"
#include "notes.h"
#include "stats.h"
#include "ui.h"
#include "web.h"

enum { HOME, LIST, READER, UPLOAD, SETTINGS, NOTE, CLOCK, LATENCY, NOTES };
const char* SCREENS[] = { "home", "list", "reader", "upload", "settings", "note", "clock", "latency", "notes" };
const int HOME_COUNT = 6;
uint32_t inputAt = 0;   // thời điểm thao tác đang xử lý
int shownMinute = -1;
int screenId = HOME;
int homeSel = 0, bookSel = 0, setSel = 0, noteSel = 0, turns = 0;

int wrap(int value, int count) { return ((value % count) + count) % count; }

String ellipsize(const String& s, int maxChars) {
  int chars = 0;
  for (unsigned i = 0; i < s.length(); i++) {
    if ((s[i] & 0xC0) != 0x80 && ++chars > maxChars) return s.substring(0, i) + "...";
  }
  return s;
}

void showClock(bool full) {
  char clockText[6] = "--:--";
  String date = netSsid().length() ? "Select: đồng bộ giờ" : "Mở Wi-Fi để cài đặt";
  time_t now = time(nullptr);
  if (now > 1700000000) {
    struct tm t;
    localtime_r(&now, &t);
    strftime(clockText, sizeof(clockText), "%H:%M", &t);
    char buf[16];
    strftime(buf, sizeof(buf), "%d/%m/%Y", &t);
    date = buf;
    shownMinute = t.tm_min;
  }
  uiClock(clockText, date.c_str(), full);
}

void syncClock() {
  String lines[] = { "Đang kết nối Wi-Fi...", netSsid() };
  uiInfo("ĐỒNG HỒ", lines, 2);
  if (!netSyncTime()) {
    String failed[] = { "Không lấy được giờ.", "Kiểm tra tên, mật khẩu", "và dùng mạng 2.4 GHz." };
    uiInfo("ĐỒNG HỒ", failed, 3);
    delay(3000);
  }
  inputRead();   // bỏ các lần bấm trong lúc chờ
}

void draw(bool full) {
  if (screenId == HOME) {
    String items[] = { "Sách", "Ghi chú", "Đồng hồ", "Wi-Fi", "Cài đặt", "Độ trễ" };
    uiMenu("IBLISS", items, HOME_COUNT, homeSel, full);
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
    uiInfo("WI-FI", lines, 5);
  } else if (screenId == CLOCK) {
    showClock(full);
  } else if (screenId == LATENCY) {
    String lines[5];
    statsReport(lines);
    uiInfo("ĐỘ TRỄ", lines, 5);
  } else if (screenId == NOTES) {
    if (noteCount() == 0) {
      String lines[] = { "Chưa có ghi chú.", "Mở Wi-Fi để viết." };
      uiInfo("GHI CHÚ", lines, 2);
    } else {
      static String items[MAX_NOTES];
      for (int i = 0; i < noteCount(); i++) items[i] = ellipsize(noteAt(i).title, 21);
      uiMenu("GHI CHÚ", items, noteCount(), noteSel, full);
    }
  } else {
    uiPage(bigFont(), full);
  }
}

// Vẽ màn hình và ghi lại độ trễ nếu do người dùng thao tác
void show(bool full = false) {
  uint32_t start = millis();
  draw(full);
  if (inputAt) {
    statsAdd(SCREENS[screenId], full, start - inputAt, millis() - start);
    inputAt = 0;
  }
}

bool openTimed(bool note) {
  uint32_t start = millis();
  bool big = bigFont();
  bool ok = note ? libOpenNote(noteAt(noteSel).id, uiCols(big), uiLines(big))
                 : libOpen(bookSel, uiCols(big), uiLines(big));
  if (ok) statsOpen(millis() - start);
  return ok;
}

void setup() {
  Serial.begin(115200);
  setenv("TZ", "ICT-7", 1);   // giờ Việt Nam
  tzset();
  libBegin();
  notesBegin();
  webBegin();
  inputBegin();
  uiBegin();
  show(true);
}

void loop() {
  if (screenId == UPLOAD) webLoop();
  Input in = inputRead();
  inputAt = in.at;

  if (screenId == CLOCK) {
    time_t now = time(nullptr);
    struct tm t;
    localtime_r(&now, &t);
    if (now > 1700000000 && t.tm_min != shownMinute) show();
  }

  if ((in.back || in.home) && screenId != HOME) {
    if (screenId == UPLOAD) webStop();
    screenId = in.home ? HOME : screenId == READER ? LIST : screenId == NOTE ? NOTES : HOME;
    show();
  } else if (screenId == HOME) {
    if (in.steps) { homeSel = wrap(homeSel + in.steps, HOME_COUNT); show(); }
    if (in.select) {
      if (homeSel == 0) { libScan(); if (bookSel >= libCount()) bookSel = 0; screenId = LIST; }
      else if (homeSel == 1) { notesScan(); if (noteSel >= noteCount()) noteSel = 0; screenId = NOTES; }
      else if (homeSel == 2) screenId = CLOCK;
      else if (homeSel == 3) { webStart(); screenId = UPLOAD; }
      else if (homeSel == 4) screenId = SETTINGS;
      else screenId = LATENCY;
      if (screenId == CLOCK && time(nullptr) < 1700000000 && netSsid().length()) {
        inputAt = 0;   // không tính thời gian chờ mạng vào độ trễ
        syncClock();
      }
      show(screenId == CLOCK);
    }
  } else if (screenId == LIST && libCount() > 0) {
    if (in.steps) { bookSel = wrap(bookSel + in.steps, libCount()); show(); }
    if (in.select && openTimed(false)) {
      screenId = READER;
      show(true);
    }
  } else if (screenId == NOTES && noteCount() > 0) {
    if (in.steps) { noteSel = wrap(noteSel + in.steps, noteCount()); show(); }
    if (in.select && openTimed(true)) {
      screenId = NOTE;
      show(true);
    }
  } else if (screenId == CLOCK) {
    if (in.select && netSsid().length()) {
      inputAt = 0;
      syncClock();
      show(true);
    }
  } else if (screenId == SETTINGS) {
    if (in.steps) { setSel = wrap(setSel + in.steps, 2); show(); }
    if (in.select) {
      if (setSel == 0) toggleBigFont();
      else cycleRefreshEvery();
      show();
    }
  } else if ((screenId == READER || screenId == NOTE) && in.steps && libTurn(in.steps)) {
    show(++turns % refreshEvery() == 0);
  }
  delay(5);
}
