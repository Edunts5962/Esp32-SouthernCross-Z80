#pragma once
#include "Arduino.h"
#define WIFI_AP 1
#define WIFI_STA 2
#define WIFI_OFF 0
#define WL_CONNECTED 3
struct IPMock {String toString(){return "192.0.2.1";}};
struct WiFiMock{void mode(int){}bool softAP(const char*,const char*){return true;}void begin(const char*,const char*){}int status(){return WL_CONNECTED;}IPMock softAPIP(){return{};}IPMock localIP(){return{};}};
inline WiFiMock WiFi;
