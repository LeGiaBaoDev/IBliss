#include <WiFi.h>
#include <WebServer.h>
#include <LittleFS.h>
#include <sys/time.h>
#include "config.h"
#include "text.h"
#include "library.h"
#include "net.h"
#include "notes.h"
#include <uri/UriBraces.h>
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

static String jsonEscape(const String& s) {
  String out;
  for (unsigned i = 0; i < s.length(); i++) {
    char c = s[i];
    if (c == '"' || c == '\\') { out += '\\'; out += c; }
    else if (c == '\n') out += "\\n";
    else if (c == '\t') out += "\\t";
    else if (c == '\r') continue;
    else if ((uint8_t)c < 0x20) out += ' ';
    else out += c;
  }
  return out;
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

// GET /api/notes -> {"notes":[{"id":1,"title":"...","size":123}]}
static void handleNotes() {
  notesScan();
  String j = "{\"notes\":[";
  for (int i = 0; i < noteCount(); i++) {
    const NoteInfo& n = noteAt(i);
    j += String(i ? "," : "") + "{\"id\":" + n.id + ",\"title\":\"" + jsonEscape(n.title) + "\",\"size\":" + n.size + "}";
  }
  sendJson(200, j + "]}");
}

// GET /api/notes/<id> -> {"id":1,"title":"...","body":"..."}
static void handleNoteGet() {
  int id = server.pathArg(0).toInt();
  String title, body;
  if (id <= 0 || !noteRead(id, title, body)) return sendErr(404, "not found");
  sendJson(200, "{\"id\":" + String(id) + ",\"title\":\"" + jsonEscape(title) + "\",\"body\":\"" + jsonEscape(body) + "\"}");
}

// POST /api/notes (tạo) hoặc /api/notes/<id> (sửa), form: title, body -> {"id":N}
static void saveNoteFor(int id) {
  int r = noteSave(id, server.arg("title"), server.arg("body"));
  if (r > 0) return sendJson(200, "{\"id\":" + String(r) + "}");
  if (r == NOTE_FULL) sendErr(409, "too many notes (max 20)");
  else if (r == NOTE_TOO_BIG) sendErr(413, "note too large (max 4000 bytes)");
  else if (r == NOTE_TITLE_LONG) sendErr(400, "title too long (max 60 bytes)");
  else if (r == NOTE_MISSING) sendErr(404, "not found");
  else sendErr(500, "write failed");
}
static void handleNoteCreate() { saveNoteFor(0); }
static void handleNoteEdit() {
  int id = server.pathArg(0).toInt();
  if (id <= 0) return sendErr(404, "not found");
  saveNoteFor(id);
}

// POST /api/notes/delete, form: id
static void handleNoteDelete() {
  int id = server.arg("id").toInt();
  if (id <= 0 || !noteDelete(id)) return sendErr(404, "not found");
  sendJson(200, "{\"ok\":true}");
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
  server.send(200, "text/html; charset=utf-8", R"HTML(<meta charset=utf-8><meta name=viewport content='width=device-width'>
<body style='font-family:sans-serif;padding:16px'><h2>E-Paper Pocket</h2>
<input type=file id=f accept=.txt> <button onclick=up()>Tải lên</button>
<div id=l></div><p id=m></p>
<h3>Ghi chú</h3><div id=n></div>
<input id=t placeholder='Tiêu đề' maxlength=60 style='width:100%;margin-top:8px'>
<textarea id=b rows=8 style='width:100%'></textarea>
<button onclick=sn()>Lưu ghi chú</button> <button onclick=nw()>Ghi chú mới</button>
<h3>Wi-Fi nhà</h3><input id=s placeholder='Tên Wi-Fi'> <input id=p type=password placeholder='Mật khẩu'>
<button onclick=sw()>Lưu</button>
<script>
const $=i=>document.getElementById(i),say=t=>$('m').textContent=t;
const esc=s=>s.replace(/[&<>"']/g,c=>'&#'+c.charCodeAt(0)+';');
let cur=0;
async function ld(){const j=await(await fetch('/api/info')).json();
$('l').innerHTML=j.books.map(b=>`<p>${esc(b.name)} (${b.size>>10} KB) <button onclick="rm('${esc(b.name)}')">Xoá</button></p>`).join('')
+`<p>Còn trống: ${j.free} KB</p>`;$('s').placeholder=j.ssid||'Tên Wi-Fi'}
async function ln(){const j=await(await fetch('/api/notes')).json();
$('n').innerHTML=j.notes.map(x=>`<p>${esc(x.title)} (${x.size} B) <button onclick="op(${x.id})">Sửa</button> <button onclick="dn(${x.id})">Xoá</button></p>`).join('')||'<p>Chưa có ghi chú.</p>'}
async function rs(r){const j=await r.json();say(j.error||'Xong');ld();ln();return j}
function up(){const d=new FormData();d.append('f',$('f').files[0]);fetch('/api/upload',{method:'POST',body:d}).then(rs)}
function rm(n){fetch('/api/delete',{method:'POST',body:new URLSearchParams({name:n})}).then(rs)}
function nw(){cur=0;$('t').value='';$('b').value=''}
function op(id){fetch('/api/notes/'+id).then(r=>r.json()).then(j=>{cur=j.id;$('t').value=j.title;$('b').value=j.body})}
function sn(){fetch(cur?'/api/notes/'+cur:'/api/notes',{method:'POST',body:new URLSearchParams({title:$('t').value,body:$('b').value})}).then(rs).then(j=>{if(j.id)cur=j.id})}
function dn(id){fetch('/api/notes/delete',{method:'POST',body:new URLSearchParams({id})}).then(rs).then(()=>{if(cur==id)nw()})}
function sw(){fetch('/api/wifi',{method:'POST',body:new URLSearchParams({ssid:$('s').value,pass:$('p').value})}).then(rs)}
ld();ln();
fetch('/api/time',{method:'POST',body:new URLSearchParams({t:Math.floor(Date.now()/1000)})})
</script>)HTML");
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
  server.on("/api/notes", HTTP_GET, handleNotes);
  server.on("/api/notes", HTTP_POST, handleNoteCreate);
  server.on("/api/notes/delete", HTTP_POST, handleNoteDelete);   // trước {} để không bị bắt nhầm
  server.on(UriBraces("/api/notes/{}"), HTTP_GET, handleNoteGet);
  server.on(UriBraces("/api/notes/{}"), HTTP_POST, handleNoteEdit);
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
