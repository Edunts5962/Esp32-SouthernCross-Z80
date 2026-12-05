#pragma once
#include <stdint.h>
// Approximation numérique AY : 3 tons, bruit LFSR, enveloppe 16 niveaux.
// Horloge commune MPF-I 1.79 MHz, PCM 22050 Hz. Pas d'allocation.
struct MPFAudioSynth {
 uint32_t tone[3]={},noisePhase=0,lfsr=0x1ffff; uint64_t envPhase=0;
 uint8_t envLevel=0,envShape=255; int8_t envDir=-1;bool envHold=false;
 int32_t dc=0;
 void restartEnvelope(uint8_t shape){envShape=shape&15;envLevel=(shape&4)?0:15;envDir=(shape&4)?1:-1;envHold=false;envPhase=0;}
 int16_t sample(bool pc7,const uint8_t* r,bool psg,uint8_t source){
  int32_t sum=(source&1)?(pc7?3500:-3500):0;
  if(psg&&(source&2)){
   if(envShape!=(r[13]&15))restartEnvelope(r[13]);
   uint32_t ep=(uint32_t)(r[11]|(r[12]<<8));if(!ep)ep=1;
   envPhase+=1790000;
   // 64-bit threshold would overflow for max period; scaled accumulator below.
   // et is safely <= 23.2e9 only for small periods: use uint64_t.
   uint64_t threshold=(uint64_t)22050*16*ep;
   if(envPhase>=threshold){envPhase-=threshold;if(!envHold){int n=(int)envLevel+envDir;if(n>=0&&n<=15)envLevel=n;else if(!(envShape&8)){envLevel=0;envHold=true;}else if(envShape&1){if(envShape&2)envLevel=15-envLevel;envHold=true;}else{if(envShape&2)envDir=-envDir;else envLevel=15-envLevel;}}}
   uint32_t np=r[6]&31;if(!np)np=1;noisePhase+=1790000;uint32_t nt=22050u*16u*np;
   while(noisePhase>=nt){noisePhase-=nt;lfsr=(lfsr>>1)|(((lfsr^(lfsr>>3))&1)<<16);}
   static const int16_t amp[16]={0,32,45,63,90,127,180,254,359,508,718,1015,1435,2029,2870,4058};
   for(int i=0;i<3;i++){
    uint32_t p=r[2*i]|((r[2*i+1]&15)<<8);if(!p)p=1;
    uint32_t t=22050u*16u*p;tone[i]=(tone[i]+1790000u)%t;
    bool on=((r[7]&(1<<i))||tone[i]<t/2)&&((r[7]&(8<<i))||(lfsr&1));
    uint8_t v=(r[8+i]&16)?envLevel:(r[8+i]&15);
    sum+=on?amp[v]:-amp[v];
   }
  }
  // Bloqueur DC : PC7 et les canaux immobiles ne maintiennent pas de courant audio.
  dc+=(sum*256-dc)/128;return (int16_t)(sum-dc/256);
 }
};
