#include <SPI.h>
#include <GxEPD2_BW.h>
#include <U8g2_for_Adafruit_GFX.h>
#include "config.h"
#include "text.h"
#include "library.h"
#include "ui.h"

static GxEPD2_BW<GxEPD2_420_GDEY042T81, GxEPD2_420_GDEY042T81::HEIGHT>
  display(GxEPD2_420_GDEY042T81(PIN_CS, PIN_DC, PIN_RST, PIN_BUSY));

// Vẽ mỗi điểm thành ô scale x scale để có chữ lớn
class Scaled : public Adafruit_GFX {
public:
  Scaled(int s) : Adafruit_GFX(400 / s, 300 / s), scale(s) {}
  void drawPixel(int16_t x, int16_t y, uint16_t color) override {
    ::display.fillRect(x * scale, y * scale, scale, scale, color);
  }
private:
  int scale;
};
static Scaled doubled(2), huge(8);
static U8G2_FOR_ADAFRUIT_GFX u8g2;

static void useFont(bool big) {
  if (big) u8g2.begin(doubled);
  else u8g2.begin(display);
  u8g2.setFont(u8g2_font_unifont_t_vietnamese2);
  u8g2.setFontMode(1);
  u8g2.setForegroundColor(GxEPD_BLACK);
}

static void print(int x, int y, const char* s) {
  u8g2.setCursor(x, y);
  u8g2.print(s);
}

static void start(bool full) {
  if (full) display.setFullWindow();
  else display.setPartialWindow(0, 0, 400, 300);
  display.firstPage();
}

void uiBegin() {
  SPI.begin(PIN_SCLK, -1, PIN_MOSI, PIN_CS);
  display.init(115200, true, 2, false);
}

int uiCols(bool big) { return big ? 24 : 48; }
int uiLines(bool big) { return big ? 7 : 14; }

static void title(const char* t) {
  print(6, 15, t);
  display.drawFastHLine(0, 40, 400, GxEPD_BLACK);
}

void uiMenu(const char* t, const String* items, int count, int sel, bool full) {
  start(full);
  do {
    display.fillScreen(GxEPD_WHITE);
    useFont(true);
    title(t);
    int first = (sel / 4) * 4;
    for (int i = first; i < count && i < first + 4; i++) {
      int y = 24 + (i - first) * 31;   // đơn vị đã nhân đôi
      if (i == sel) {
        display.fillRect(8, y * 2, 384, 52, GxEPD_BLACK);
        u8g2.setForegroundColor(GxEPD_WHITE);
      }
      print(8, y + 19, items[i].c_str());
      u8g2.setForegroundColor(GxEPD_BLACK);
    }
  } while (display.nextPage());
  display.powerOff();
}

void uiInfo(const char* t, const String* lines, int count) {
  start(false);
  do {
    display.fillScreen(GxEPD_WHITE);
    useFont(true);
    title(t);
    for (int i = 0; i < count; i++) print(6, 44 + i * 22, lines[i].c_str());
  } while (display.nextPage());
  display.powerOff();
}

void uiClock(const char* time, const char* date, bool full) {
  start(full);
  do {
    display.fillScreen(GxEPD_WHITE);
    useFont(true);
    title("ĐỒNG HỒ");
    print(6, 135, date);
    u8g2.begin(huge);
    u8g2.setFont(u8g2_font_unifont_t_vietnamese2);
    u8g2.setFontMode(1);
    u8g2.setForegroundColor(GxEPD_BLACK);
    print(5, 22, time);   // "HH:MM" rộng 40 điểm x 8 = 320
  } while (display.nextPage());
  display.powerOff();
}

void uiPage(bool big, bool full) {
  int scale = big ? 2 : 1;
  int height = 300 / scale;
  start(full);
  do {
    display.fillScreen(GxEPD_WHITE);
    useFont(big);
    int pos = libPageStart();
    for (int l = 0; l < uiLines(big) && pos < libLen(); l++) {
      int next;
      int end = wrapLine(libText(), libLen(), pos, uiCols(big), next);
      char line[200];
      int n = min(end - pos, (int)sizeof(line) - 1);
      memcpy(line, libText() + pos, n);
      line[n] = 0;
      print(big ? 4 : 8, 15 + l * (big ? 17 : 19), line);
      pos = next;
    }
    display.drawFastHLine(0, (height - 18) * scale, 400, GxEPD_BLACK);
    char footer[24];
    snprintf(footer, sizeof(footer), "%d/%d", libPage() + 1, libPageCount());
    print(big ? 4 : 8, height - 2, footer);
  } while (display.nextPage());
  display.powerOff();
}
