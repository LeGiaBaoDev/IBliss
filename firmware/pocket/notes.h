#pragma once
#include <Arduino.h>
// Nhiều ghi chú, mỗi cái một file /notes/<id>.txt: dòng đầu là tiêu đề, phần còn lại là nội dung
struct NoteInfo { int id; String title; int size; };
enum { NOTE_FULL = -1, NOTE_TOO_BIG = -2, NOTE_TITLE_LONG = -3, NOTE_IO = -4, NOTE_MISSING = -5 };

void notesBegin();                 // tạo thư mục, chuyển /notes.txt cũ thành ghi chú số 1
void notesScan();                  // đọc danh sách, xếp theo id
int noteCount();
const NoteInfo& noteAt(int i);
String notePath(int id);
bool noteRead(int id, String& title, String& body);
int noteSave(int id, String title, const String& body);   // id <= 0: tạo mới. Trả id, hoặc mã lỗi âm
bool noteDelete(int id);
