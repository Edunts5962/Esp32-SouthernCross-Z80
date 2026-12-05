#include "Machine.h"
#include "TerminalBuffer.h"
#include "SerialHex.h"
#include <cassert>
#include <cstdio>
#include <cstring>
#include <string>

static std::string collect(Machine &m, TerminalBuffer &terminal) {
    char chunk[4096]; size_t n=m.serial.read(chunk,sizeof(chunk));
    std::string text;
    for(size_t i=0;i<n;++i){terminal.add(uint8_t(chunk[i]));if(chunk[i])text+=chunk[i];}
    return text;
}
static std::string command(Machine &m, TerminalBuffer &terminal, const char *text) {
    assert(m.serial.waiting); assert(m.serial.enqueue(text,strlen(text)));
    m.run(8000000);return collect(m,terminal);
}
int main() {
    Machine m; TerminalBuffer terminal;
    FILE *f=fopen("../SD_CARD/SouthernCross/ROM/SC_18.bin","rb");assert(f);
    assert(fread(m.hw.rom,1,8192,f)==8192);fclose(f);
    m.serial.enabled=true; m.run(8000000);
    for(int i=0;i<2;++i){m.hw.press(16);m.run(800000);m.hw.release();m.run(1200000);}
    m.run(4000000);
    assert(collect(m,terminal).find("Southern Cross Serial Monitor ")!=std::string::npos);
    assert(terminal.prompt() && m.serial.waiting);
    assert(command(m,terminal,"H").find("Download INTEL Hex")!=std::string::npos);
    assert(command(m,terminal,"M2110A5\x1b").find("2110")!=std::string::npos);
    assert(m.hw.read(0x2110)==0xA5 && terminal.prompt());
    assert(command(m,terminal,"D2110\r").find("2110 A5")!=std::string::npos);
    assert(command(m,terminal," ").find("2120")!=std::string::npos);
    command(m,terminal,"\x1b");assert(terminal.prompt());
    char validated[4096];size_t n;
    const char *good=":082100003E05C607321021C99B\n:00000001FF\n";
    assert(scHexTransfer(good,validated,sizeof(validated),n));
    assert(!scHexTransfer(":082100003E05C607321021C99A\n:00000001FF",validated,sizeof(validated),n));
    assert(!scHexTransfer(":013F000000C0\n:00000001FF",validated,sizeof(validated),n));
    assert(!scHexTransfer(":082100003E05C607321021C99B",validated,sizeof(validated),n));
    assert(scHexTransfer(good,validated,sizeof(validated),n));
    assert(m.serial.enqueue(validated,n));m.run(8000000);
    assert(collect(m,terminal).find("File Received OK")!=std::string::npos);
    assert(m.hw.read(0x2100)==0x3e&&m.hw.read(0x2107)==0xc9&&terminal.prompt());
    command(m,terminal,"G2100\r");assert(m.hw.read(0x2110)==12&&terminal.prompt());
    assert(command(m,terminal,"X").find("Bye")!=std::string::npos);
    assert(!m.serial.waiting);
    puts("PASS real SCBUG 1.8: Fn/Fn banner, H, M write, D read, SPACE, ESC, Intel HEX, G/RET, X; invalid HEX rejected");
    m.trace.enabled=true;m.trace.clear();m.cpu.pc=0x2100;m.cpu.sp=0x3000;m.cpu.halted=false;m.step();m.step();m.step();
    assert(m.trace.count==3);auto t=m.trace.latest(0);assert(t.pc==0x2104&&t.next==0x2107&&t.a==12&&t.bytes[0]==0x32);
    m.hw.output(0x81,0x55);m.hw.input(0x86);assert(m.hw.portLast[1]==0x55&&m.hw.portWrites[1]&&m.hw.portReads[6]);
    for(int i=0;i<200;++i)m.step();
    assert(m.trace.count==128);
    puts("PASS 128-entry trace, actual opcode / PC / A / timing, port counters, bounded history");
}
