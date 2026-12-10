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

static String uploadErr;   // rỗng = upload ổn

static void sendJson(int code, const String& body) {
  server.sendHeader("Access-Control-Allow-Origin", "*");
  server.send(code, "application/json; charset=utf-8", body);
}

static void sendErr(int code, const char* msg) {
  sendJson(code, String("{\"error\":\"") + msg + "\"}");
}

static String jsonEscape(String s) {
  s.replace("\\", "\\\\");
  s.replace("\"", "\\\"");
  s.replace("\n", "\\n");
  s.replace("\r", "");
  s.replace("\t", "\\t");
  return s;
}

static String readNote() {
  File f = LittleFS.open(NOTE_PATH);
  if (!f) return "";
  String s = f.readString();
  f.close();
  return s;
}

// GET /api/info -> {"free":KB,"ssid":"...","books":[{"name","size"}]}
static void handleInfo() {
  libScan();
  String j = "{\"free\":" + String((LittleFS.totalBytes() - LittleFS.usedBytes()) / 1024) +
             ",\"ssid\":\"" + jsonEscape(netSsid()) + "\",\"books\":[";
  for (int i = 0; i < libCount(); i++) {
    File f = LittleFS.open("/books/" + libName(i));
    j += String(i ? "," : "") + "{\"name\":\"" + jsonEscape(libName(i)) + "\",\"size\":" + String(f ? f.size() : 0) + "}";
    if (f) f.close();
  }
  sendJson(200, j + "]}");
}

// GET /api/note -> {"note":"..."}
static void handleNoteGet() { sendJson(200, "{\"note\":\"" + jsonEscape(readNote()) + "\"}"); }

// POST /api/note, thân là văn bản thô
static void handleNotePut() {
  String note = server.arg("plain");
  if (note.length() > MAX_NOTE) return sendErr(413, "note too long");
  File f = LittleFS.open(NOTE_PATH, "w");
  bool ok = f && f.print(note) == note.length();
  if (f) f.close();
  libForget("/note");
  if (ok) sendJson(200, "{\"ok\":true}"); else sendErr(500, "write failed");
}

// POST /api/wifi, form: ssid, pass
static void handleWifi() {
  String ssid = server.arg("ssid");
  if (!ssid.length()) return sendErr(400, "ssid required");
  netSave(ssid, server.arg("pass"));
  sendJson(200, "{\"ok\":true}");
}

// POST /api/time, form: t (giây UTC)
static void handleTime() {
  long t = server.arg("t").toInt();
  if (t <= 1700000000L) return sendErr(400, "bad time");
  timeval tv = { (time_t)t, 0 };
  settimeofday(&tv, nullptr);
  sendJson(200, "{\"ok\":true}");
}

// Trang nhỏ cho trình duyệt, dùng chính API ở trên
static void handleRoot() {
  server.send(200, "text/html; charset=utf-8",
    "<meta charset=utf-8><meta name=viewport content='width=device-width'>"
    "<body style='font-family:sans-serif;padding:16px'><h2>E-Paper Pocket</h2>"
    "<input type=file id=f accept=.txt> <button onclick=up()>Tải lên</button>"
    "<div id=l></div><p id=m></p><h3>Ghi chú</h3>"
    "<textarea id=n rows=8 style='width:100%'></textarea><button onclick=sn()>Lưu ghi chú</button>"
    "<h3>Wi-Fi nhà</h3><input id=s placeholder='Tên Wi-Fi'> <input id=p type=password placeholder='Mật khẩu'>"
    "<button onclick=sw()>Lưu</button><script>"
    "const $=i=>document.getElementById(i),say=t=>$('m').textContent=t;"
    "async function ld(){const j=await(await fetch('/api/info')).json();"
    "$('l').innerHTML=j.books.map(b=>`<p>${b.name} (${b.size>>10} KB) <button onclick=\"rm('${b.name}')\">Xoá</button></p>`).join('')"
    "+`<p>Còn trống: ${j.free} KB</p>`;$('s').placeholder=j.ssid||'Tên Wi-Fi'}"
    "async function rs(r){say((await r.json()).error||'Xong');ld()}"
    "function up(){const d=new FormData();d.append('f',$('f').files[0]);fetch('/api/upload',{method:'POST',body:d}).then(rs)}"
    "function rm(n){fetch('/api/delete',{method:'POST',body:new URLSearchParams({name:n})}).then(rs)}"
    "function sn(){fetch('/api/note',{method:'POST',body:$('n').value}).then(rs)}"
    "function sw(){fetch('/api/wifi',{method:'POST',body:new URLSearchParams({ssid:$('s').value,pass:$('p').value})}).then(rs)}"
    "fetch('/api/note').then(r=>r.json()).then(j=>$('n').value=j.note);ld();"
    "fetch('/api/time',{method:'POST',body:new URLSearchParams({t:Math.floor(Date.now()/1000)})})"
    "</script>");
}

static void handleUploadDone() {
  if (uploadErr.length()) sendErr(400, uploadErr.c_str());
  else sendJson(200, "{\"name\":\"" + uploadName + "\"}");
}

static void handleUpload() {
  HTTPUpload& up = server.upload();
  if (up.status == UPLOAD_FILE_START) {
    uploadErr = "";
    String raw = up.filename;
    raw.toLowerCase();
    if (!raw.endsWith(".txt")) { uploadErr = "only .txt"; return; }
    uploadName = safeName(up.filename);
    uploadFile = LittleFS.open("/books/" + uploadName, "w");
    if (!uploadFile) uploadErr = "cannot create file";
  } else if (up.status == UPLOAD_FILE_WRITE && uploadFile) {
    if (up.totalSize + up.currentSize > MAX_SIZE ||
        uploadFile.write(up.buf, up.currentSize) != up.currentSize) {
      uploadFile.close();
      LittleFS.remove("/books/" + uploadName);
      uploadErr = "too large (max 300 KB) or storage full";
    }
  } else if (up.status == UPLOAD_FILE_END && uploadFile) {
    uploadFile.close();
    libForget(uploadName);
  } else if (up.status == UPLOAD_FILE_ABORTED && uploadFile) {
    uploadFile.close();
    LittleFS.remove("/books/" + uploadName);
  }
}

// POST /api/delete, form: name
static void handleDelete() {
  String n = server.arg("name");
  if (n != safeName(n) || !LittleFS.remove("/books/" + n)) return sendErr(404, "not found");
  libForget(n);
  sendJson(200, "{\"ok\":true}");
}

void webBegin() {
  server.on("/", HTTP_GET, handleRoot);
  server.on("/api/info", HTTP_GET, handleInfo);
  server.on("/api/upload", HTTP_POST, handleUploadDone, handleUpload);
  server.on("/api/delete", HTTP_POST, handleDelete);
  server.on("/api/note", HTTP_GET, handleNoteGet);
  server.on("/api/note", HTTP_POST, handleNotePut);
  server.on("/api/time", HTTP_POST, handleTime);
  server.on("/api/wifi", HTTP_POST, handleWifi);
}

void webStart() {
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
