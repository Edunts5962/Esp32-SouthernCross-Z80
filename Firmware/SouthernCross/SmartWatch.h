#pragma once
#include <stdint.h>
#include <string.h>

// DS1216B RAM socket protocol: DQ0, LSB first. Only CPU bus accesses
// drive this state machine. Debugger peeks remain side-effect free.
class SmartWatch {
public:
    bool enabled = false;
    bool wallClock = false;
    uint8_t regs[8] = {0,0,0,0,5,1,1,0x26}; // virtual 2026-01-01
    unsigned matches = 0, transfer = 0;
    uint32_t transactions = 0;
    bool active = false, armed = false;
    void resetBus() { matches = transfer = 0; active = armed = false; }
    static unsigned unbcd(uint8_t v) { return (v >> 4)*10 + (v & 15); }
    static uint8_t bcd(unsigned v) { return uint8_t((v/10)*16+v%10); }
    static unsigned days(unsigned month,unsigned year) {
        static const uint8_t d[] = {31,28,31,30,31,30,31,31,30,31,30,31};
        if (month < 1 || month > 12) return 31;
        return d[month-1] + (month == 2 && year%4 == 0);
    }
    static bool validBCD(uint8_t v,unsigned lo,unsigned hi) {
        return (v & 15) < 10 && (v >> 4) < 10 && unbcd(v) >= lo && unbcd(v) <= hi;
    }
    static bool valid(const uint8_t *r) {
        return validBCD(r[0],0,99) && validBCD(r[1],0,59) && validBCD(r[2],0,59) &&
            ((r[3]&0x80) ? !(r[3]&0x40) && validBCD(r[3]&0x1f,1,12) : validBCD(r[3],0,23)) &&
            (r[4]&7)>=1 && (r[4]&7)<=7 && !(r[4]&0xc8) && validBCD(r[6],1,12) &&
            validBCD(r[7],0,99) && validBCD(r[5],1,days(unbcd(r[6]),unbcd(r[7])));
    }
    void tick(uint32_t cycles) {
        if (wallClock || !enabled || (regs[4]&0x20)) return;
        remainder += cycles;
        while(remainder >= 40000) { remainder -= 40000; increment(); }
    }
    void tickWall(uint32_t ms) {
        if (!wallClock || !enabled || (regs[4]&0x20)) return;
        uint64_t total = uint64_t(wallRemainder) + ms;
        wallRemainder = total % 10;
        for (uint32_t i=0;i<total/10;++i) increment();
    }
    bool setDate(unsigned year,unsigned month,unsigned day,unsigned hour,unsigned minute,unsigned second) {
        if(active || year<2000 || year>2099 || month<1 || month>12 || day<1 || day>days(month,year) || hour>23 || minute>59 || second>59)return false;
        unsigned elapsed=0;
        for(unsigned y=2000;y<year;++y)elapsed+=365+(y%4==0);
        for(unsigned m=1;m<month;++m)elapsed+=days(m,year);
        elapsed+=day-1;
        uint8_t r[]={0,bcd(second),bcd(minute),bcd(hour),uint8_t((elapsed+6)%7+1),bcd(day),bcd(month),bcd(year%100)};
        memcpy(regs,r,8);remainder=wallRemainder=0;resetBus();return true;
    }
    uint8_t read(uint8_t underlying) {
        if (!enabled) return underlying;
        if (active) {
            uint8_t result = (underlying & 0xfe) | ((latched[transfer/8] >> (transfer%8)) & 1);
            next(); return result;
        }
        matches = 0; armed = true; return underlying;
    }
    // Return true when the write belongs to the clock rather than SRAM.
    bool write(uint8_t value) {
        if (!enabled) return false;
        if (active) {
            uint8_t mask = uint8_t(1u << (transfer%8));
            latched[transfer/8] = (latched[transfer/8]&~mask) | ((value&1)?mask:0);
            modified = true; next(); return true;
        }
        if (armed) {
            static const uint8_t key[] = {0xc5,0x3a,0xa3,0x5c,0xc5,0x3a,0xa3,0x5c};
            if ((value&1) != ((key[matches/8]>>(matches%8))&1)) { armed=false; matches=0; }
            else if (++matches == 64) { active=true; transfer=0; modified=false; memcpy(latched,regs,8); }
        }
        return false;
    }
private:
    uint8_t latched[8]{};
    bool modified = false;
    uint32_t remainder = 0, wallRemainder=0;
    void next() {
        if (++transfer != 64) return;
        if (modified && valid(latched)) { memcpy(regs,latched,8); remainder=wallRemainder=0; }
        ++transactions; resetBus();
    }
    void increment() {
        unsigned v=unbcd(regs[0])+1; regs[0]=bcd(v%100); if(v<100)return;
        v=unbcd(regs[1])+1; regs[1]=bcd(v%60); if(v<60)return;
        v=unbcd(regs[2])+1; regs[2]=bcd(v%60); if(v<60)return;
        bool mode12=regs[3]&0x80;
        unsigned h=mode12?(unbcd(regs[3]&0x1f)%12+((regs[3]&0x20)?12:0)):unbcd(regs[3]);
        ++h; unsigned hour=h%24;
        regs[3]=mode12?(0x80|(hour>=12?0x20:0)|bcd(hour%12?hour%12:12)):bcd(hour);
        if(h<24)return;
        regs[4]=(regs[4]&0x30)|((regs[4]&7)%7+1);
        unsigned date=unbcd(regs[5])+1, month=unbcd(regs[6]), year=unbcd(regs[7]);
        if(date>days(month,year)){date=1;if(++month>12){month=1;year=(year+1)%100;}}
        regs[5]=bcd(date);regs[6]=bcd(month);regs[7]=bcd(year);
    }
};
