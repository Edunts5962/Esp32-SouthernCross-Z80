#pragma once
#include "z80.h"
// Register indices shared with the web debugger. No bus accesses, CPU core only.
namespace mpf26 {
constexpr uint8_t Count=22;
static inline uint8_t flags(const z80& z){return (z.sf<<7)|(z.zf<<6)|(z.yf<<5)|(z.hf<<4)|(z.xf<<3)|(z.pf<<2)|(z.nf<<1)|z.cf;}
static inline void setFlags(z80& z,uint8_t f){z.sf=!!(f&128);z.zf=!!(f&64);z.yf=!!(f&32);z.hf=!!(f&16);z.xf=!!(f&8);z.pf=!!(f&4);z.nf=!!(f&2);z.cf=!!(f&1);}
static inline uint16_t pair(uint8_t h,uint8_t l){return (uint16_t(h)<<8)|l;}
static inline void split(uint8_t& h,uint8_t& l,uint16_t v){h=v>>8;l=v;}
static inline void capture(const z80& z,uint16_t* r){
 r[0]=pair(z.a,flags(z));r[1]=pair(z.b,z.c);r[2]=pair(z.d,z.e);r[3]=pair(z.h,z.l);
 r[4]=pair(z.a_,z.f_);r[5]=pair(z.b_,z.c_);r[6]=pair(z.d_,z.e_);r[7]=pair(z.h_,z.l_);
 r[8]=z.pc;r[9]=z.sp;r[10]=z.ix;r[11]=z.iy;r[12]=z.i;r[13]=z.r;
 r[14]=z.a;r[15]=flags(z);r[16]=z.b;r[17]=z.c;r[18]=z.d;r[19]=z.e;r[20]=z.h;r[21]=z.l;
}
static inline bool valid(unsigned k,unsigned v){return k<Count&&v<=(k<12?65535u:255u);}
static inline bool edit(z80& z,unsigned k,uint16_t old,uint16_t v){
 if(!valid(k,v))return false;uint16_t r[Count];capture(z,r);if(r[k]!=old)return false;
 switch(k){case 0:z.a=v>>8;setFlags(z,v);break;case 1:split(z.b,z.c,v);break;case 2:split(z.d,z.e,v);break;case 3:split(z.h,z.l,v);break;
 case 4:split(z.a_,z.f_,v);break;case 5:split(z.b_,z.c_,v);break;case 6:split(z.d_,z.e_,v);break;case 7:split(z.h_,z.l_,v);break;
 case 8:if(z.pc!=v)z.halted=false;z.pc=v;break;case 9:z.sp=v;break;case 10:z.ix=v;break;case 11:z.iy=v;break;case 12:z.i=v;break;case 13:z.r=v;break;
 case 14:z.a=v;break;case 15:setFlags(z,v);break;case 16:z.b=v;break;case 17:z.c=v;break;case 18:z.d=v;break;case 19:z.e=v;break;case 20:z.h=v;break;case 21:z.l=v;break;default:return false;}
 return true;
}
}
