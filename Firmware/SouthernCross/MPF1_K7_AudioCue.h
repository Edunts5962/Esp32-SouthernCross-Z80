#pragma once
#include <stdint.h>
// Short illustrative cassette-style FSK cue, NOT a decodable historical tape.
// Encoded request: 0x10000 save, 0x20000 load, 0x30000 verify,
// 0x40000 error, 0x50000 simple confirmation; low 16 bits = record CRC.
struct MPFK7AudioCue {
 uint32_t code=0,pos=0,phase=0;
 void start(uint32_t c){code=c;pos=phase=0;}
 void stop(){code=0;}
 bool active() const{return code!=0;}
 int16_t sample(){
  if(!code)return 0;
  const unsigned kind=code>>16; unsigned ms=pos/48, hz=0;
  unsigned end=0;
  if(kind==1||kind==2){
   // 80 ms pilot, 16 CRC-derived 20 ms symbols, pause, short success beeps.
   end=650;
   if(ms<80)hz=2400;
   else if(ms<400){unsigned bit=(ms-80)/20;hz=((code>>bit)&1)?2400:1200;}
   else if(ms>=450&&ms<500)hz=kind==1?1500:1800;
   else if(kind==1&&ms>=550&&ms<600)hz=1900;
  }else if(kind==4){end=320;if(ms<65||(ms>=110&&ms<175)||(ms>=220&&ms<285))hz=550;}
  else {end=kind==5?220:100;if(ms<65)hz=1500;else if(kind==5&&ms>=115&&ms<180)hz=1900;}
  int16_t out=0;if(hz){phase=(phase+hz)%48000;out=phase<24000?5000:-5000;}else phase=0;
  if(++pos>=end*48)stop();return out;
 }
};
