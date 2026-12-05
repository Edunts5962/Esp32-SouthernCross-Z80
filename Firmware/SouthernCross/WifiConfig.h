#pragma once
// Private settings are separate from the public defaults.
#if __has_include("WifiPrivate.h")
#include "WifiPrivate.h"
#endif
#ifndef SC_WIFI_ENABLED
#define SC_WIFI_ENABLED 1
#endif
#ifndef SC_WIFI_AP
#define SC_WIFI_AP 0
#endif
#ifndef SC_WIFI_SSID
#define SC_WIFI_SSID ""
#endif
#ifndef SC_WIFI_PASSWORD
#define SC_WIFI_PASSWORD ""
#endif
// Local Web UI intentionally has no authentication. Wi-Fi credentials are separate.

// Lower STA receive latency; disable for battery-powered or diagnostic builds.
#ifndef SC_WIFI_LOW_LATENCY
#define SC_WIFI_LOW_LATENCY 1
#endif
