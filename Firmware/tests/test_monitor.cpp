#include "Machine.h"
#include <cstdio>
#include <cassert>
#include <cstring>
static void dump(Machine& m) {
    printf("PC=%04X RAM2000=%02X display:", m.cpu.pc,m.hw.ram[0]);
    for(int i=0;i<6;i++) printf(" %02X",m.hw.visible(i));
    printf(" IO=%u/%u edges=%u relay=%02X\n",m.hw.reads,m.hw.writes,m.hw.speakerEdges,m.hw.relays);
}
static void key(Machine& m,int k) {
    m.hw.press(k); m.run(800000); m.hw.release(); m.run(1200000);
}
int main(int argc,char** argv) {
    assert(argc==2); Machine m;
    FILE *f=fopen(argv[1],"rb"); assert(f); assert(fread(m.hw.rom,1,8192,f)==8192); fclose(f);
    m.run(8000000); dump(m);
    assert(m.hw.reads>0 && m.hw.writes>0 && m.hw.speakerEdges>0);
    const uint8_t addr[]={0x5b,0x3f,0x3f,0x3f};
    for(int i=0;i<4;i++) assert(m.hw.visible(i)==addr[i] || (m.hw.visible(i)&0x7f)==addr[i]);
    key(m,0xA); key(m,5); dump(m); assert(m.hw.ram[0]==0xA5);
    key(m,18); dump(m);
    key(m,16); key(m,0xD); m.run(6000000); dump(m); assert(m.hw.relays==0x55 || m.hw.relays==0xAA);
    m.reset(); m.run(8000000); key(m,16); key(m,0xE); m.run(2000000); dump(m);
    bool lit=false; for(int i=0;i<8;i++) lit|=m.hw.visibleRow(i)!=0; assert(lit);
    m.reset(); assert(m.hw.ram[0]==0xA5); puts("PASS original ROM boot, A5 entry, relay and matrix routines, RAM reset retention");
}
