#include "stats.h"

struct Stat {
  uint32_t n, sum, lo, hi;
};
static Stat lat[2];   // 0 = cập nhật nhanh, 1 = làm tươi toàn màn
static uint32_t openMs = 0;

void statsAdd(const char* screen, bool full, uint32_t wait, uint32_t draw) {
  uint32_t total = wait + draw;
  Stat& s = lat[full];
  if (!s.n || total < s.lo) s.lo = total;
  if (total > s.hi) s.hi = total;
  s.sum += total;
  s.n++;
  Serial.printf("LAT,%s,%s,%u,%u,%u\n", screen, full ? "full" : "partial",
                (unsigned)wait, (unsigned)draw, (unsigned)total);
}

void statsOpen(uint32_t ms) {
  openMs = ms;
  Serial.printf("OPEN,%u\n", (unsigned)ms);
}

void statsReport(String lines[5]) {
  const char* names[] = { "Nhanh", "Đầy" };
  for (int i = 0; i < 2; i++) {
    Stat& s = lat[i];
    lines[i * 2] = String(names[i]) + ": TB " + String(s.n ? s.sum / s.n : 0) + "ms (" + String(s.n) + ")";
    lines[i * 2 + 1] = "  " + String(s.lo) + " - " + String(s.hi) + " ms";
  }
  lines[4] = "Mở sách: " + String(openMs) + " ms";
}
