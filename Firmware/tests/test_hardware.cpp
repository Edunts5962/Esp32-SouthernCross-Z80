#include "Hardware.h"
#include <cassert>
#include <cstdio>
int main() {
    Hardware h;
    h.write(0,0x55); assert(h.read(0)==0xff);
    h.write(0x2000,0xa5); assert(h.read(0x2000)==0xa5);
    h.press(19); assert((h.input(0xbe)&0x3f)==0x33); h.release(); assert(!(h.input(0x86)&0x20));
    h.output(0x84,0x3f); h.output(0x85,0x20); h.advance(50); assert(h.visible(0)==0x3f);
    h.output(0x85,0x40); assert(h.speakerEdges==0); h.output(0x85,0xc0); assert(h.speakerEdges==1);
    h.output(0x81,0xa5); assert(h.relays==0xa5);
    h.output(0x80,0x5a); h.output(0x82,0x80); assert(h.visibleRow(0)==0x5a);
    h.output(0x80,0);h.output(0x82,0);h.advance(160001);assert(h.visible(0)==0 && h.visibleRow(0)==0);
    h.reset(); assert(h.read(0x2000)==0xa5);
    puts("PASS ROM protection, RAM, keyboard/DA, IO mirrors, display, speaker bit, extensions, persistence");
}
