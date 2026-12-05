#pragma once
#include <Arduino.h>
#include <Wire.h>
#include <driver/i2s_std.h>
#include <atomic>
#include "MPF1_AudioSynth.h"
#include "MPF1_K7_AudioCue.h"
static std::atomic<bool> scRelayClickPending{false};
static std::atomic<int> mpfK7SoundMode{0},mpfK7CueActive{0}; // 0 cassette, 1 short, 2 silent
// Audio explicitement facultatif. Producteur CPU unique, consommateur DMA unique.
static std::atomic<uint32_t> mpfAudioHead{0},mpfAudioTail{0},mpfAudioDrops{0};
static std::atomic<int> mpfAudioVolume{50},mpfAudioSource{3},mpfAudioReady{0},mpfAudioOn{0},mpfAudioPeak{0};
static std::atomic<int16_t> mpfAudioWave[32]{};
static std::atomic<uint32_t> mpfAudioEpoch{0}, mpfAudioGapCycles{0};
static std::atomic<int> mpfAmpActiveLow{1},mpfAudioTest{0},mpfAudioTestActive{0},mpfAudioErrors{0};
static i2s_chan_handle_t mpfTx=nullptr;
static constexpr uint32_t MPF_AUDIO_CAP=2048;
static int16_t mpfAudioRing[MPF_AUDIO_CAP];
static MPFAudioSynth mpfSynth;
static uint32_t mpfAudioLast=0,mpfAudioFrac=0;static bool mpfAudioRunning=false;
static void mpfAudioReset(uint32_t cycle){mpfAudioLast=cycle;mpfAudioFrac=0;mpfAudioRunning=false;mpfSynth=MPFAudioSynth{};mpfAudioEpoch.fetch_add(1,std::memory_order_relaxed);}
// Appelé avant changement de PC7/PSG et à la fin des rafales CPU, jamais de délai.
static void mpfAudioAdvance(uint32_t cycle,bool pc7,const uint8_t* regs,bool psg){
 if(!mpfAudioOn.load(std::memory_order_relaxed)){mpfAudioRunning=false;mpfAudioLast=cycle;return;}
 if(!mpfAudioRunning){mpfAudioRunning=true;mpfAudioLast=cycle;mpfAudioFrac=0;return;}
 uint32_t delta=cycle-mpfAudioLast;mpfAudioLast=cycle;if(delta>16000){mpfAudioFrac=0;mpfAudioGapCycles.fetch_add(delta,std::memory_order_relaxed);return;}
 uint32_t total=mpfAudioFrac+delta*22050u;uint32_t count=total/4000000u;mpfAudioFrac=total%4000000u;
 uint32_t h=mpfAudioHead.load(std::memory_order_relaxed),t=mpfAudioTail.load(std::memory_order_acquire);int source=mpfAudioSource.load(std::memory_order_relaxed);
 for(uint32_t n=0;n<count;n++){
  int16_t s=mpfSynth.sample(pc7,regs,psg,source);
  if(h-t<MPF_AUDIO_CAP){mpfAudioRing[h&(MPF_AUDIO_CAP-1)]=s;++h;}else mpfAudioDrops.fetch_add(1,std::memory_order_relaxed);
 }
 mpfAudioHead.store(h,std::memory_order_release);
}
static bool mpfCodecWrite(uint8_t r,uint8_t v){Wire.beginTransmission(0x18);Wire.write(r);Wire.write(v);return Wire.endTransmission()==0;}
// KiwiSDR v0.18.1: GPIO1 actif bas par defaut, 48 kHz / Philips / MCLK 256fs.
// Wire reste l'unique maitre du bus tactile; acces codec uniquement au boot.
static void mpfAmp(bool on){digitalWrite(1,(on==bool(mpfAmpActiveLow.load()))?LOW:HIGH);}
static void mpfAudioDeinit(){mpfAmp(false);if(mpfTx){i2s_channel_disable(mpfTx);i2s_del_channel(mpfTx);mpfTx=nullptr;}}
static bool mpfAudioInit(){
 pinMode(1,OUTPUT);mpfAmp(false);
 i2s_chan_config_t cc=I2S_CHANNEL_DEFAULT_CONFIG(I2S_NUM_0,I2S_ROLE_MASTER);
 cc.dma_desc_num=6;cc.dma_frame_num=240;cc.auto_clear=true;
 if(i2s_new_channel(&cc,&mpfTx,nullptr)!=ESP_OK)return false;
 i2s_std_config_t sc={};sc.clk_cfg=I2S_STD_CLK_DEFAULT_CONFIG(48000);
 sc.slot_cfg=I2S_STD_PHILIPS_SLOT_DEFAULT_CONFIG(I2S_DATA_BIT_WIDTH_16BIT,I2S_SLOT_MODE_STEREO);
 sc.gpio_cfg.mclk=(gpio_num_t)4;sc.gpio_cfg.bclk=(gpio_num_t)5;sc.gpio_cfg.ws=(gpio_num_t)7;sc.gpio_cfg.dout=(gpio_num_t)8;sc.gpio_cfg.din=I2S_GPIO_UNUSED;
 if(i2s_channel_init_std_mode(mpfTx,&sc)!=ESP_OK||i2s_channel_enable(mpfTx)!=ESP_OK){mpfAudioDeinit();return false;}
 int16_t silence[480]={};size_t written=0;
 if(i2s_channel_write(mpfTx,silence,sizeof(silence),&written,50)!=ESP_OK){mpfAudioDeinit();return false;}
 delay(30); // MCLK actif avant initialisation codec, comme KiwiSDR.
 Wire.setClock(100000); // cadence codec du projet Kiwi, uniquement au boot
 if(!mpfCodecWrite(0x00,0x1f)){Wire.setClock(400000);mpfAudioDeinit();return false;}delay(20);
 const uint8_t seq[][2]={{0x00,0x00},{0x45,0x00},{0x01,0x30},{0x02,0x00},{0x03,0x10},{0x16,0x24},{0x04,0x10},{0x05,0x00},{0x0b,0x00},{0x0c,0x00},{0x10,0x1f},{0x11,0x7f},{0x00,0x80},{0x01,0x3f},{0x02,0x00},{0x05,0x00},{0x03,0x10},{0x04,0x10},{0x07,0x00},{0x08,0xff},{0x06,0x03},{0x09,0x0c},{0x0a,0x0c},{0x13,0x10},{0x1b,0x0a},{0x1c,0x6a},{0x17,0xbf},{0x0e,0x02},{0x12,0x00},{0x0d,0x01},{0x15,0x40},{0x37,0x08},{0x45,0x00},{0x31,0x00},{0x32,0xbf}};
 for(auto &x:seq)if(!mpfCodecWrite(x[0],x[1])){Wire.setClock(400000);mpfAudioDeinit();return false;}
 Wire.setClock(400000); // configuration tactile originelle
 Serial.println("[AUDIO] ES8311 sequence Kiwi / I2S 48000 / GPIO1 actif BAS par defaut");return true;
}
static bool mpfStartAudioTest(int hz){if(!mpfAudioReady.load())return false;mpfAudioTest.store(hz);return true;}
static void mpfK7AudioNotify(uint8_t op,bool ok,uint32_t crc){
 if(!mpfAudioReady.load()||op==1)return;
 int mode=mpfK7SoundMode.load();if(mode==2)return;
 unsigned kind=!ok?4:op==4?3:mode==1?(op==2?5:3):op==2?1:2;
 mpfAudioTest.store((int)((kind<<16)|(crc&0xffffu)));
}
static void mpfAudioWorker(void*){
 int16_t pcm[480];bool amp=false;int polarity=mpfAmpActiveLow.load();uint32_t epoch=mpfAudioEpoch.load(),phase=48000;
 int held=0,previous=0,hz=0;int32_t smooth1=0,smooth2=0;uint32_t remaining=0,testPhase=0;MPFK7AudioCue cue; unsigned clickLeft=0; uint32_t clickNoise=0x1ACEB00Cu;
 while(true){
  if(scRelayClickPending.exchange(false))clickLeft=960;
  int requested=mpfAudioTest.exchange(0);if(requested>=0x10000){remaining=0;cue.start((uint32_t)requested);}else if(requested>0){cue.stop();hz=requested;remaining=48000;testPhase=0;}else if(requested<0){remaining=0;cue.stop();}
  mpfAudioTestActive.store(remaining?hz:0);
  if(mpfK7SoundMode.load()==2)cue.stop();
  mpfK7CueActive.store(cue.active()?1:0);
  bool on=mpfAudioOn.load()!=0;bool wanted=on||remaining||cue.active();
  if(wanted!=amp||polarity!=mpfAmpActiveLow.load()){mpfAmp(wanted);amp=wanted;polarity=mpfAmpActiveLow.load();}
  if(epoch!=mpfAudioEpoch.load()){epoch=mpfAudioEpoch.load();mpfAudioTail.store(mpfAudioHead.load(std::memory_order_acquire),std::memory_order_release);held=0;previous=0;smooth1=smooth2=0;phase=48000;clickLeft=0;}
  if(!wanted){clickLeft=0;mpfAudioTail.store(mpfAudioHead.load(std::memory_order_acquire),std::memory_order_release);mpfAudioPeak.store(0);held=0;previous=0;smooth1=smooth2=0;phase=48000;vTaskDelay(pdMS_TO_TICKS(15));continue;}
  uint32_t t=mpfAudioTail.load(std::memory_order_relaxed),h=mpfAudioHead.load(std::memory_order_acquire);int volume=mpfAudioVolume.load(),peak=0;
  // Reechantillonnage 22050 -> 48000, sans augmenter la charge du Z80.
  for(int i=0;i<240;i++){
   if(phase>=48000){phase-=48000;previous=held;held=t!=h?mpfAudioRing[(t++)&(MPF_AUDIO_CAP-1)]:0;}
   int sample=on?(previous+(held-previous)*(int32_t)phase/48000):0;phase+=22050;
   if(cue.active())sample=cue.sample();
   else if(remaining){testPhase=(testPhase+hz)%48000;sample=testPhase<24000?6000:-6000;--remaining;}
   // Short damped mechanical transient, not a recording of a Goodsky relay.
   if(clickLeft){clickNoise^=clickNoise<<13;clickNoise^=clickNoise>>17;clickNoise^=clickNoise<<5;
       if(on)sample+=int(clickNoise&255)-128>0?int(clickLeft)*7:-int(clickLeft)*7;
       --clickLeft;
   }
   // Deux poles passe-bas (~2,5 kHz chacun), arithmetique fixe, aucun appel au Z80.
   smooth1+=((sample*256-smooth1)*72)/256;
   smooth2+=((smooth1-smooth2)*72)/256;
   sample=(smooth2/256)*volume/100;pcm[2*i]=pcm[2*i+1]=(int16_t)sample;int absval=sample<0?-sample:sample;if(absval>peak)peak=absval;
  }
  mpfAudioTail.store(t,std::memory_order_release);mpfAudioPeak.store(peak);for(int j=0;j<32;j++)mpfAudioWave[j].store(pcm[j*14],std::memory_order_relaxed);size_t written=0;
  if(i2s_channel_write(mpfTx,pcm,sizeof(pcm),&written,25)!=ESP_OK||written!=sizeof(pcm)){mpfAudioErrors.fetch_add(1);vTaskDelay(pdMS_TO_TICKS(2));}
 }
}
