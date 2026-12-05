#pragma once
#include "SerialHex.h"
#include <string.h>
// Parse into staging buffers; caller commits only on complete success.
inline bool decodeSDHex(const char *src, uint8_t *data, uint8_t *mask, unsigned &first, unsigned &last, unsigned limit = 0x3800) {
    memset(mask, 0, 8192);
    if(limit<0x2000 || limit>0x4000)return false;
    first = limit; last = 0;
    bool eof = false;
    while (*src) {
        while (*src == '\r' || *src == '\n' || *src == ' ' || *src == '\t') ++src;
        if (!*src) break;
        if (eof || *src++ != ':') return false;
        uint8_t bytes[260]; unsigned n = 0, sum = 0;
        while (*src && *src != '\r' && *src != '\n') {
            int a = scHexNibble(*src++);
            if (a < 0 || !*src || n == sizeof(bytes)) return false;
            int b = scHexNibble(*src++);
            if (b < 0) return false;
            bytes[n] = uint8_t(a * 16 + b); sum += bytes[n++];
        }
        if (n < 5 || n != unsigned(bytes[0]) + 5 || (sum & 255)) return false;
        unsigned addr = unsigned(bytes[1]) * 256 + bytes[2], len = bytes[0];
        if (bytes[3] == 1 && !len && !addr) { eof = true; continue; }
        if (bytes[3] != 0 || !len || addr < 0x2000 || addr + len > limit) return false;
        for (unsigned i = 0; i < len; ++i) {
            unsigned k = addr + i - 0x2000;
            if (mask[k]) return false;
            mask[k] = 1; data[k] = bytes[4+i];
        }
        if (addr < first) first = addr;
        if (addr + len > last) last = addr + len;
    }
    return eof && last > first;
}
