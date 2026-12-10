#pragma once
#include <Arduino.h>
// Wi-Fi nhà: lưu trong flash, chỉ bật khi cần lấy giờ
void netSave(const String& ssid, const String& pass);
String netSsid();
bool netSyncTime();   // chặn tối đa khoảng 20 giây
