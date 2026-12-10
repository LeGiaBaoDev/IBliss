# E-Paper Pocket

Máy đọc sách bỏ túi dùng ESP32-S3 và màn e-paper 4.2" 400×300.

## Đã có
- Menu điều khiển bằng encoder và 5 nút
- Đọc file `.txt` tiếng Việt, nhớ vị trí đang đọc, 2 cỡ chữ
- Tải và xoá sách qua Wi-Fi (lưu trong flash)

## Chưa có
Thẻ SD, audio, pin, vỏ máy, app điện thoại, cloud.

## Phần cứng
- GOOUUU ESP32-S3-CAM (N16R8)
- WeAct Studio 4.2" e-paper đen trắng (SSD1683)
- Module rotary encoder, 5 nút nhấn, 2 breadboard

Sơ đồ chân: [docs/pinout.md](docs/pinout.md). Lỗi đã gặp: [docs/lessons.md](docs/lessons.md).

## Build (Arduino IDE)
1. Cài board `esp32` của Espressif.
2. Cài thư viện `GxEPD2`, `Adafruit GFX`, `U8g2_for_Adafruit_GFX`.
3. Tools: ESP32S3 Dev Module, Flash 16MB, PSRAM OPI, USB CDC On Boot Disabled,
   Partition Scheme `Default 4MB with spiffs`.
4. Mở `firmware/pocket/pocket.ino`, Upload qua cổng TTL.

Đổi `AP_PASS` trong `firmware/pocket/config.h` trước khi dùng.

## Cấu trúc
| File | Nhiệm vụ |
|---|---|
| `pocket.ino` | Điều hướng màn hình |
| `ui.*` | Vẽ lên e-paper |
| `input.*` | Nút và encoder |
| `library.*` | Sách, vị trí đọc, cài đặt |
| `web.*` | Wi-Fi và trang tải sách |
| `text.*` | Xử lý UTF-8, ngắt dòng |
| `config.h` | Chân và hằng số |
