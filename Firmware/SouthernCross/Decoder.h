#pragma once
#include <stdint.h>
#include <stdio.h>
#include <string.h>
// Z80 base table, CB, documented/common ED and IX/IY forms.
// Unknown ED and unsupported indexed encodings remain explicit bytes.
struct Decoded { uint8_t length; char text[38]; };
inline Decoded decodeZ80(uint16_t pc, const uint8_t *d) {
    Decoded v{1,{}};
    const char *r[]={"B","C","D","E","H","L","(HL)","A"};
    const char *rp[]={"BC","DE","HL","SP"};
    const char *rp2[]={"BC","DE","HL","AF"};
    const char *cc[]={"NZ","Z","NC","C","PO","PE","P","M"};
    const char *alu[]={"ADD A,","ADC A,","SUB ","SBC A,","AND ","XOR ","OR ","CP "};
    const char *rot[]={"RLC","RRC","RL","RR","SLA","SRA","SLL","SRL"};
    uint8_t op=d[0], x=op>>6,y=(op>>3)&7,z=op&7,p=y>>1,q=y&1;
    unsigned nn=d[1]|(d[2]<<8);
    auto f=[&](uint8_t n,const char *fmt,auto... args){v.length=n;snprintf(v.text,sizeof(v.text),fmt,args...);};
    if(op==0xCB){
        x=d[1]>>6;y=(d[1]>>3)&7;z=d[1]&7;
        if(x==0)f(2,"%s %s",rot[y],r[z]);else f(2,"%s %u,%s",x==1?"BIT":x==2?"RES":"SET",y,r[z]);
    } else if(op==0xED){
        x=d[1]>>6;y=(d[1]>>3)&7;z=d[1]&7;p=y>>1;q=y&1;
        if(x==1){switch(z){
            case 0: if(y==6)f(2,"IN (C)");else f(2,"IN %s,(C)",r[y]);break;
            case 1: f(2,"OUT (C),%s",y==6?"0":r[y]);break;
            case 2: f(2,"%s HL,%s",q?"ADC":"SBC",rp[p]);break;
            case 3: nn=d[2]|(d[3]<<8);if(q)f(4,"LD %s,(%04Xh)",rp[p],nn);else f(4,"LD (%04Xh),%s",nn,rp[p]);break;
            case 4: f(2,"NEG");break;
            case 5: f(2,d[1]==0x4D?"RETI":"RETN");break;
            case 6: {const int im[]={0,0,1,2,0,0,1,2};f(2,"IM %d",im[y]);break;}
            case 7: {const char *a[]={"LD I,A","LD R,A","LD A,I","LD A,R","RRD","RLD","DB EDh,77h","DB EDh,7Fh"};f(2,"%s",a[y]);break;}
        }}else if(x==2&&y>=4&&z<4){const char *a[4][4]={{"LDI","CPI","INI","OUTI"},{"LDD","CPD","IND","OUTD"},{"LDIR","CPIR","INIR","OTIR"},{"LDDR","CPDR","INDR","OTDR"}};f(2,"%s",a[y-4][z]);}
        else f(2,"DB EDh,%02Xh",d[1]);
    } else if(op==0xDD||op==0xFD){
        // Bounded decoding: do not claim a mnemonic for unsupported prefix chains.
        const char *ix=op==0xDD?"IX":"IY";uint8_t a=d[1];unsigned w=d[2]|(d[3]<<8);
        if(a==0x21)f(4,"LD %s,%04Xh",ix,w);
        else if(a==0x22)f(4,"LD (%04Xh),%s",w,ix);
        else if(a==0x2A)f(4,"LD %s,(%04Xh)",ix,w);
        else if(a==0x23||a==0x2B||a==0xE1||a==0xE5||a==0xE9||a==0xF9||a==0xE3){const char *m=a==0x23?"INC %s":a==0x2B?"DEC %s":a==0xE1?"POP %s":a==0xE5?"PUSH %s":a==0xE9?"JP (%s)":a==0xF9?"LD SP,%s":"EX (SP),%s";f(2,m,ix);}
        else if((a&0xCF)==0x09)f(2,"ADD %s,%s",ix,((a>>4)&3)==2?ix:rp[(a>>4)&3]);
        else if(a==0x36)f(4,"LD (%s%+d),%02Xh",ix,(int)(int8_t)d[2],d[3]);
        else if(a==0x34||a==0x35)f(3,"%s (%s%+d)",a==0x34?"INC":"DEC",ix,(int)(int8_t)d[2]);
        else if(a>=0x40&&a<0x80&&a!=0x76&&(a&7)==6)f(3,"LD %s,(%s%+d)",r[(a>>3)&7],ix,(int)(int8_t)d[2]);
        else if(a>=0x70&&a<=0x77&&a!=0x76)f(3,"LD (%s%+d),%s",ix,(int)(int8_t)d[2],r[a&7]);
        else if(a>=0x80&&a<0xC0&&(a&7)==6)f(3,"%s(%s%+d)",alu[(a>>3)&7],ix,(int)(int8_t)d[2]);
        else if(a==0xCB){unsigned t=d[3]>>6,b=(d[3]>>3)&7,c=d[3]&7;if(c!=6&&t!=1)f(4,"DB %02Xh,CBh,%02Xh,%02Xh",op,d[2],d[3]);else if(t==0)f(4,"%s (%s%+d)",rot[b],ix,(int)(int8_t)d[2]);else f(4,"%s %u,(%s%+d)",t==1?"BIT":t==2?"RES":"SET",b,ix,(int)(int8_t)d[2]);}
        else f(1,"DB %02Xh (prefixe)",op);
    } else if(x==0){switch(z){
        case 0: if(y==0)f(1,"NOP");else if(y==1)f(1,"EX AF,AF'");else {unsigned a=(uint16_t)(pc+2+(int8_t)d[1]);if(y==2)f(2,"DJNZ %04Xh",a);else if(y==3)f(2,"JR %04Xh",a);else f(2,"JR %s,%04Xh",cc[y-4],a);}break;
        case 1: if(q)f(1,"ADD HL,%s",rp[p]);else f(3,"LD %s,%04Xh",rp[p],nn);break;
        case 2: if(p<2) {if(q)f(1,"LD A,(%s)",rp[p]);else f(1,"LD (%s),A",rp[p]);}else if(p==2){if(q)f(3,"LD HL,(%04Xh)",nn);else f(3,"LD (%04Xh),HL",nn);}else{if(q)f(3,"LD A,(%04Xh)",nn);else f(3,"LD (%04Xh),A",nn);}break;
        case 3: f(1,"%s %s",q?"DEC":"INC",rp[p]);break;
        case 4: f(1,"INC %s",r[y]);break;
        case 5: f(1,"DEC %s",r[y]);break;
        case 6: f(2,"LD %s,%02Xh",r[y],d[1]);break;
        case 7: {const char *a[]={"RLCA","RRCA","RLA","RRA","DAA","CPL","SCF","CCF"};f(1,"%s",a[y]);break;}
    }}else if(x==1){if(op==0x76)f(1,"HALT");else f(1,"LD %s,%s",r[y],r[z]);}
    else if(x==2)f(1,"%s%s",alu[y],r[z]);
    else {switch(z){
        case 0:f(1,"RET %s",cc[y]);break;
        case 1:if(!q)f(1,"POP %s",rp2[p]);else {const char *a[]={"RET","EXX","JP (HL)","LD SP,HL"};f(1,"%s",a[p]);}break;
        case 2:f(3,"JP %s,%04Xh",cc[y],nn);break;
        case 3:if(y==0)f(3,"JP %04Xh",nn);else if(y==2)f(2,"OUT (%02Xh),A",d[1]);else if(y==3)f(2,"IN A,(%02Xh)",d[1]);else {const char *a[]={"","","","","EX (SP),HL","EX DE,HL","DI","EI"};f(1,"%s",a[y]);}break;
        case 4:f(3,"CALL %s,%04Xh",cc[y],nn);break;
        case 5:if(!q)f(1,"PUSH %s",rp2[p]);else f(3,"CALL %04Xh",nn);break;
        case 6:f(2,"%s%02Xh",alu[y],d[1]);break;
        case 7:f(1,"RST %02Xh",y*8);break;
    }}
    return v;
}
