#include "ClockBudget.h"
#include "Machine.h"
#include <cassert>
#include <cstdio>
int main() {
    ClockBudget clock;
    Machine m;
    m.hw.rom[0]=0; m.hw.rom[1]=0xC3; m.hw.rom[2]=0; m.hw.rom[3]=0;
    for(int i=0;i<1000;i++) {
        clock.accrue(1000,4000000);
        clock.consume(m.run(clock.due()));
    }
    assert(m.hw.cycles>=4000000 && m.hw.cycles<4000016);
    clock.clear(); clock.accrue(1,1000); assert(clock.due()==0);
    clock.accrue(999,1000); assert(clock.due()==1);
    clock.consume(4); clock.accrue(3000,1000); assert(clock.due()==0);
    clock.accrue(1000,1000); assert(clock.due()==1);
    clock.clear(); clock.accrue(1000000,4000000); assert(clock.due()==12000);
    unsigned total=0;
    while(clock.due()) {unsigned n=clock.due();total+=n;clock.consume(n);}
    assert(total==80000);
    puts("PASS cycle credit, instruction overshoot, slow clock, stall cap");
}
