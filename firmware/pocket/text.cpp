#include <string.h>
#include <stdint.h>
#include "text.h"

static int charLen(uint8_t c) {
  return c >= 0xF0 ? 4 : c >= 0xE0 ? 3 : c >= 0xC0 ? 2 : 1;
}

int cleanText(char* s, int n) {
  static const char* FROM[] = { "\xEF\xBB\xBF", "“", "”", "‘", "’", "–", "—", "…", "\xC2\xA0" };
  static const char* TO[]   = { "",             "\"", "\"", "'", "'", "-", "-", "...", " " };
  int r = 0, w = 0;
  while (r < n) {
    int len = charLen(s[r]);
    if (r + len > n) len = n - r;
    char ch[5] = { 0 };
    memcpy(ch, s + r, len);
    r += len;
    if (ch[0] == '\r') continue;
    if (ch[0] == '\t') ch[0] = ' ';
    const char* out = ch;
    for (int i = 0; i < 9; i++)
      if (strcmp(ch, FROM[i]) == 0) { out = TO[i]; break; }
    int m = strlen(out);   // không bao giờ dài hơn ký tự gốc
    memmove(s + w, out, m);
    w += m;
  }
  s[w] = 0;
  return w;
}

int foldAscii(char* s, int n) {
  static const char* GROUPS[] = {
    "àáạảãâầấậẩẫăằắặẳẵ", "ÀÁẠẢÃÂẦẤẬẨẪĂẰẮẶẲẴ", "èéẹẻẽêềếệểễ", "ÈÉẸẺẼÊỀẾỆỂỄ",
    "ìíịỉĩ", "ÌÍỊỈĨ", "òóọỏõôồốộổỗơờớợởỡ", "ÒÓỌỎÕÔỒỐỘỔỖƠỜỚỢỞỠ",
    "ùúụủũưừứựửữ", "ÙÚỤỦŨƯỪỨỰỬỮ", "ỳýỵỷỹ", "ỲÝỴỶỸ", "đ", "Đ" };
  static const char BASES[] = "aAeEiIoOuUyYdD";
  int r = 0, w = 0;
  while (r < n) {
    int len = charLen(s[r]);
    if (r + len > n) len = n - r;
    char ch[5] = { 0 };
    memcpy(ch, s + r, len);
    r += len;
    uint8_t a = ch[0], b = ch[1];
    if (a < 0x80) { s[w++] = ch[0]; continue; }
    if (a == 0xCC || (a == 0xCD && b <= 0xAF)) continue;   // dấu rời
    char out = '_';
    for (int g = 0; g < 14; g++)
      if (len > 1 && strstr(GROUPS[g], ch)) { out = BASES[g]; break; }
    s[w++] = out;
  }
  s[w] = 0;
  return w;
}

int wrapLine(const char* t, int len, int pos, int cols, int& next) {
  int i = pos, chars = 0, space = -1;
  while (i < len && t[i] != '\n' && chars < cols) {
    if (t[i] == ' ') space = i;
    i++;
    while (i < len && (t[i] & 0xC0) == 0x80) i++;
    chars++;
  }
  if (i < len && t[i] != '\n' && t[i] != ' ' && space > pos) i = space;
  next = i;
  if (next < len && (t[next] == ' ' || t[next] == '\n')) next++;
  return i;
}
