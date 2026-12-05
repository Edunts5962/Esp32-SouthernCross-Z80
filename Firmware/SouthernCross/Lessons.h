#pragma once
#include "Machine.h"

// Guide uses the real monitor keyboard, not a simulated answer.
// A=10..F=15, Fn=16, AD=17, +=18, -=19.
enum class Check : uint8_t { Display, Ram, Relay, Matrix, Program };
struct Lesson {
    const char *title;
    const char *goal;
    uint8_t count;
    uint8_t keys[18];
    Check check;
    uint16_t address;
    uint8_t value;
};
static constexpr Lesson lessons[] = {
    {"1. Premier contact", "Revenir a 2000h", 2, {18,19}, Check::Display, 0x2000,0},
    {"2. Lire une adresse", "Afficher 2010h", 6, {17,2,0,1,0,17}, Check::Display, 0x2010,0},
    {"3. Ecrire A5", "Ecrire A5 en 2000h", 2, {10,5}, Check::Ram, 0x2000,0xA5},
    {"4. Ecrire 3C", "Ecrire 3C en 2000h", 2, {3,12}, Check::Ram, 0x2000,0x3C},
    {"5. Adresse suivante", "Afficher 2001h", 1, {18}, Check::Display, 0x2001,0},
    {"6. Adresse precedente", "Afficher 1FFFh", 1, {19}, Check::Display, 0x1FFF,0},
    {"7. Deux octets", "Ecrire 34 en 2001h", 5, {1,2,18,3,4}, Check::Ram, 0x2001,0x34},
    {"8. Modifier un octet", "Remplacer A5 par 7E", 4, {10,5,7,14}, Check::Ram, 0x2000,0x7E},
    {"9. Choisir la RAM", "Afficher 2100h", 6, {17,2,1,0,0,17}, Check::Display, 0x2100,0},
    {"10. Ecrire a distance", "Ecrire 42 en 2100h", 8, {17,2,1,0,0,17,4,2}, Check::Ram, 0x2100,0x42},
    {"11. Bits a 1", "Ecrire FF en 2000h", 2, {15,15}, Check::Ram, 0x2000,0xFF},
    {"12. Remettre a zero", "Ecrire 00 en 2000h", 4, {15,15,0,0}, Check::Ram, 0x2000,0},
    {"13. Relais", "Fn D : alternance 55/AA", 2, {16,13}, Check::Relay, 0,0},
    {"14. Matrice LED", "Fn E : kaleidoscope", 2, {16,14}, Check::Matrix, 0,0},
    {"15. Executer du Z80", "Fn 0 : calculer 5 + 7", 8, {17,2,1,0,0,17,16,0}, Check::Program, 0x2110,12},
};
static constexpr int lessonCount = sizeof(lessons) / sizeof(lessons[0]);
static constexpr uint8_t additionCode[] = {0x3E,5,0xC6,7,0x32,0x10,0x21,0x76};
inline void prepareLesson(Machine &m, int index) {
    // The UI keeps a separate RAM backup and restores it when the lesson ends.
    memset(m.hw.ram, 0, sizeof(m.hw.ram));
    if (lessons[index].check == Check::Program) {
        memcpy(m.hw.ram + 0x100, additionCode, sizeof(additionCode));
    }
    m.reset();
}
inline bool checkLesson(const Machine &m, int index) {
    const auto &l = lessons[index];
    static constexpr uint8_t segments[] = {0x3F,6,0x5B,0x4F,0x66,0x6D,0x7D,7,0x7F,0x6F,0x77,0x7C,0x39,0x5E,0x79,0x71};
    switch (l.check) {
        case Check::Display:
            for (int i=0; i<4; ++i) {
                if ((m.hw.visible(i)&0x7F) != segments[(l.address >> (12-4*i))&15]) return false;
            }
            return true;
        case Check::Ram: return m.hw.read(l.address)==l.value;
        case Check::Relay: return m.hw.relays==0x55 || m.hw.relays==0xAA;
        case Check::Matrix:
            for (int i=0; i<8; ++i) if(m.hw.visibleRow(i)) return true;
            return false;
        case Check::Program: return m.hw.read(l.address)==l.value && m.cpu.halted;
    }
    return false;
}
