#pragma once
#include <stdint.h>
#include <stddef.h>

// Validate entire transfer before sending anything to the historic loader.
// Only data and EOF, no writes into monitor workspace 3800-3FFF.
inline int scHexNibble(char c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    return -1;
}
inline bool scHexTransfer(const char *src, char *out, size_t cap, size_t &used) {
    used = 0;
    if (cap < 2) return false;
    out[used++] = 'I';
    bool eof = false, data = false;
    while (*src) {
        while (*src == '\r' || *src == '\n' || *src == ' ' || *src == '\t') ++src;
        if (!*src) break;
        if (eof || *src++ != ':') return false;
        if (used >= cap) return false;
        out[used++] = ':';
        uint8_t bytes[260]; size_t n = 0;
        while (*src && *src != '\r' && *src != '\n') {
            int a = scHexNibble(*src++);
            if (a < 0 || !*src) return false;
            int b = scHexNibble(*src++);
            if (b < 0 || n >= sizeof(bytes) || used + 2 > cap) return false;
            bytes[n++] = uint8_t(a*16+b);
            out[used++] = "0123456789ABCDEF"[a];
            out[used++] = "0123456789ABCDEF"[b];
        }
        if (n < 5 || n != size_t(bytes[0])+5) return false;
        unsigned sum = 0; for (size_t i = 0; i < n; ++i) sum += bytes[i];
        if (sum & 255) return false;
        unsigned addr = unsigned(bytes[1])*256 + bytes[2];
        if (bytes[3] == 0 && bytes[0] && addr >= 0x2000 && addr + bytes[0] <= 0x3800) data = true;
        else if (bytes[3] == 1 && bytes[0] == 0 && addr == 0) eof = true;
        else return false;
        // No newline needed by the original loader; it scans for ':'.
    }
    return eof && data;
}
