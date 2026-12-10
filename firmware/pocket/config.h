#pragma once
// Màn e-paper (SPI)
#define PIN_SCLK 12   // SCL trên màn
#define PIN_MOSI 11   // SDA trên màn
#define PIN_CS   10
#define PIN_DC    9
#define PIN_RST   8
#define PIN_BUSY  7
// Encoder
#define ENC_CLK 4
#define ENC_DT  5
#define ENC_SW  6
// Nút bấm
#define BTN_BACK   1
#define BTN_HOME  21
#define BTN_SELECT 47
#define BTN_PREV  13
#define BTN_NEXT  14
// Wi-Fi để tải sách (mật khẩu tối thiểu 8 ký tự, nên đổi)
#define AP_NAME "Pocket"
#define AP_PASS "pocket123"
// Giới hạn
#define MAX_BOOKS 50
#define MAX_PAGES 6000
#define MAX_SIZE (300 * 1024)
#define MAX_NOTE 4000   // byte cho cả tiêu đề, dấu xuống dòng và nội dung
#define NOTE_PATH "/notes.txt"   // bản cũ, chỉ dùng để chuyển sang /notes
#define NOTES_DIR "/notes"
#define MAX_NOTES 20
#define MAX_TITLE 60
