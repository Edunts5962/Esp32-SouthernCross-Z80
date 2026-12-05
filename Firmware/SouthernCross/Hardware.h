#pragma once
#include <stdint.h>
#include <stddef.h>
#include <string.h>
#include "Acia6850.h"
#include "SmartWatch.h"
#include "ScientificExtensions.h"
#include "AdvancedExtensions.h"

// SC hardware: SCM18.asm, SC target, 74C923 encoder.
class Hardware {
public:
    static constexpr size_t Size = 8192;
    uint8_t rom[Size], ram[Size];
    Acia6850 acia;
    SmartWatch watch;
    ScientificExtensions science;
    AdvancedExtensions advanced;
    bool aciaEnabled = false;
    bool neoMode = false; // SCNEO: exact ports 4E/4F, IRQ to Z80
    bool dualMatrix = false; // optional SC4 pair, exclusive with relay/input
    uint8_t matrix2[8]{}, matrix2X=0, matrix2Y=0;
    uint64_t matrix2Lit[8]{};
    bool legacyIOEnabled = true; // Classic Plus compatibility default
    uint8_t segments = 0, select = 0, key = 0;
    uint8_t digits[6] = {}, matrix[8] = {}, matrixX = 0, matrixY = 0, relays = 0;
    uint64_t lastLit[6] = {}, matrixLit[8] = {}, cycles = 0;
    bool pressed = false;
    // Observe real writes to the address shown by the historical monitor.
    // No synthetic RAM write is made by the UI.
    bool keypadTracking=false;
    int32_t keypadTarget=-1, keypadLastWrite=-1;
    uint16_t keypadRecent[8]{};
    uint8_t keypadRecentCount=0;
    uint32_t keypadWriteRevision=0;
    int32_t keypadDisplayedAddress() const {
        static constexpr uint8_t glyphs[]={63,6,91,79,102,109,125,7,127,111,119,124,57,94,121,113};
        uint16_t address=0;
        for(unsigned i=0;i<4;++i){
            unsigned n=0;while(n<16 && glyphs[n]!=(digits[i]&127))++n;
            if(n==16)return -1;
            address=uint16_t((address<<4)|n);
        }
        return address;
    }
    void noteKeypadWrite(uint16_t address){
        if(!keypadTracking || keypadTarget!=address)return;
        keypadLastWrite=address;
        ++keypadWriteRevision;
        unsigned i=0;while(i<keypadRecentCount && keypadRecent[i]!=address)++i;
        if(i==keypadRecentCount && keypadRecentCount<8)++keypadRecentCount;
        else if(i==8)i=7;
        for(;i>0;--i)keypadRecent[i]=keypadRecent[i-1];
        keypadRecent[0]=address;
    }
    uint8_t inputSwitches = 0, inputPulses = 0; // experimental eight-input board
    uint8_t portLast[8]{};
    AdvancedExtensions::BusEvent ioRecent[8]{};
    unsigned ioHead=0, ioCount=0;
    int ioBreakPort=-1;
    uint8_t ioBreakMode=0; // 0 off, 1 IN, 2 OUT, 3 both
    bool ioBreakHit=false;
    void recordIO(uint16_t port, uint8_t value, uint8_t kind) {
        if (ioBreakPort >= 0 && uint8_t(port)==ioBreakPort &&
            (ioBreakMode & (kind==AdvancedExtensions::PortRead ? 1 : 2))) ioBreakHit=true;
        ioRecent[ioHead] = {port, value, kind};
        ioHead = (ioHead+1)%8;
        if (ioCount<8) ++ioCount;
    }
    uint32_t portWrites[8]{}, portReads[8]{};
    uint32_t reads = 0, writes = 0, speakerEdges = 0, relayTransitions=0;
    Hardware() {
        memset(rom, 0xFF, Size);
        memset(ram, 0, Size);
    }
    unsigned slotsUsed() const {
        unsigned n=aciaEnabled?1:0;
        for(unsigned i=0;i<4;++i)if(science.enabled&(1u<<i))++n;
        for(unsigned i=0;i<3;++i)if(advanced.enabled&(1u<<i))++n;
        return n;
    }
    // Slot IDs: 1 ACIA, 2..5 science, 6..8 advanced. First-fit ordered rack.
    uint8_t slot(unsigned index) const {
        for(unsigned id=1;id<=8;++id){
            bool present=id==1?aciaEnabled:id<=5?(science.enabled&(1u<<(id-2))):(advanced.enabled&(1u<<(id-6)));
            if(present){if(!index)return id;--index;}
        }
        return 0;
    }
    bool toggleCard(unsigned id) {
        if(!aciaEnabled || id<2 || id>8)return false;
        // SC-CF shares 4E/4F with SCNEO ACIA; never install both.
        if(neoMode && id==6)return false;
        uint8_t &mask=id<=5?science.enabled:advanced.enabled;
        uint8_t bit=uint8_t(1u<<(id<=5?id-2:id-6));
        if(!(mask&bit) && slotsUsed()>=6)return false;
        // Do not remove a pending/modified disk; save first.
        if(id==6 && (mask&bit) && (advanced.diskDirty||advanced.transfer))return false;
        mask^=bit;
        // Removing the APU must not allow a queued result or SVREQ to
        // appear later. Other science cards and their RAM are untouched.
        if(id==2 && !(mask&bit)) science.resetApu();
        if(id==8)advanced.clearTrace();
        return true;
    }
    void reset() {
        keypadTarget=keypadLastWrite=-1;keypadRecentCount=0;++keypadWriteRevision;
        ioHead=ioCount=0; ioBreakHit=false; ioBreakMode=0; ioBreakPort=-1;
        acia.reset(); watch.resetBus(); science.reset(); advanced.reset();
        segments = select = key = matrixX = matrixY = relays = 0;
        pressed = false;
        inputPulses = 0; // mechanical switches retain their state across RESET
        memset(portLast, 0, sizeof(portLast));
        memset(portWrites, 0, sizeof(portWrites));
        memset(portReads, 0, sizeof(portReads));
        memset(digits, 0, sizeof(digits));
        memset(matrix, 0, sizeof(matrix));
        memset(matrix2,0,sizeof(matrix2));
        memset(matrix2Lit,0,sizeof(matrix2Lit));
        matrix2X=matrix2Y=0;
        memset(lastLit, 0, sizeof(lastLit));
        memset(matrixLit, 0, sizeof(matrixLit));
        cycles = 0;
        reads = writes = speakerEdges = relayTransitions = 0;
    }
    uint8_t read(uint16_t addr) const {
        if (addr < 0x2000) return rom[addr];
        if (addr < 0x4000) return ram[addr - 0x2000];
        return advanced.mapped(addr)?advanced.read(addr):science.read(addr);
    }
    void write(uint16_t addr, uint8_t value) {
        if (addr >= 0x2000 && addr < 0x4000) ram[addr - 0x2000] = value;
        else if(!advanced.mapped(addr))science.write(addr,value);
    }
    uint8_t busRead(uint16_t addr) {
        // Base ROM/RAM cannot overlap either extension.
        uint8_t value;
        if(addr<0x2000) value=rom[addr];
        else if(addr<0x4000) {
            value=ram[addr-0x2000];
            if(watch.enabled)value=watch.read(value);
        } else if(advanced.mapped(addr)) {
            ++advanced.cartReads;
            value=advanced.read(addr);
        } else {
            if(science.mapped(addr))++science.memReads;
            value=science.read(addr);
        }
        if(advanced.enabled&AdvancedExtensions::DEBUG)
            advanced.record(AdvancedExtensions::MemRead,addr,value);
        return value;
    }
    void busWrite(uint16_t addr, uint8_t value, bool monitorWrite=false) {
        if(advanced.enabled&AdvancedExtensions::DEBUG)
            advanced.record(AdvancedExtensions::MemWrite,addr,value);
        if(addr>=0x2000 && addr<0x4000) {
            if(!watch.enabled || !watch.write(value)) {
                ram[addr-0x2000]=value;
                if(monitorWrite)noteKeypadWrite(addr);
            }
        } else if(addr>=0x4000 && !advanced.mapped(addr))science.write(addr,value);
    }
    static int decode(uint16_t port) {
        return (port & 0xC0) == 0x80 ? port & 7 : -1;
    }
    uint8_t input(uint16_t port) {
        uint8_t value=inputValue(port);
        recordIO(port,value,AdvancedExtensions::PortRead);
        advanced.record(AdvancedExtensions::PortRead,port,value);
        return value;
    }
    uint8_t inputValue(uint16_t port) {
        ++reads;
        if(neoMode && aciaEnabled && uint8_t(port)==0x4e)return acia.readStatus();
        if(neoMode && aciaEnabled && uint8_t(port)==0x4f)return acia.readData();
        if(advanced.handles(uint8_t(port)))return advanced.input(uint8_t(port));
        if(science.handles(uint8_t(port)))return science.input(uint8_t(port));
        int index = decode(port);
        if (index >= 0) ++portReads[index];
        if (aciaEnabled && !neoMode && index == 0) return acia.readStatus();
        if (aciaEnabled && !neoMode && index == 1) return acia.readData();
        if (legacyIOEnabled && !aciaEnabled && !dualMatrix && index == 3) return inputSwitches | inputPulses;
        // D5=DA high, D6=idle serial high, D7 unused. Encoder holds last key.
        if (decode(port) == 6) return (key & 31) | (pressed ? 0x20 : 0) | 0xC0;
        return 0xFF;
    }
    void output(uint16_t port, uint8_t value) {
        ++writes;
        recordIO(port,value,AdvancedExtensions::PortWrite);
        advanced.record(AdvancedExtensions::PortWrite,port,value);
        if(neoMode && aciaEnabled && uint8_t(port)==0x4e){acia.writeControl(value);return;}
        if(neoMode && aciaEnabled && uint8_t(port)==0x4f){acia.writeData(value);return;}
        if(advanced.handles(uint8_t(port))){advanced.output(uint8_t(port),value);return;}
        if(science.handles(uint8_t(port))){science.output(uint8_t(port),value);return;}
        int index = decode(port);
        if (index >= 0) { portLast[index] = value; ++portWrites[index]; }
        if (aciaEnabled && !neoMode && index == 0) { acia.writeControl(value); return; }
        if (aciaEnabled && !neoMode && index == 1) { acia.writeData(value); return; }
        if ((aciaEnabled || !legacyIOEnabled) && index >= 0 && index <= 2) return; // conflicting matrix/relay profile disabled
        if (legacyIOEnabled && !aciaEnabled && dualMatrix && (index==1 || index==3)) {
            if(index==1) matrix2X=value;
            else { matrix2Y=value; for(int i=0;i<8;++i) if(value&(128>>i)) { matrix2[i]=matrix2X; matrix2Lit[i]=cycles; } }
            capture();
            return;
        }
        switch (decode(port)) {
            case 0: matrixX = value; break;
            case 1: if(relays!=value)++relayTransitions; relays = value; break;
            case 2:
                matrixY = value;
                for (int bit = 0; bit < 8; ++bit) {
                    if (value & (0x80 >> bit)) {
                        matrix[bit] = matrixX;
                        matrixLit[bit] = cycles;
                    }
                }
                break;
            case 4: segments = value; break;
            case 5:
                if ((select ^ value) & 0x80) ++speakerEdges;
                select = value;
                break;
            default: break;
        }
        capture();
    }
    void capture() {
        // Refresh only selected digits/rows; no six/eight-iteration scans
        // on every emulated instruction when the latches are inactive.
        unsigned active = select & 0x3f;
        while (active) {
            unsigned bit = __builtin_ctz(active);
            digits[5-bit] = segments;
            lastLit[5-bit] = cycles;
            active &= active-1;
        }
        if (!legacyIOEnabled || aciaEnabled) return;
        if (dualMatrix) {
            active = matrix2Y;
            while (active) {
                unsigned row = 7-__builtin_ctz(active);
                matrix2[row]=matrix2X;
                matrix2Lit[row]=cycles;
                active &= active-1;
            }
        }
        active = matrixY;
        while (active) {
            unsigned row=7-__builtin_ctz(active);
            matrix[row]=matrixX;
            matrixLit[row]=cycles;
            active &= active-1;
        }
    }
    uint32_t consumeApuWait() {
        const uint32_t wait=science.waitCycles;science.waitCycles=0;return wait;
    }
    void advance(uint32_t delta, uint32_t alreadyElapsedApu=0) {
        cycles += delta;
        science.advance(delta>=alreadyElapsedApu?delta-alreadyElapsedApu:0);
        watch.tick(delta);
        capture();
    }
    uint8_t visible(int i) const {
        return cycles - lastLit[i] <= 160000 ? digits[i] : 0;
    }
    uint8_t visibleRow2(int i) const {
        return dualMatrix && legacyIOEnabled && !aciaEnabled && cycles-matrix2Lit[i]<=160000 ? matrix2[i]:0;
    }
    uint8_t visibleRow(int i) const {
        // SC4 is disconnected in Extended/ACIA profiles; do not expose
        // a stale retained multiplexed row after a profile change.
        return legacyIOEnabled && !aciaEnabled && cycles-matrixLit[i]<=160000 ? matrix[i]:0;
    }
    void press(int logical) {
        if (logical >= 0 && logical < 20) {
            keypadTarget=keypadTracking && logical<16 ? keypadDisplayedAddress() : -1;
            key = logical;
            pressed = true;
        }
    }
    void release() { pressed = false; }
};
