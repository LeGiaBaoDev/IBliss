#include <WiFi.h>
#include <WebServer.h>
#include <LittleFS.h>
#include <sys/time.h>
#include "config.h"
#include "text.h"
#include "library.h"
#include "net.h"
#include "web.h"

static WebServer server(80);
static File uploadFile;
static String uploadName;
static String message;

// Tên file chỉ gồm chữ, số, '-', '_', khoảng trắng
static String safeName(const String& name) {
  char buf[200];
  strlcpy(buf, name.c_str(), sizeof(buf));
  foldAscii(buf, strlen(buf));
  String out;
  for (int i = 0; buf[i] && out.length() < 22; i++) {
    char c = buf[i];
    if (c == '.') break;
    out += (isalnum((unsigned char)c) || c == '-' || c == ' ') ? c : '_';
  }
  if (!out.length()) out = "sach";
  return out + ".txt";
}

static void goRoot();

static String escapeHtml(String s) {
  s.replace("&", "&amp;");
  s.replace("<", "&lt;");
  return s;
}

static String readNote() {
  File f = LittleFS.open(NOTE_PATH);
  if (!f) return "";
  String s = f.readString();
  f.close();
  return s;
}

static void handleNote() {
  String note = server.arg("note");
  if (note.length() > MAX_NOTE) {
    message = "Ghi chú quá dài, chưa lưu";
  } else {
    File f = LittleFS.open(NOTE_PATH, "w");
    bool ok = f && f.print(note) == note.length();
    if (f) f.close();
    libForget("/note");
    message = ok ? "Đã lưu ghi chú" : "Không lưu được ghi chú";
  }
  goRoot();
}

static void handleWifi() {
  String ssid = server.arg("ssid");
  if (ssid.length()) {
    netSave(ssid, server.arg("pass"));
    message = "Đã lưu Wi-Fi. Trên máy: Back, vào Đồng hồ, bấm Select.";
  }
  goRoot();
}

// Điện thoại gửi giờ (giây UTC) khi mở trang
static void handleTime() {
  long t = server.arg("t").toInt();
  if (t > 1700000000L) {
    timeval tv = { (time_t)t, 0 };
    settimeofday(&tv, nullptr);
  }
  server.send(204);
}

static void handleRoot() {
  String html = "<meta charset=utf-8><meta name=viewport content='width=device-width'>"
                "<body style='font-family:sans-serif;padding:16px'><h2>E-Paper Pocket</h2>";
  if (message.length()) html += "<p><b>" + message + "</b></p>";
  html += "<form method=post action=/upload enctype=multipart/form-data>"
          "<input type=file name=f accept=.txt required> <button>Tải lên</button></form><hr>";
  libScan();
  for (int i = 0; i < libCount(); i++) {
    String n = safeName(libName(i));
    html += "<form method=post action=/delete>" + n +
            " <input type=hidden name=name value='" + n + "'><button>Xoá</button></form>";
  }
  html += "<p>Còn trống: " + String((LittleFS.totalBytes() - LittleFS.usedBytes()) / 1024) + " KB</p>";
  html += "<hr><h3>Wi-Fi nhà (để lấy giờ)</h3>";
  if (netSsid().length()) html += "<p>Đang lưu: " + escapeHtml(netSsid()) + "</p>";
  html += "<form method=post action=/wifi><input name=ssid placeholder='Tên Wi-Fi' required> "
          "<input name=pass type=password placeholder='Mật khẩu'> <button>Lưu</button></form>";
  html += "<hr><h3>Ghi chú</h3><form method=post action=/note>"
          "<textarea name=note rows=8 style='width:100%'>" + escapeHtml(readNote()) +
          "</textarea><button>Lưu ghi chú</button></form>"
          "<script>fetch('/time',{method:'POST',body:new URLSearchParams({t:Math.floor(Date.now()/1000)})})</script>";
  server.send(200, "text/html; charset=utf-8", html);
}

static void goRoot() {
  server.sendHeader("Location", "/");
  server.send(303);
}

static void handleUpload() {
  HTTPUpload& up = server.upload();
  if (up.status == UPLOAD_FILE_START) {
    String raw = up.filename;
    raw.toLowerCase();
    if (!raw.endsWith(".txt")) { message = "Chỉ nhận file .txt"; return; }
    uploadName = safeName(up.filename);
    uploadFile = LittleFS.open("/books/" + uploadName, "w");
    message = uploadFile ? "" : "Không tạo được file";
  } else if (up.status == UPLOAD_FILE_WRITE && uploadFile) {
    if (up.totalSize + up.currentSize > MAX_SIZE ||
        uploadFile.write(up.buf, up.currentSize) != up.currentSize) {
      uploadFile.close();
      LittleFS.remove("/books/" + uploadName);
      message = "File quá lớn (tối đa 300 KB) hoặc hết chỗ";
    }
  } else if (up.status == UPLOAD_FILE_END && uploadFile) {
    uploadFile.close();
    libForget(uploadName);
    message = "Đã tải lên: " + uploadName;
  } else if (up.status == UPLOAD_FILE_ABORTED && uploadFile) {
    uploadFile.close();
    LittleFS.remove("/books/" + uploadName);
  }
}

static void handleDelete() {
  String n = server.arg("name");
  if (n == safeName(n) && LittleFS.remove("/books/" + n)) {
    libForget(n);
    message = "Đã xoá: " + n;
  }
  goRoot();
}

void webBegin() {
  server.on("/", HTTP_GET, handleRoot);
  server.on("/upload", HTTP_POST, goRoot, handleUpload);
  server.on("/delete", HTTP_POST, handleDelete);
  server.on("/note", HTTP_POST, handleNote);
  server.on("/time", HTTP_POST, handleTime);
  server.on("/wifi", HTTP_POST, handleWifi);
}

void webStart() {
  message = "";
  WiFi.mode(WIFI_AP);
  WiFi.softAP(AP_NAME, AP_PASS);
  server.begin();
}

void webStop() {
  server.stop();
  WiFi.softAPdisconnect(true);
  WiFi.mode(WIFI_OFF);
}

void webLoop() { server.handleClient(); }
