#pragma once
#include "Hardware.h"
#include "SerialBridge.h"
#include "DebugTrace.h"
extern "C" {
#include "z80.h"
}
#include "IrqLaboratory.h"

class Machine {
public:
    Hardware hw;
    z80 cpu;
    SerialBridge serial;
    DebugTrace trace;
    IrqLaboratory irq;
    void (*audio)(uint32_t, bool) = nullptr;
    Machine() { reset(); }
    void reset() {
        hw.reset();
        serial.reset();
        trace.clear();
        irq.reset();
        z80_init(&cpu);
        cpu.userdata = this;
        cpu.read_byte = [](void *p, uint16_t a) { return static_cast<Machine*>(p)->hw.busRead(a); };
        cpu.write_byte = [](void *p, uint16_t a, uint8_t v) {
            auto *m=static_cast<Machine*>(p);
            m->hw.busWrite(a,v,m->cpu.pc<0x2000);
        };
        cpu.port_in = [](z80 *z, uint8_t p) { return static_cast<Machine*>(z->userdata)->hw.input(p); };
        cpu.port_out = [](z80 *z, uint8_t p, uint8_t v) {
            auto *m = static_cast<Machine*>(z->userdata);
            if (m->audio) m->audio(static_cast<uint32_t>(z->cyc), (m->hw.select & 0x80) != 0);
            m->hw.output(p,v);
        };
    }
    uint32_t step() {
        unsigned long before = cpu.cyc;
        irq.schedule(cpu,hw.cycles);
        const uint16_t irqPC=cpu.pc, irqSP=cpu.sp;
        const uint8_t irqOp=irq.active?hw.read(cpu.pc):0, irqOp2=irq.active?hw.read(uint16_t(cpu.pc+1)):0;
        // Preserve the actual ROM command interpreter and its stack. Replace
        // only physical serial byte transmission/reception at the ROM ABI.
        if (serial.enabled && !hw.aciaEnabled && (cpu.pc == SerialBridge::Tx || cpu.pc == SerialBridge::Rx)
            && !cpu.halted && !cpu.nmi_pending && !(cpu.int_pending && cpu.iff1)) {
            cpu.debug_event = 0; cpu.debug_table = 0;
            const bool rx = cpu.pc == SerialBridge::Rx;
            uint8_t value = cpu.a;
            serial.waiting = rx && !serial.pop(value);
            uint32_t ticks = 4;
            if (!serial.waiting) {
                if (rx) {
                    cpu.a = value;
                    cpu.sf = value & 0x80; cpu.zf = value == 0;
                    cpu.yf = value & 0x20; cpu.xf = value & 0x08;
                    cpu.hf = cpu.nf = cpu.cf = false;
                    uint8_t parity = value;
                    parity ^= parity >> 4; parity ^= parity >> 2; parity ^= parity >> 1;
                    cpu.pf = !(parity & 1);
                } else serial.push(value);
                const uint8_t lo = hw.read(cpu.sp++);
                const uint8_t hi = hw.read(cpu.sp++);
                cpu.pc = uint16_t(lo | (uint16_t(hi) << 8));
                // Approximate 4800 baud, 8N2 framing, not cycle exact.
                ticks = 9167;
            }
            cpu.cyc += ticks;
            if(irq.active)irq.after(cpu,hw.cycles,irqPC,irqSP,irqOp,irqOp2,0);
            hw.advance(ticks);
            return ticks;
        }
        serial.waiting = false;
        TraceEntry entry{};
        if (trace.enabled) {
            entry.pc = cpu.pc;
            for (unsigned i = 0; i < 6; ++i) entry.bytes[i] = hw.read(cpu.pc + i);
        }
        // The MC6850 IRQ is level-sensitive. Do not leave an artificial
        // pending interrupt behind when the CPU masks it or the line drops.
        const bool aciaIRQ = hw.neoMode && hw.aciaEnabled && (hw.acia.status() & 0x80) && !cpu.int_pending;
        if (aciaIRQ) z80_gen_int(&cpu, 0xff);
        const uint8_t irqBus=cpu.int_data;
        z80_step(&cpu);
        if(irq.active)irq.after(cpu,hw.cycles,irqPC,irqSP,irqOp,irqOp2,irqBus);
        const uint32_t apuWait=hw.consumeApuWait();
        cpu.cyc += apuWait;
        if (aciaIRQ) cpu.int_pending = false;
        if (trace.enabled) {
            entry.next = cpu.pc;
            entry.sp = cpu.sp;
            entry.a = cpu.a;
            entry.f = flags();
            entry.event = cpu.debug_event;
            entry.ticks = uint32_t(cpu.cyc - before);
            trace.append(entry);
        }
        uint32_t delta = static_cast<uint32_t>(cpu.cyc - before);
        hw.advance(delta,apuWait);
        if (hw.aciaEnabled) {
            hw.acia.advance(delta,serial);
            if (hw.neoMode) {
                // WAITC/RXBUF in the verified binary. Wait only after all
                // queued TX data and received characters have been consumed.
                serial.waiting = ((cpu.pc >= 0x1045 && cpu.pc <= 0x104a) ||
                                  (cpu.pc >= 0x14c6 && cpu.pc <= 0x14ed)) &&
                    hw.acia.configured() && !hw.acia.rxFull && !hw.acia.txBusy &&
                    hw.read(0x3f68)==0 && hw.read(0x3f65)==0 && serial.inputEmpty();
            } else serial.waiting = (cpu.pc >= 0x0856 && cpu.pc <= 0x085a) &&
                !hw.acia.rxFull && !hw.acia.txBusy && serial.inputEmpty();
        }
        return delta;
    }
    uint32_t run(uint32_t budget) {
        uint32_t executed = 0;
        while (budget) {
            uint32_t n = step();
            executed += n;
            if (n >= budget || !n) break;
            budget -= n;
        }
        if (audio) audio(static_cast<uint32_t>(cpu.cyc), (hw.select & 0x80) != 0);
        return executed;
    }
    uint8_t flags() const {
        return (cpu.sf<<7)|(cpu.zf<<6)|(cpu.yf<<5)|(cpu.hf<<4)|(cpu.xf<<3)|(cpu.pf<<2)|(cpu.nf<<1)|cpu.cf;
    }
};
