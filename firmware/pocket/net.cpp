#include <WiFi.h>
#include <Preferences.h>
#include <esp_sntp.h>
#include "net.h"

static Preferences store;

void netSave(const String& ssid, const String& pass) {
  store.begin("net", false);
  store.putString("ssid", ssid);
  store.putString("pass", pass);
  store.end();
}

static String load(const char* key) {
  store.begin("net", false);
  String value = store.getString(key, "");
  store.end();
  return value;
}

String netSsid() { return load("ssid"); }

bool netSyncTime() {
  String ssid = netSsid();
  if (!ssid.length()) return false;
  String pass = load("pass");

  WiFi.mode(WIFI_STA);
  WiFi.begin(ssid.c_str(), pass.c_str());
  uint32_t start = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - start < 12000) delay(100);

  bool ok = false;
  if (WiFi.status() == WL_CONNECTED) {
    sntp_set_sync_status(SNTP_SYNC_STATUS_RESET);
    configTzTime("ICT-7", "pool.ntp.org", "time.google.com");
    start = millis();
    while (!ok && millis() - start < 8000) {
      ok = sntp_get_sync_status() == SNTP_SYNC_STATUS_COMPLETED;
      delay(100);
    }
  }
  Serial.printf("NTP,%s\n", ok ? "ok" : "fail");
  WiFi.disconnect(true);
  WiFi.mode(WIFI_OFF);
  return ok;
}
