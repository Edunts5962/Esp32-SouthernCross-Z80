#pragma once
#include <stdint.h>
#include <string.h>
// Derived 1.8 ROM, NOT an upstream binary. Patch only the three original
// serial entry points; the rest of the interpreter and jump table stay intact.
// Port assignment from SCM18_ACIA.asm (March 2023). Unlike that draft,
// TX preserves AF/BC/HL and RX clears carry, matching SCM18's original ABI.
inline void patchAciaROM(uint8_t *rom) {
    // SERINI: LD A,03; OUT (80),A; LD A,12; OUT (80),A; RET.
    static const uint8_t init[] = {0x3e,0x03,0xd3,0x80,0x3e,0x12,0xd3,0x80,0xc9};
    // TX: PUSH AF; poll TDRE; POP AF; OUT (81),A; RET.
    static const uint8_t tx[] = {0xf5,0xdb,0x80,0xcb,0x4f,0x28,0xfa,0xf1,0xd3,0x81,0xc9};
    // RX: poll RDRF; IN A,(81); OR A; RET.
    static const uint8_t rx[] = {0xdb,0x80,0xcb,0x47,0x28,0xfa,0xdb,0x81,0xb7,0xc9};
    memcpy(rom+0x0811,init,sizeof(init));
    memcpy(rom+0x082b,tx,sizeof(tx));
    memcpy(rom+0x0856,rx,sizeof(rx));
}
