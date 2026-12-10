# E-Paper Pocket

Máy đọc sách bỏ túi dùng ESP32-S3 và màn e-paper 4.2" 400×300.

## Đã có
- Menu điều khiển bằng encoder và 5 nút
- Đọc file `.txt` tiếng Việt, nhớ vị trí đang đọc, 2 cỡ chữ
- Tải và xoá sách qua Wi-Fi (lưu trong flash)
- Nhiều ghi chú (tối đa 20, mỗi cái 4000 byte, có tiêu đề), soạn qua Wi-Fi, đọc trên máy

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
| `web.*` | Wi-Fi, trang web và API JSON |
| `notes.*` | Nhiều ghi chú: lưu, đọc, chuyển ghi chú cũ |
| `text.*` | Xử lý UTF-8, ngắt dòng |
| `config.h` | Chân và hằng số |

## Ghi chú
Mỗi ghi chú là một file `/notes/<id>.txt` trong LittleFS: dòng đầu là tiêu đề (tối đa 60 byte),
phần còn lại là nội dung. Tổng mỗi file tối đa 4000 byte, tối đa 20 ghi chú.
Ghi chú duy nhất của bản cũ (`/notes.txt`) tự chuyển thành ghi chú số 1 tiêu đề "Ghi chú" khi khởi động.
Trên máy: Home, Ghi chú. Núm xoay chọn, Select mở, Back về danh sách, Home về menu.

## API
Máy ở mục Wi-Fi sẽ phát mạng `Pocket` (mật khẩu `AP_PASS` trong `config.h`). Địa chỉ: `http://192.168.4.1`.
Phản hồi luôn là JSON, có `Access-Control-Allow-Origin: *`. Lỗi: mã HTTP kèm `{"error":"..."}`.
Trang `/` là một trang HTML nhỏ dùng chính các API này.

| Method, đường dẫn | Tham số | Trả về |
|---|---|---|
| `GET /api/info` | không | `{"free":<KB>,"ssid":"...","books":[{"name","size"}]}` |
| `POST /api/upload` | multipart, trường `f`, file `.txt` tối đa 300 KB | `{"name":"x.txt"}`. Lỗi 400: `only .txt`, `cannot create file`, `too large (max 300 KB) or storage full` |
| `POST /api/delete` | form `name` (tên sách trong `books`) | `{"ok":true}`, hoặc 404 `not found` |
| `GET /api/notes` | không | `{"notes":[{"id":1,"title":"...","size":27}]}`, xếp theo `id` |
| `GET /api/notes/<id>` | không | `{"id":1,"title":"...","body":"..."}`, hoặc 404 `not found` |
| `POST /api/notes` | form `title`, `body` | `{"id":N}` (id nhỏ nhất còn trống). Lỗi: 409 `too many notes (max 20)`, 413 `note too large (max 4000 bytes)`, 400 `title too long (max 60 bytes)`, 500 `write failed` |
| `POST /api/notes/<id>` | form `title`, `body` | `{"id":N}`, hoặc 404 `not found`, cùng các lỗi 413, 400, 500 như trên |
| `POST /api/notes/delete` | form `id` | `{"ok":true}`, hoặc 404 `not found` |
| `POST /api/wifi` | form `ssid` (bắt buộc), `pass` | `{"ok":true}`, hoặc 400 `ssid required` |
| `POST /api/time` | form `t` (giây UTC, lớn hơn 1700000000) | `{"ok":true}`, hoặc 400 `bad time` |

Giới hạn ghi chú: tiêu đề và nội dung cộng dấu xuống dòng ngăn cách không quá 4000 byte. Tiêu đề rỗng thành `(không tên)`,
xuống dòng trong tiêu đề thành khoảng trắng. API `/api/note` (số ít) của bản cũ đã bỏ.

```bash
H=http://192.168.4.1
curl -s $H/api/info
curl -s $H/api/notes
curl -s $H/api/notes/1
curl -s -X POST --data-urlencode "title=Việc tuần này" --data-urlencode "body=Hàn lại mạch." $H/api/notes
curl -s -X POST --data-urlencode "title=Đã sửa" --data-urlencode "body=Nội dung mới" $H/api/notes/2
curl -s -X POST -d "id=2" $H/api/notes/delete
curl -s -F "f=@sach.txt" $H/api/upload
curl -s -X POST -d "name=sach.txt" $H/api/delete
```
