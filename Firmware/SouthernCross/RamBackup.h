#pragma once
#include <stdint.h>
#include <stddef.h>
#include <string.h>

// Explicit nonvolatile snapshot, not an electrical model of battery failure.
struct RamBackup {
    uint8_t magic[4] = {'S','C','N','1'};
    uint8_t ram[8192]{};
    uint32_t crc = 0;
    static uint32_t checksum(const uint8_t *p,size_t n) {
        uint32_t c=0xffffffffu;
        while(n--) {
            c ^= *p++;
            for(int i=0;i<8;i++) c=(c>>1)^((c&1)?0xedb88320u:0);
        }
        return ~c;
    }
    void copyRAM(const uint8_t *source) {
        memcpy(magic,"SCN1",4);
        memcpy(ram,source,sizeof(ram));
    }
    void seal() { crc=checksum(ram,sizeof(ram)); }
    void capture(const uint8_t *source) {
        copyRAM(source);
        seal();
    }
    bool valid() const { return !memcmp(magic,"SCN1",4) && crc==checksum(ram,sizeof(ram)); }
};
