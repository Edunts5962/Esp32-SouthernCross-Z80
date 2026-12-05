#pragma once
#include <stdint.h>
#include "SerialBridge.h"

// Register-level MC6850, virtual byte transport. 80h = control/status,
// 81h = TX/RX. Virtual modem lines default connected/clear. No bit waveform.
class Acia6850 {
public:
    uint8_t control = 3, rx = 0, tx = 0;
    bool rxFull = false, txBusy = false, overrun = false;
    bool ctsHigh=false,dcdHigh=false,dcdIRQ=false,statusSeen=false;
    bool framingError=false,parityError=false;
    uint32_t txLeft = 0, rxLeft = 0, txRejected = 0;
    uint32_t rxCount = 0, txCount = 0;
    void reset() { *this = Acia6850{}; }
    void setModemLines(bool cts, bool dcd) {
        if(dcd && !dcdHigh){dcdIRQ=true;statusSeen=false;rxFull=false;framingError=parityError=false;}
        ctsHigh=cts;dcdHigh=dcd;
    }
    bool configured() const { return (control & 3) != 3; }
    unsigned dataBits() const { return (control & 0x10) ? 8 : 7; }
    uint32_t frameTicks() const {
        // 4 MHz Z80, 7.3728 MHz external ACIA clock (virtual assumption).
        unsigned divisor = (control & 3) == 0 ? 1 : (control & 3) == 1 ? 16 : 64;
        unsigned mode = (control >> 2) & 7;
        unsigned bits = (mode == 2 || mode == 3 || mode == 5) ? 10 : 11;
        return (4000000u * divisor * bits + 7372799u) / 7372800u;
    }
    uint8_t status() const {
        if (!configured()) return (ctsHigh?8:0)|(dcdHigh?4:0);
        uint8_t s = (rxFull ? 1 : 0) | (!txBusy && !ctsHigh ? 2 : 0) |
            ((dcdHigh || dcdIRQ)?4:0) | (ctsHigh?8:0) | (framingError?0x10:0) |
            (overrun ? 0x20 : 0) | (parityError?0x40:0);
        if (((control & 0x80) && (rxFull || overrun || dcdIRQ)) ||
            ((control & 0x60) == 0x20 && !txBusy && !ctsHigh)) s |= 0x80;
        return s;
    }
    uint8_t readStatus() {statusSeen=true;return status();}
    void writeControl(uint8_t v) {
        if ((v & 3) == 3) {bool cts=ctsHigh,dcd=dcdHigh;reset();ctsHigh=cts;dcdHigh=dcd;}
        else control = v;
    }
    void writeData(uint8_t v) {
        if (!configured() || txBusy || ctsHigh || (control & 0x60) == 0x60) { ++txRejected; return; }
        tx = v & (dataBits() == 8 ? 0xff : 0x7f);
        txBusy = true; txLeft = frameTicks();
    }
    uint8_t readData() {
        if (rxFull) { rxFull = false; overrun = false; framingError=parityError=false; rxLeft = frameTicks(); }
        if(statusSeen){dcdIRQ=false;statusSeen=false;}
        return rx;
    }
    void receive(uint8_t v, bool framing=false, bool parity=false) {
        if (!configured() || dcdHigh) return;
        if (rxFull) { overrun = true; return; }
        rx = v & (dataBits() == 8 ? 0xff : 0x7f); rxFull = true; framingError=framing; parityError=parity; ++rxCount;
    }
    void advance(uint32_t ticks, SerialBridge &link) {
        if (!configured()) return;
        if (txBusy) {
            if (ticks >= txLeft) { txBusy = false; txLeft = 0; link.push(tx); ++txCount; }
            else txLeft -= ticks;
        }
        if (rxLeft) rxLeft = ticks >= rxLeft ? 0 : rxLeft - ticks;
        // Lossless flow-controlled host queue, not an electrical asynchronous line.
        uint8_t value;
        if (!dcdHigh && !rxFull && !rxLeft && link.pop(value)) receive(value);
    }
};
