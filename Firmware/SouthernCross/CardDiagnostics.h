#pragma once
#include <new>
#include "ScratchBuffer.h"
#include "Machine.h"
#include "RamBackup.h"
#include "ScienceDemos.h"
#include "AdvancedDemos.h"
#include "InteractiveDemos.h"
#include "FlashMonitors.h"

// A fresh, private machine executes each bounded diagnostic. No writes to the
// active CPU, SD, NVS, installed cards or serial session.
enum class CardTest : uint8_t {
    Matrix, Dual, Relay, RTC, Backup, Serial, Apu, Memory, RGB, LCD,
    CF, Cart, Bus, CPU, Rack, Eprom, Count
};
struct CardCheck {
    const char *name;
    bool passed;
};
struct CardReport {
    CardCheck checks[8]{};
    unsigned count=0;
    bool available=false;
    uint32_t instructions=0;
    void add(const char *name,bool passed) {
        if(count<8) checks[count++]={name,passed};
    }
    unsigned passed() const {
        unsigned n=0;
        for(unsigned i=0;i<count;++i) n+=checks[i].passed;
        return n;
    }
};
inline const char *cardTestName(CardTest t) {
    static const char *const names[]={"SC4 / 8X8","DOUBLE SC4","SC21 RELAIS","DS1216B RTC","DS1213B RAM","MC6850 SERIE","AM9511A APU","SC-MEM","SC-ALED","LCD","SC-CFA","SC-GB","SC-DEBUG","SC-CPU","SC-BP","SC5/SC6 EPROM"};
    const unsigned i=unsigned(t);
    return i<unsigned(CardTest::Count)?names[i]:"INCONNU";
}
inline bool testProgram(Machine &m,CardReport &r,const uint8_t *code,size_t n,unsigned limit=5000) {
    m.reset();
    memcpy(m.hw.ram+0x100,code,n);
    m.cpu.pc=0x2100;
    m.cpu.sp=0x3f00;
    for(unsigned i=0;i<limit && !m.cpu.halted;++i) {
        m.step();
        ++r.instructions;
    }
    return m.cpu.halted;
}
inline CardReport runCardDiagnostic(CardTest t) {
    CardReport r;
    auto storage=makeScratch<uint8_t>(sizeof(Machine));
    if(!storage)return r;
    Machine *work=new(storage.get()) Machine;
    r.available=true;
    Machine &m=*work;
    Hardware &h=m.hw;
    auto &s=h.science;
    auto &a=h.advanced;
    switch(t) {
        case CardTest::Matrix:
        case CardTest::Dual: {
            h.dualMatrix=t==CardTest::Dual;
            // Z80 writes each row mask to the latch. Read back the emulated LEDs.
            bool primary=true,secondary=true;
            for(unsigned row=0;row<8;++row) {
                const uint8_t mask=uint8_t(128>>row);
                for(unsigned col=0;col<8;++col) {
                    const uint8_t dot=uint8_t(128>>col), other=uint8_t(1<<col);
                    const uint8_t p[]={0x3e,dot,0xd3,0x80,0x3e,mask,0xd3,0x82,
                        0x3e,other,0xd3,0x81,0x3e,mask,0xd3,0x83,0x76};
                    const uint8_t single[]={0x3e,dot,0xd3,0x80,0x3e,mask,0xd3,0x82,0x76};
                    bool ok=h.dualMatrix?testProgram(m,r,p,sizeof(p)):testProgram(m,r,single,sizeof(single));
                    primary &= ok && h.matrix[row]==dot;
                    if(h.dualMatrix) secondary &= ok && h.matrix2[row]==other && h.relays==0;
                }
            }
            r.add("64 positions panneau 1",primary);
            if(h.dualMatrix)r.add("64 positions panneau 2 / isolation",secondary);
            break;
        }
        case CardTest::Relay: {
            bool ok=true;
            for(unsigned i=0;i<8;++i) {
                const uint8_t mask=uint8_t(1<<i);
                const uint8_t p[]={0x3e,mask,0xd3,0x81,0x76};
                ok &= testProgram(m,r,p,sizeof(p)) && h.relays==mask;
            }
            r.add("8 sorties individuelles",ok);
            const uint8_t p[]={0xdb,0x83,0xd3,0x81,0x76};
            // Set the private switches explicitly after resetting.
            m.reset(); h.inputSwitches=0xA5;
            memcpy(h.ram+0x100,p,sizeof(p));m.cpu.pc=0x2100;
            for(unsigned i=0;i<3;++i){m.step();++r.instructions;}
            r.add("IN 83 -> OUT 81 (A5)",m.cpu.halted && h.relays==0xA5);
            break;
        }
        case CardTest::RTC: {
            memcpy(h.rom,flashMonitors[5],8192);h.watch.enabled=true;
            h.watch.setDate(2024,2,29,23,59,59);h.watch.wallClock=true;
            h.watch.tickWall(1000);
            r.add("Calendrier 29 fev -> 1 mars",h.watch.regs[5]==1 && h.watch.regs[6]==3 && h.watch.regs[3]==0);
            m.reset();memcpy(h.ram+0x100,clockInteractive,sizeof(clockInteractive));
            m.cpu.pc=0x2100;m.cpu.sp=0x3f00;
            for(unsigned i=0;i<20000 && !h.watch.transactions;++i){m.step();++r.instructions;}
            // Allow the ROM return and copy to RAM to complete.
            for(unsigned i=0;i<1000 && h.read(0x2126)!=3;++i){m.step();++r.instructions;}
            r.add("Lecture DQ0 par ROM 1.8",h.watch.transactions>0 && h.read(0x2125)==1 && h.read(0x2126)==3);
            break;
        }
        case CardTest::Backup: {
            const uint8_t p[]={0x3e,0x5a,0x32,0x00,0x22,0x76};
            bool ok=testProgram(m,r,p,sizeof(p)) && h.read(0x2200)==0x5a;
            auto *backup=new(std::nothrow) RamBackup;
            if(!backup){r.available=false;break;}
            backup->capture(h.ram);h.write(0x2200,0);
            if(backup->valid())memcpy(h.ram,backup->ram,8192);
            r.add("Image RAM / restauration",ok && h.read(0x2200)==0x5a);
            backup->ram[0]^=1;r.add("CRC rejette image alteree",!backup->valid());
            delete backup;break;
        }
        case CardTest::Serial: {
            h.aciaEnabled=true; m.reset();m.serial.enabled=true;
            const uint8_t p[]={0x3e,0x95,0xd3,0x80,0x3e,0x41,0xd3,0x81,
                0xdb,0x80,0xe6,1,0x28,0xfa,0xdb,0x81,0x32,0x80,0x21,
                0xdb,0x80,0xe6,2,0x28,0xfa,0x76};
            memcpy(h.ram+0x100,p,sizeof(p));m.cpu.pc=0x2100;m.serial.enqueue("Z",1);
            for(unsigned i=0;i<5000 && !m.cpu.halted;++i){m.step();++r.instructions;}
            char tx=0;
            r.add("TX A / RX Z",m.cpu.halted && m.serial.read(&tx,1)==1 && tx=='A' && h.read(0x2180)=='Z');
            r.add("Compteurs RX et TX",h.acia.rxCount==1 && h.acia.txCount==1);
            break;
        }
        case CardTest::Apu: {
            s.enabled=ScientificExtensions::APU;
            const auto demo = scienceDemos[0];
            r.add("Demo 5 + 7 : RAM 2180h = 000C", testProgram(m,r,demo.bytes,demo.size) && h.read(0x2180)==12 && h.read(0x2181)==0);
            const int operands[][3]={{25,17,42},{100,35,65},{12,8,96},{144,12,12}};
            const char *names[]={"25 + 17 = 42","100 - 35 = 65","12 x 8 = 96","144 / 12 = 12"};
            for(unsigned i=0;i<4;++i) {
                const uint8_t p[]={0x3e,uint8_t(operands[i][0]),0xd3,0x40,0xaf,0xd3,0x40,
                    0x3e,uint8_t(operands[i][1]),0xd3,0x40,0xaf,0xd3,0x40,
                    0x3e,uint8_t(0x6c+i),0xd3,0x41,0xdb,0x40,0x47,0xdb,0x40,0x76};
                r.add(names[i],testProgram(m,r,p,sizeof(p)) && m.cpu.b==0 && m.cpu.a==operands[i][2] && s.status==0);
            }
            break;
        }
        case CardTest::Memory:
        case CardTest::RGB:
        case CardTest::LCD: {
            unsigned i=t==CardTest::Memory?1:t==CardTest::RGB?2:3;
            s.enabled=uint8_t(1<<i);auto d=scienceDemos[i];
            bool ok=testProgram(m,r,d.bytes,d.size);
            if(i==1){r.add("4000h=A5 / 8000h=5A",ok && h.read(0x2180)==0xA5 && h.read(0x2181)==0x5A);r.add("2 lectures / 2 ecritures",s.memReads==2 && s.memWrites==2);}
            if(i==2){r.add("Rouge / vert / bleu",ok && s.rgb[0][0]==255 && s.rgb[1][1]==255 && s.rgb[2][2]==255);r.add("Trame RGB valide",s.ledFrames==1 && !s.ledError);}
            if(i==3){r.add("LCD : Z80 / OK",ok && s.lcdOn && !memcmp(s.chars,"Z80",3) && !memcmp(s.chars+40,"OK",2));r.add("5 caracteres recus",s.lcdWrites==5);}
            break;
        }
        case CardTest::CF:
        case CardTest::Cart:
        case CardTest::Bus:
        case CardTest::CPU: {
            unsigned i=unsigned(t)-unsigned(CardTest::CF);
            if(i<3)a.enabled=uint8_t(1<<i);
            if(i==0){a.diskMounted=true;memset(a.disk,0,sizeof(a.disk));}
            if(i==1){a.cartMounted=true;a.cart[0]=0xA5;a.cart[8192]=0x5A;}
            auto d=advancedDemos[i];bool ok=testProgram(m,r,d.bytes,d.length);
            if(i==0){bool sector=true;for(unsigned j=512;j<1024;++j)sector &= a.disk[j]==0x5A;
                r.add("Secteur 1 : 512 octets 5A",ok&&sector&&a.diskReads==1&&a.diskWrites==1);r.add("Statut 40 / fin transfert",h.read(0x2181)==0x40&&!a.transfer);}
            if(i==1){r.add("Banques A5 / 5A",ok&&h.read(0x2180)==0xA5&&h.read(0x2181)==0x5A);h.write(0x6000,0);r.add("Protection lecture seule",h.read(0x6000)==0x5A);}
            if(i==2){bool mem=false,io=false;for(unsigned j=0;j<a.eventCount;++j){auto e=a.latest(j);mem|=e.kind==a.MemWrite&&e.address==0x2180&&e.value==0xA5;io|=e.kind==a.PortWrite&&e.address==0x87&&e.value==0xA5;}r.add("Trace ecriture RAM",ok&&mem);r.add("Trace OUT 87h",io);}
            if(i==3){r.add("7F + 01 = 80",ok&&m.cpu.a==0x80&&h.read(0x2180)==0x80);r.add("Flags S et P/V",m.cpu.sf&&m.cpu.pf);}
            break;
        }
        case CardTest::Rack: {
            h.aciaEnabled=true;bool ok=true;
            for(unsigned i=2;i<=6;++i)ok &= h.toggleCard(i);
            r.add("6 emplacements logiques",ok&&h.slotsUsed()==6);
            r.add("Refus 7e carte",!h.toggleCard(7));
            r.add("Liberation / nouvelle carte",h.toggleCard(2)&&h.toggleCard(7)&&h.slotsUsed()==6);
            break;
        }
        case CardTest::Eprom: {
            // Virtual target: execute a ROM at 0000, not the 8748 firmware.
            const uint8_t p[]={0x3e,0x2a,0x32,0x00,0x22,0x76};
            memcpy(h.rom,p,sizeof(p));m.reset();
            for(unsigned i=0;i<10&&!m.cpu.halted;++i){m.step();++r.instructions;}
            r.add("Cible Z80 : ROM -> RAM=2A",m.cpu.halted&&h.read(0x2200)==42);
            h.write(0,0);r.add("EPROM protege en ecriture",h.read(0)==0x3e);
            break;
        }
        default:r.available=false;break;
    }
    work->~Machine();
    return r;
}
