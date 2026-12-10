#include <WiFi.h>
#include <WebServer.h>
#include <LittleFS.h>
#include "config.h"
#include "text.h"
#include "library.h"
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
