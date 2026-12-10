#pragma once
// Xử lý chuỗi UTF-8, không phụ thuộc phần cứng
int cleanText(char* s, int n);   // bỏ BOM, CR; đổi ngoặc cong, gạch dài. Giữ dấu tiếng Việt
int foldAscii(char* s, int n);   // bỏ dấu tiếng Việt (dùng cho tên file)
// Dòng bắt đầu ở pos: trả về vị trí kết thúc, next là đầu dòng kế
int wrapLine(const char* t, int len, int pos, int cols, int& next);
