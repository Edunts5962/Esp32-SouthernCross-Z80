#pragma once
#include <stdint.h>
extern "C" {
#include "z80.h"
}

// A virtual event generator. All times are emulated T-states, never wall time.
// A request is latched by the existing core until acknowledged; repeated
// requests while pending are counted as coalesced, not queued or overwritten.
struct IrqEvent {
    uint64_t cycle;
    uint16_t pc, next, spBefore, spAfter;
    uint8_t kind, vector;
    uint32_t latency;
};
class IrqLaboratory {
public:
    static constexpr unsigned Capacity=32;
    bool active=false, automatic=false, autoNmi=false;
    uint8_t vector=0x10;
    uint16_t frequency=1;
    uint32_t clock=4000000;
    uint64_t nextTick=0, requestedAt[2]{};
    bool ownPending[2]{};
    uint32_t requested[2]{}, accepted[2]{}, coalesced[2]{};
    uint16_t initialSP=0, minSP=0, guardLow=0x2000, guardHigh=0x4000;
    bool stackKnown=false, stackWarning=false;
    unsigned count=0, head=0, depth=0;
    IrqEvent events[Capacity]{};
    void reset(){*this=IrqLaboratory{};}
    void start(uint16_t sp){reset();active=true;initialSP=minSP=sp;stackKnown=true;}
    void append(const IrqEvent &e){events[head]=e;head=(head+1)%Capacity;if(count<Capacity)++count;}
    IrqEvent latest(unsigned i)const{return i<count?events[(head+Capacity-1-i)%Capacity]:IrqEvent{};}
    uint32_t period()const{return clock/frequency ? clock/frequency:1;}
    void setAuto(bool on,uint64_t cycles,uint32_t hz){automatic=on;clock=hz?hz:4000000;nextTick=cycles+period();}
    bool request(z80 &c,uint64_t cycles,bool nmi){
        if(!active)start(c.sp);
        const unsigned k=nmi?1:0;
        ++requested[k];
        if(nmi?c.nmi_pending:c.int_pending){++coalesced[k];return false;}
        if(nmi)z80_gen_nmi(&c);else z80_gen_int(&c,vector);
        ownPending[k]=true;requestedAt[k]=cycles;
        append({cycles,c.pc,c.pc,c.sp,c.sp,uint8_t(nmi?6:5),vector,0});return true;
    }
    void schedule(z80 &c,uint64_t cycles){
        if(!active||!automatic||cycles<nextTick)return;
        const uint64_t elapsed=(cycles-nextTick)/period();
        nextTick+=(elapsed+1)*period();
        // Do not feed arbitrary non-RST opcodes to the IM0 core.
        if(!autoNmi&&c.interrupt_mode==0&&((vector&0xc7)!=0xc7||vector==0xc7||vector==0xf7)){automatic=false;return;}
        request(c,cycles,autoNmi);
        requested[autoNmi?1:0]+=uint32_t(elapsed);coalesced[autoNmi?1:0]+=uint32_t(elapsed);
    }
    void after(const z80 &c,uint64_t cycles,uint16_t pc,uint16_t sp,uint8_t op,uint8_t op2,uint8_t bus){
        if(!active)return;
        const uint8_t e=c.debug_event;
        if(e==0 && (op==0x31 || op==0xf9 || ((op==0xdd||op==0xfd)&&op2==0xf9))){initialSP=minSP=c.sp;stackKnown=true;}
        if(stackKnown && c.sp<minSP)minSP=c.sp;
        if(stackKnown && c.sp!=sp && (c.sp<guardLow||c.sp>guardHigh))stackWarning=true;
        if(e){uint32_t latency=UINT32_MAX;if(e<=2){unsigned k=e-1;++depth;++accepted[k];if(ownPending[k]){latency=uint32_t(cycles-requestedAt[k]);ownPending[k]=false;}}
            append({cycles,pc,c.pc,sp,c.sp,e,bus,latency});if(e>=3 && depth)--depth;
        }else if(c.sp!=sp && depth){uint8_t kind=c.sp<sp?7:8;append({cycles,pc,c.pc,sp,c.sp,kind,0,0});}
    }
};
