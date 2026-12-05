#pragma once
#include <stdint.h>
#include <string.h>
#include <stddef.h>
#include <math.h>

// Experimental virtual bus. Not the verified PCB address decoding.
// APU uses the AMD fixed-point command codes, with a bounded byte stack.
class ScientificExtensions {
public:
    enum Card : uint8_t { APU=1, MEM=2, ALED=4, LCD=8 };
    uint8_t enabled=0;
    uint8_t memoryProtect=0; // bit 0: 8 KiB socket, bit 1: 32 KiB socket; virtual write-protect
    uint8_t memory[0xA000]{}; // 8 KiB + 32 KiB, disjoint from base board
    uint8_t stack[16]{}, depth=0, status=0, command=0;
    bool serviceRequest=false; // logical SVREQ; not connected to a verified PCB IRQ
    enum ApuStatus : uint8_t { Carry=1, Overflow=2, Underflow=4, Domain=8, DivideZero=16, Zero=32, Sign=64 };
    // Reference timing from AMD Am9500 Family Interface Manual (1980), p.4-7.
    // These are chip clock cycle ranges, not elapsed Z80 cycles or BUSY emulation.
    struct Timing { uint16_t minimum, maximum; };
    static Timing referenceTiming(uint8_t opcode) {
        switch (opcode & 0x7f) {
            case 0x00: return {4,4};
            case 0x01: return {782,870};
            case 0x02: return {3796,4808};
            case 0x03: return {3840,4878};
            case 0x04: return {4894,5886};
            case 0x05: return {6230,7938};
            case 0x06: return {6304,8284};
            case 0x07: return {4992,6536};
            case 0x08: return {4474,7132};
            case 0x09: return {4298,6956};
            case 0x0a: return {3794,4878};
            case 0x0b: return {8290,12032};
            case 0x10: return {54,368};
            case 0x11: return {70,370};
            case 0x12: return {146,168};
            case 0x13: return {154,184};
            case 0x15: return {16,20};
            case 0x17: case 0x37: return {20,20};
            case 0x18: case 0x38: return {12,12};
            case 0x19: case 0x39: return {26,26};
            case 0x1a: case 0x77: return {16,16};
            case 0x1c: return {56,342};
            case 0x1d: return {62,156};
            case 0x1e: return {90,336};
            case 0x1f: return {90,214};
            case 0x2c: return {20,22};
            case 0x2d: return {38,40};
            case 0x2e: return {194,210};
            case 0x2f: return {196,210};
            case 0x34: return {26,28};
            case 0x36: case 0x3c: return {182,218};
            case 0x6c: return {16,18};
            case 0x6d: return {30,32};
            case 0x6e: return {84,94};
            case 0x6f: return {84,94};
            case 0x74: return {22,24};
            case 0x76: case 0x7c: return {80,98};
            case 0x78: return {10,10};
            case 0x79: return {18,18};
            default: return {0,0};
        }
    }
    // Optional compatibility-safe timing model: APU and Z80 clocks assumed 1:1.
    // Results become visible only when the logical command completes.
    bool timed=false, deferredService=false;
    uint32_t busyCycles=0, waitCycles=0;
    uint32_t totalWaitCycles=0;
    uint8_t pendingCommand=0;
    void advance(uint32_t cycles) {
        if (!busyCycles) return;
        if (cycles < busyCycles) {busyCycles-=cycles;return;}
        busyCycles=0;
        const uint8_t completed=pendingCommand;
        pendingCommand=0;
        execute(completed);
        deferredService=false;
    }
    void setTimed(bool value) {
        if (!value) advance(busyCycles);
        timed=value;
    }
    uint32_t waitForData() {
        const uint32_t delay=busyCycles;
        advance(delay);waitCycles+=delay;totalWaitCycles+=delay;return delay;
    }
    uint8_t visibleStatus() const {return busyCycles?uint8_t(0x80):status;}
    uint32_t apuOps=0, memReads=0, memWrites=0, ledFrames=0, lcdWrites=0;
    uint8_t rgb[8][3]{}, pending[24]{}, ledCount=0, ledError=0;
    uint8_t chars[80]{}, cursor=0;
    bool lcdOn=false, increment=true;
    ScientificExtensions() { reset(); }
    void resetApu() {
        depth=status=command=0;
        serviceRequest=deferredService=false;
        busyCycles=waitCycles=totalWaitCycles=0;
        pendingCommand=0;
        apuOps=0;
        memset(stack,0,sizeof(stack));
    }
    void reset() {
        resetApu();
        ledCount=ledError=cursor=0;
        memReads=memWrites=ledFrames=lcdWrites=0;
        memset(rgb,0,sizeof(rgb));
        memset(pending,0,sizeof(pending)); memset(chars,' ',sizeof(chars));
        lcdOn=false; increment=true;
    }
    bool mapped(uint16_t a) const {
        return (enabled&MEM) && ((a>=0x4000 && a<0x6000) || a>=0x8000);
    }
    bool writable(uint16_t a) const { return mapped(a) && !(memoryProtect & (a<0x6000?1:2)); }
    size_t index(uint16_t a) const { return a<0x6000 ? a-0x4000 : a-0x8000+0x2000; }
    uint8_t read(uint16_t a) const { return mapped(a)?memory[index(a)]:0xFF; }
    void write(uint16_t a,uint8_t v) { if(writable(a)){memory[index(a)]=v;++memWrites;} }
    void push(uint8_t v) {
        if(depth==sizeof(stack)){status=0x04;return;}
        stack[depth++]=v;
    }
    uint8_t pop() {
        if(!depth){status=0x04;return 0xFF;}
        return stack[--depth];
    }
    uint32_t popWord(unsigned n) {
        if((n!=2 && n!=4) || depth<n){status=Underflow;return 0xffffffffu;}
        uint32_t v=0;
        for(unsigned i=0;i<n;++i)v=(v<<8)|pop();
        return v;
    }
    void pushWord(uint32_t v,unsigned n) {
        if((n!=2 && n!=4) || n>sizeof(stack)-depth){status=Underflow;return;}
        for(unsigned i=0;i<n;++i){push(uint8_t(v));v>>=8;}
    }
    static int64_t signedWord(uint32_t v,unsigned n) {
        return (v & (uint32_t(1)<<(n*8-1))) ? int64_t(v)-(int64_t(1)<<(n*8)) : int64_t(v);
    }
    // AMD format: sign, signed seven-bit exponent, explicit 24-bit fraction.
    // Host arithmetic is rounded to the format, not a microcode recreation.
    static bool decodeFloat(uint32_t raw, double &value) {
        if(!raw){value=0;return true;}
        if(!(raw&0x800000u))return false;
        int exp=int((raw>>24)&127); if(exp>=64)exp-=128;
        value=ldexp(double(raw&0xffffffu),exp-24);
        if(raw&0x80000000u)value=-value;
        return true;
    }
    uint32_t encodeFloat(double value) {
        if(value==0){status|=Zero;return 0;}
        const bool negative=value<0;
        if(!isfinite(value)){status|=Overflow;return 0;}
        int exp=0;
        double fraction=frexp(fabs(value),&exp);
        const double scaled=ldexp(fraction,24);
        uint32_t mantissa=uint32_t(scaled);
        if(scaled-double(mantissa)>=0.5)++mantissa;
        if(mantissa==0x1000000u){mantissa>>=1;++exp;}
        if(exp>63 || exp<-64){status|=exp>63?Overflow:Underflow;return 0;}
        if(negative)status|=Sign;
        return (negative?0x80000000u:0u)|(uint32_t(exp&127)<<24)|mantissa;
    }
    void finishInteger(uint32_t result,unsigned n) {
        if(n==2)result&=0xffffu;
        if(!result)status|=Zero;
        if(result&(uint32_t(1)<<(n*8-1)))status|=Sign;
        pushWord(result,n);
    }
    void execute(uint8_t c) {
        command=c;status=0;++apuOps;
        serviceRequest=(c&0x80)!=0;
        c&=0x7f;
        if(c==0)return;
        // Derived floating-point operations use radians and the AMD 24-bit
        // mantissa. Preserve operands on domain errors; this is a bounded
        // laboratory stack, not a cycle-accurate recreation of AMD silicon.
        if ((c>=1 && c<=0x0b) || (c>=0x10 && c<=0x13) || c==0x15) {
            const bool binary=c==0x0b || (c>=0x10 && c<=0x13);
            if(depth<(binary?8:4)){status=Underflow;return;}
            uint32_t rawB=popWord(4),rawA=binary?popWord(4):0;
            double a=0,b=0,result=0;
            auto restore=[&](){if(binary)pushWord(rawA,4);pushWord(rawB,4);status=Domain;};
            if(!decodeFloat(rawB,b)||!decodeFloat(rawA,a)){restore();return;}
            switch(c){
                case 1: if(b<0){restore();return;} result=sqrt(b);break;
                case 2: result=sin(b);break;
                case 3: result=cos(b);break;
                case 4: result=tan(b);break;
                case 5: if(fabs(b)>1){restore();return;} result=asin(b);break;
                case 6: if(fabs(b)>1){restore();return;} result=acos(b);break;
                case 7: result=atan(b);break;
                case 8: if(b<=0){restore();return;} result=log10(b);break;
                case 9: if(b<=0){restore();return;} result=log(b);break;
                case 0x0a: result=exp(b);if(result==0){status=Underflow;pushWord(0,4);return;}break;
                case 0x0b:
                    if((a<0 && trunc(b)!=b)||(a==0 && b==0)){restore();return;}
                    if(a==0 && b<0){pushWord(rawA,4);status=DivideZero;return;}
                    result=pow(a,b);
                    if(result==0 && a!=0){status=Underflow;pushWord(0,4);return;}
                    break;
                case 0x10: result=a+b;break;
                case 0x11: result=a-b;break;
                case 0x12: result=a*b;break;
                case 0x13: if(b==0){pushWord(rawA,4);status=DivideZero;return;}result=a/b;break;
                case 0x15: result=-b;break;
            }
            pushWord(encodeFloat(result),4);return;
        }
        if(c==0x1c || c==0x1d){ // FLTD / FLTS
            unsigned n=c==0x1c?4:2;
            if(depth<n || sizeof(stack)-depth+n<4){status=Underflow;return;}
            pushWord(encodeFloat(double(signedWord(popWord(n),n))),4);return;
        }
        if(c==0x1e || c==0x1f){ // FIXD / FIXS, truncate toward zero
            if(depth<4){status=Underflow;return;}
            unsigned n=c==0x1e?4:2;
            uint32_t raw=popWord(4);double value=0;
            if(!decodeFloat(raw,value)){pushWord(raw,4);status=Domain;return;}
            value=trunc(value);double bound=ldexp(1.0,n*8-1);
            if(value < -bound || value>=bound){pushWord(raw,4);status=Overflow;return;}
            finishInteger(uint32_t(int64_t(value)),n);return;
        }
        if(c==0x1a){ // PUPI
            if(sizeof(stack)-depth<4){status=Underflow;return;}
            pushWord(encodeFloat(3.14159265358979323846),4);return;
        }
        if(c==0x74 || c==0x34){
            unsigned n=c==0x74?2:4;
            if(depth<n){status=Underflow;return;}
            int64_t value=signedWord(popWord(n),n);
            if(value==-(int64_t(1)<<(8*n-1)))status=Overflow;
            finishInteger(uint32_t(-value),n);return;
        }
        if(c==0x77 || c==0x37 || c==0x17){
            unsigned n=c==0x77?2:4;
            if(depth<n || sizeof(stack)-depth<n){status=Underflow;return;}
            memcpy(stack+depth,stack+depth-n,n);depth+=n;
            uint32_t raw=0;
            for(unsigned i=0;i<n;++i)raw|=uint32_t(stack[depth-n+i])<<(8*i);
            if(!raw)status|=Zero;
            if(raw&(uint32_t(1)<<(8*n-1)))status|=Sign;
            return;
        }
        // AMD POP rotates the TOS to the bottom; XCH swaps TOS and NOS.
        // In the bounded laboratory model, rotate only occupied bytes.
        if(c==0x78 || c==0x38 || c==0x18 || c==0x79 || c==0x39 || c==0x19){
            const unsigned n=(c==0x78 || c==0x79)?2:4;
            const bool exchange=(c&1)!=0;
            if(depth<(exchange?2*n:n) || depth%n){status=Underflow;return;}
            uint8_t top[4];
            memcpy(top,stack+depth-n,n);
            if(exchange){
                memcpy(stack+depth-n,stack+depth-2*n,n);
                memcpy(stack+depth-2*n,top,n);
            }else{
                memmove(stack+n,stack,depth-n);
                memcpy(stack,top,n);
            }
            // Status reflects the new top, without removing it.
            uint32_t raw=0;
            for(unsigned i=0;i<n;++i)raw|=uint32_t(stack[depth-n+i])<<(8*i);
            if(!raw)status|=Zero;
            if(raw&(uint32_t(1)<<(8*n-1)))status|=Sign;
            return;
        }
        if(c==0x7c)c=0x76; // 76 is AMD 1980 documented code; keep 1.3.0 alias
        if(c==0x3c)c=0x36;
        unsigned n=((c>=0x6c && c<=0x6f)||c==0x76)?2:((c>=0x2c && c<=0x2f)||c==0x36)?4:0;
        if(!n){status=Domain;return;} // unsupported operation in bounded lab model
        if(depth<2*n){status=Underflow;return;}
        const uint32_t ub=popWord(n),ua=popWord(n);
        int64_t b=signedWord(ub,n),a=signedWord(ua,n),r=0;
        const int64_t limit=int64_t(1)<<(n*8-1);
        const uint64_t mask=(uint64_t(1)<<(n*8))-1;
        if(c==0x76 || c==0x36){ // signed high half of full-width product
            finishInteger(uint32_t(uint64_t(a*b)>>(n*8)),n);return;
        }
        switch(c&3){
            case 0:r=a+b;if(uint64_t(ua)+ub>mask)status|=Carry;break;
            case 1:r=a-b;if(ua<ub)status|=Carry;break;
            case 2:r=a*b;break;
            case 3:if(!b){pushWord(ua,n);status=DivideZero;return;}r=a/b;break;
        }
        if(r>=limit || r < -limit)status|=Overflow;
        finishInteger(uint32_t(r),n);
    }
    bool handles(uint8_t p) const {
        return ((enabled&APU)&&p>=0x40&&p<=0x41)||
               ((enabled&ALED)&&p>=0x42&&p<=0x43)||
               ((enabled&LCD)&&p>=0x44&&p<=0x45);
    }
    uint8_t input(uint8_t p) {
        switch(p){
            case 0x40:waitForData();return pop();case 0x41:return visibleStatus();
            case 0x42:return ledCount;case 0x43:return ledError;
            case 0x44:return cursor;case 0x45:{uint8_t v=chars[cursor];moveCursor();return v;}
            default:return 0xFF;
        }
    }
    void moveCursor(){cursor=uint8_t((cursor+(increment?1:79))%80);}
    void output(uint8_t p,uint8_t v) {
        switch(p){
            case 0x40:waitForData();push(v);break;
            case 0x41:
                waitForData();
                if(timed && referenceTiming(v).maximum){
                    command=v;
                    pendingCommand=v;
                    busyCycles=referenceTiming(v).maximum;
                    deferredService=(v&0x80)!=0;
                    serviceRequest=false;
                }else execute(v);
                break;
            case 0x42:if(ledCount<24)pending[ledCount++]=v;else ledError=1;break;
            case 0x43:
                if(v==0){ledCount=ledError=0;}
                else if(v==1 && ledCount && ledCount%3==0 && !ledError){
                    for(unsigned i=0;i<ledCount/3;++i){rgb[i][0]=pending[3*i+1];rgb[i][1]=pending[3*i];rgb[i][2]=pending[3*i+2];}
                    ++ledFrames;ledCount=0;
                }else ledError=1;
                break;
            case 0x44:
                if(v==1){memset(chars,' ',sizeof(chars));cursor=0;}
                else if(v==2)cursor=0;
                else if(v&0x80){uint8_t a=v&0x7F;if(a<40)cursor=a;else if(a>=0x40&&a<0x68)cursor=a-0x40+40;}
                else if((v&0xF8)==8)lcdOn=(v&4)!=0;
                else if((v&0xFC)==4)increment=(v&2)!=0;
                break;
            case 0x45:chars[cursor]=v;moveCursor();++lcdWrites;break;
        }
    }
};
