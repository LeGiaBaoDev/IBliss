#include <LittleFS.h>
#include <Preferences.h>
#include "config.h"
#include "text.h"
#include "library.h"

static Preferences prefs;
static String names[MAX_BOOKS];
static int count = 0;
static char* text = nullptr;
static int textLen = 0;
static int starts[MAX_PAGES];
static int pages = 1, page = 0;
static String current;

// Khóa NVS tối đa 15 ký tự nên dùng mã băm của tên file
static String key(const String& name) {
  uint32_t h = 2166136261u;
  for (unsigned i = 0; i < name.length(); i++) h = (h ^ (uint8_t)name[i]) * 16777619u;
  return "o" + String(h, HEX);
}

void libBegin() {
  prefs.begin("reader", false);
  if (!LittleFS.begin(true)) Serial.println("LOI: LittleFS, kiem tra Partition Scheme");
  LittleFS.mkdir("/books");
}

void libScan() {
  count = 0;
  File dir = LittleFS.open("/books");
  for (File f = dir.openNextFile(); f && count < MAX_BOOKS; f = dir.openNextFile()) {
    names[count++] = f.name();
    f.close();
  }
  dir.close();
}

int libCount() { return count; }
const String& libName(int i) { return names[i]; }

static bool openFile(const String& path, const String& id, int cols, int lines) {
  File f = LittleFS.open(path);
  if (!f) return false;
  int size = f.size();
  if (size > MAX_SIZE) size = MAX_SIZE;
  free(text);
  text = (char*)ps_malloc(size + 1);
  if (!text) text = (char*)malloc(size + 1);
  if (!text) { f.close(); return false; }
  int got = f.read((uint8_t*)text, size);
  f.close();
  textLen = cleanText(text, got);
  current = id;

  // Chia trang, rồi tìm trang chứa vị trí đã lưu (đổi cỡ chữ vẫn đúng chỗ)
  int saved = prefs.getInt(key(current).c_str(), 0);
  int pos = 0;
  pages = 0;
  page = 0;
  while (pos < textLen && pages < MAX_PAGES) {
    if (pos <= saved) page = pages;
    starts[pages++] = pos;
    for (int l = 0; l < lines && pos < textLen; l++) {
      int next;
      wrapLine(text, textLen, pos, cols, next);
      pos = next;
    }
  }
  if (pages == 0) { starts[0] = 0; pages = 1; }
  return true;
}

bool libOpen(int i, int cols, int lines) {
  return openFile("/books/" + names[i], names[i], cols, lines);
}

// Tên sách không chứa '/', nên khóa "/note" không bị trùng
bool libOpenNote(int cols, int lines) {
  if (!LittleFS.exists(NOTE_PATH)) LittleFS.open(NOTE_PATH, "w").close();
  return openFile(NOTE_PATH, "/note", cols, lines);
}

bool libTurn(int steps) {
  int p = constrain(page + steps, 0, pages - 1);
  if (p == page) return false;
  page = p;
  prefs.putInt(key(current).c_str(), starts[page]);
  return true;
}

int libPage() { return page; }
int libPageCount() { return pages; }
const char* libText() { return text; }
int libLen() { return textLen; }
int libPageStart() { return starts[page]; }
void libForget(const String& name) { prefs.remove(key(name).c_str()); }

bool bigFont() { return prefs.getBool("big", true); }
void toggleBigFont() { prefs.putBool("big", !bigFont()); }
int refreshEvery() { return prefs.getInt("full", 8); }
void cycleRefreshEvery() {
  int n = refreshEvery();
  prefs.putInt("full", n == 4 ? 8 : n == 8 ? 16 : 4);
}
