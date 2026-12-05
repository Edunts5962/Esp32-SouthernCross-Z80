#pragma once
#include "ScratchBuffer.h"
#include <Arduino.h>
#include <SD_MMC.h>
#include <mbedtls/md.h>

struct KnownMonitor {
    const char *version;
    const char *sha256;
    const char *path;
};

static const KnownMonitor knownMonitors[] = {
    {"1.21", "7296819be93e90af2045b5282495541316f9fa20b290158f5cd76a1e12eb5a1d", "/SouthernCross/ROM/SC_121.bin"},
    {"1.4", "776deb8b2da6eda05e8e46a6677752e73e77334d02d0b8d735239d6a4f291cf3", "/SouthernCross/ROM/SC_14.bin"},
    {"1.5", "37626b49f7f10656c9c5c43566cca671a69783064861b690688627ea80a2ebe1", "/SouthernCross/ROM/SC_15.bin"},
    {"1.6", "823fbd6d26f1e9f0a33abaa79e7017ba92d2a58f7b7229ffbb50a4577f4d15c6", "/SouthernCross/ROM/SC_16.bin"},
    {"1.7", "5fd176d0a8742b3762cf017347b438c965c796506886c5e9dec11abe7e64c316", "/SouthernCross/ROM/SC_17.bin"},
    {"1.8", "9e6ef63e13b9e6eb4c7a309e3aeb8ba18be428f0ea6dc9af8d7ae2f1bb486e84", "/SouthernCross/ROM/SC_18.bin"},
    {"SCNEO 1.0", "dcc91d9f1c099b71f1c7daa086f6afe68b59a3555455add2df2ad350044f27ca", "/SouthernCross/ROM/ALTERNATIVES/SCNEO_10.bin"},
};

// Read-only: do not format the card or overwrite user files.
// Reject any file outside the six supplied original-keyboard profiles.
inline bool mountMonitorSD() {
    if (!SD_MMC.setPins(38, 40, 39, 41, 48, 47)) {
        Serial.println("SD pin configuration failed");
        return false;
    }
    if (!SD_MMC.begin("/sdcard", false, false)) {
        Serial.println("SD absent/unavailable; using embedded monitor");
        return false;
    }
    return true;
}

inline const char *loadMonitorSD(uint8_t *destination, const char *path = "/SouthernCross/ROM/MONITOR.bin", int expected = -1, const char **error = nullptr) {
    if (error) *error = "Fichier absent";
    File file = SD_MMC.open(path, FILE_READ);
    if (!file || file.isDirectory() || file.size() != 8192) {
        if (file) { if (error) *error = "Taille ROM incorrecte"; file.close(); }
        Serial.println("SD monitor missing or invalid size");
        return nullptr;
    }
    constexpr size_t candidateSize = 8192;
    auto buffer = makeScratch<uint8_t>(candidateSize);
    if (!buffer) { file.close(); if (error) *error = "RAM insuffisante (ROM)"; return nullptr; }
    uint8_t *candidate = buffer.get();
    size_t count = file.read(candidate, candidateSize);
    file.close();
    if (count != candidateSize) { if (error) *error = "Lecture SD incomplete"; return nullptr; }
    unsigned char hash[32];
    const mbedtls_md_info_t *info = mbedtls_md_info_from_type(MBEDTLS_MD_SHA256);
    if (error) *error = "Erreur calcul SHA256";
    if (!info || mbedtls_md(info, candidate, candidateSize, hash) != 0) return nullptr;
    char hex[65];
    for (int i = 0; i < 32; ++i) snprintf(hex + 2 * i, 3, "%02x", hash[i]);
    for (int i = 0; i < 7; ++i) {
        const auto &monitor = knownMonitors[i];
        if ((expected < 0 || expected == i) && strcmp(hex, monitor.sha256) == 0) {
            if (destination) memcpy(destination, candidate, candidateSize);
            Serial.printf("SD monitor %s SHA256: %s\n", monitor.version, hex);
            return monitor.version;
        }
    }
    if (error) *error = "SHA256 non conforme";
    Serial.println("SD monitor not in approved hardware-profile catalog; keeping current monitor");
    return nullptr;
}
