#include <LittleFS.h>
#include "config.h"
#include "library.h"
#include "notes.h"

static NoteInfo list[MAX_NOTES];
static int count = 0;

String notePath(int id) { return String(NOTES_DIR) + "/" + id + ".txt"; }

int noteCount() { return count; }
const NoteInfo& noteAt(int i) { return list[i]; }

void notesScan() {
  count = 0;
  File dir = LittleFS.open(NOTES_DIR);
  for (File f = dir.openNextFile(); f; f = dir.openNextFile()) {
    String name = f.name();
    int id = name.toInt();
    if (id > 0 && name == String(id) + ".txt" && count < MAX_NOTES) {
      String title = f.readStringUntil('\n');
      title.trim();
      int i = count++;
      while (i > 0 && list[i - 1].id > id) { list[i] = list[i - 1]; i--; }
      list[i] = { id, title, (int)f.size() };
    }
    f.close();
  }
  dir.close();
}

bool noteRead(int id, String& title, String& body) {
  File f = LittleFS.open(notePath(id));
  if (!f) return false;
  title = f.readStringUntil('\n');
  body = f.readString();
  f.close();
  return true;
}

// Ghi ra file tạm rồi đổi tên: mất điện giữa chừng không làm hỏng ghi chú cũ
static bool writeNote(int id, const String& title, const String& body) {
  String tmp = String(NOTES_DIR) + "/tmp";
  File f = LittleFS.open(tmp, "w");
  if (!f) return false;
  size_t want = title.length() + 1 + body.length();
  size_t got = f.print(title) + f.print('\n') + f.print(body);
  f.close();
  if (got != want) { LittleFS.remove(tmp); return false; }
  if (LittleFS.rename(tmp, notePath(id))) return true;
  LittleFS.remove(notePath(id));
  return LittleFS.rename(tmp, notePath(id));
}

int noteSave(int id, String title, const String& body) {
  title.replace("\r", " ");
  title.replace("\n", " ");
  title.trim();
  if (!title.length()) title = "(không tên)";
  if (title.length() > MAX_TITLE) return NOTE_TITLE_LONG;
  if (title.length() + 1 + body.length() > MAX_NOTE) return NOTE_TOO_BIG;
  notesScan();
  if (id <= 0) {
    if (count >= MAX_NOTES) return NOTE_FULL;
    for (id = 1;; id++) {
      bool used = false;
      for (int i = 0; i < count; i++) used |= list[i].id == id;
      if (!used) break;
    }
  } else if (!LittleFS.exists(notePath(id))) {
    return NOTE_MISSING;
  }
  if (!writeNote(id, title, body)) return NOTE_IO;
  libForget("/n" + String(id));   // nội dung đổi: đọc lại từ đầu
  return id;
}

bool noteDelete(int id) {
  if (!LittleFS.remove(notePath(id))) return false;
  libForget("/n" + String(id));
  return true;
}

// Ghi chú duy nhất của bản cũ (/notes.txt) thành ghi chú số 1. File cũ chỉ bị xoá sau khi
// file mới đã đủ byte. Giới hạn 4000 byte không áp cho ghi chú chuyển sang (cũ vốn cho 4000 byte nội dung).
void notesBegin() {
  LittleFS.mkdir(NOTES_DIR);
  LittleFS.remove(String(NOTES_DIR) + "/tmp");
  if (!LittleFS.exists(NOTE_PATH)) return;
  File f = LittleFS.open(NOTE_PATH);
  if (!f) return;   // không đọc được thì giữ nguyên
  String old = f.readString();
  size_t size = f.size();
  f.close();
  if (size == 0) { LittleFS.remove(NOTE_PATH); return; }
  if (old.length() != size) return;   // đọc thiếu thì không xoá gì
  notesScan();
  int id = 1;
  for (bool used = true; used; id++) {
    used = false;
    for (int i = 0; i < count; i++) used |= list[i].id == id;
    if (!used) break;
  }
  if (writeNote(id, "Ghi chú", old)) {
    LittleFS.remove(NOTE_PATH);
    Serial.printf("NOTES,migrated,%d\n", id);
  }
}
