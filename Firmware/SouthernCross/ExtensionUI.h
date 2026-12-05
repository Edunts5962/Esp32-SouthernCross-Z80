#pragma once
#include "RamBackup.h"
#include "InteractiveDemos.h"
#include "LedLabDemos.h"
#include "AcademyDemos.h"
#include "ScienceDemos.h"

struct ExtensionDemo { const char *name; const char *hint; const uint8_t *code; size_t length; };
static const ExtensionDemo matrixDemos[] = {
    {"MOTIFS", "1-F : motifs / 0: OFF", matrixInteractive, sizeof(matrixInteractive)},
    {"PONG", "4:G 6:D | RAM 3005", ledPong, sizeof(ledPong)},
    {"CHENILLARD", "Point tournant", ledChase, sizeof(ledChase)},
    {"COEUR", "Animation de coeur", ledHeart, sizeof(ledHeart)},
    {"TEXTE SC Z80", "Texte defilant", ledScroll, sizeof(ledScroll)},
    {"BREAKOUT", "4:G 6:D 0:rejouer", ledBreakout, sizeof(ledBreakout)},
    {"TEST 64 LED", "Tout / lignes 1-8", ledTest64, sizeof(ledTest64)},
    {"LABYRINTHE", "2:H 5:B 4:G 6:D 0:R", ledMaze, sizeof(ledMaze)},
    {"GAME OF LIFE", "Conway B3/S23 Z80", ledLife, sizeof(ledLife)}
};
static const ExtensionDemo relayDemos[] = {
    {"CLAVIER", "0-F : relais 1-4", relayInteractive, sizeof(relayInteractive)},
    {"DIRECT", "IN 83h / OUT 81h", ioDirect, sizeof(ioDirect)},
    {"INVERSION", "IN / CPL / OUT", ioInvert, sizeof(ioInvert)},
    {"DECALAGE", "IN / ADD A,A / OUT", ioShift, sizeof(ioShift)},
    {"TEST 8 RELAIS", "R1 a R8 successifs", relayWalk, sizeof(relayWalk)}
};
static const uint8_t dualDemo[] = {
    0x3E, 0x00, 0xD3, 0x82, 0x3E, 0x00, 0xD3, 0x83, 0x3E, 0x80, 0xD3, 0x80,
    0x3E, 0x01, 0xD3, 0x81, 0x3E, 0x80, 0xD3, 0x82, 0x3E, 0x80, 0xD3, 0x83,
    0x3E, 0x00, 0xD3, 0x82, 0x3E, 0x00, 0xD3, 0x83, 0x3E, 0x40, 0xD3, 0x80,
    0x3E, 0x02, 0xD3, 0x81, 0x3E, 0x40, 0xD3, 0x82, 0x3E, 0x40, 0xD3, 0x83,
    0x3E, 0x00, 0xD3, 0x82, 0x3E, 0x00, 0xD3, 0x83, 0x3E, 0x20, 0xD3, 0x80,
    0x3E, 0x04, 0xD3, 0x81, 0x3E, 0x20, 0xD3, 0x82, 0x3E, 0x20, 0xD3, 0x83,
    0x3E, 0x00, 0xD3, 0x82, 0x3E, 0x00, 0xD3, 0x83, 0x3E, 0x10, 0xD3, 0x80,
    0x3E, 0x08, 0xD3, 0x81, 0x3E, 0x10, 0xD3, 0x82, 0x3E, 0x10, 0xD3, 0x83,
    0x3E, 0x00, 0xD3, 0x82, 0x3E, 0x00, 0xD3, 0x83, 0x3E, 0x08, 0xD3, 0x80,
    0x3E, 0x10, 0xD3, 0x81, 0x3E, 0x08, 0xD3, 0x82, 0x3E, 0x08, 0xD3, 0x83,
    0x3E, 0x00, 0xD3, 0x82, 0x3E, 0x00, 0xD3, 0x83, 0x3E, 0x04, 0xD3, 0x80,
    0x3E, 0x20, 0xD3, 0x81, 0x3E, 0x04, 0xD3, 0x82, 0x3E, 0x04, 0xD3, 0x83,
    0x3E, 0x00, 0xD3, 0x82, 0x3E, 0x00, 0xD3, 0x83, 0x3E, 0x02, 0xD3, 0x80,
    0x3E, 0x40, 0xD3, 0x81, 0x3E, 0x02, 0xD3, 0x82, 0x3E, 0x02, 0xD3, 0x83,
    0x3E, 0x00, 0xD3, 0x82, 0x3E, 0x00, 0xD3, 0x83, 0x3E, 0x01, 0xD3, 0x80,
    0x3E, 0x80, 0xD3, 0x81, 0x3E, 0x01, 0xD3, 0x82, 0x3E, 0x01, 0xD3, 0x83,
    0xC3, 0x00, 0x21,
};
static unsigned matrixDemo=0, relayDemo=0;
static bool legacyPicker=false;
static const char *legacyDemoTitle(Page target,unsigned i) {
    static const char *matrixEN[]={"Patterns","Pong","Chaser","Heart","SC Z80 text","Breakout","64 LED test","Maze","Game of Life"};
    static const char *relayEN[]={"Keypad","Direct","Invert","Shift","8 relay test"};
    return target==EXT_MATRIX?(english?matrixEN[i]:matrixDemos[i].name):(english?relayEN[i]:relayDemos[i].name);
}
static unsigned legacyDemoCount(Page target){return target==EXT_MATRIX?9u:5u;}
static void selectLegacyPreview(unsigned i) {
    if(i>=legacyDemoCount(page))return;
    if(i!=(page==EXT_MATRIX?matrixDemo:relayDemo)) {
        // Preview selection is not a load, stop or program invalidation.
        extensionLoadArmed=HOME;
        if(page==EXT_MATRIX)matrixDemo=i;else relayDemo=i;
    }
    legacyPicker=false;dirty=true;
}
static void drawLegacyPicker(const View &v) {
    header(tr("CHOISIR UNE DEMO","CHOOSE A DEMO"),v);
    const unsigned count=legacyDemoCount(page);
    for(unsigned i=0;i<count;++i){
        const int x=5+(i%2)*155,y=30+(i/2)*34;
        const bool current=i==(page==EXT_MATRIX?matrixDemo:relayDemo);
        const auto &demo=page==EXT_MATRIX?matrixDemos[i]:relayDemos[i];
        lcd.fillRoundRect(x,y,150,31,3,current?green:panelColor);
        char hint[26];fitCaption(interfaceCaption(demo.hint,english),24,hint,sizeof(hint));
        label(x+75,y+9,legacyDemoTitle(page,i),1,white);
        label(x+75,y+22,hint,1,current?white:muted);
    }
    button(5,207,310,30,tr("Retour sans charger","Back without loading"));
}
static const uint8_t *legacyLoadedCode=nullptr;
static uint32_t legacyLoadedGeneration=0;
static unsigned legacyActiveIndex(Page target) {
    if(workshopLoaded && demoPage==target && legacyLoadedGeneration==machineResetGeneration){
        const auto *list=target==EXT_MATRIX?matrixDemos:relayDemos;
        for(unsigned i=0;i<legacyDemoCount(target);++i)if(legacyLoadedCode==list[i].code)return i;
    }
    return target==EXT_MATRIX?matrixDemo:relayDemo;
}

static bool pendingDual=false;
static bool smartEnsure(Page target, bool dual, int x, int y, bool originalAcia=false, bool rtcClock=false);
static void openSmartProfile(Page target);
static bool smartProfileOpen=false;
static Page personalOutputPage=HOME;
static uint32_t personalOutputRevision=0;
static bool personalOutputReady(Page target){
    return personalOutputPage==target && personalOutputRevision==debugRevision && workshopLoaded && debugSize;
}
static bool runLoadedOutput(Page target);
static bool smartExecuting=false;
static uint8_t smartPreferred=1;
static void drawSmartProfile(const View &v);
static void handleSmartProfile(int x,int y);
static bool legacyCompatible(bool dual=false) {
    return machine.hw.legacyIOEnabled && !machine.hw.aciaEnabled && machine.hw.dualMatrix==dual;
}
static const ExtensionDemo &selectedLegacyDemo(Page target) {
    return target==EXT_MATRIX?matrixDemos[matrixDemo]:relayDemos[relayDemo];
}
// Only a currently identified, loaded program may be called a prepared demo.
// A RAM restore can invalidate workshopLoaded without a CPU reset.
static bool extensionProgramReady(Page target) {
    return workshopLoaded && demoGeneration==machineResetGeneration && demoPage==target &&
        debugSize && debugSize==demoLength && debugStart==demoAddress;
}
static bool legacySelectionReady(Page target) {
    const bool dual=target==EXT_MATRIX && machine.hw.dualMatrix;
    const auto &d=selectedLegacyDemo(target);
    return extensionProgramReady(target) &&
        legacyLoadedGeneration==machineResetGeneration &&
        (legacyLoadedCode==(dual?dualDemo:d.code) || !legacyLoadedCode);
}
static uint32_t pulseStart[8]{};
// UI-owned pending mask: no CPU mutex needed until a pulse expires.
static uint8_t pulsePending=0;
static void serviceInputPulses() {
    const uint32_t now=millis();
    if(!pulsePending)return;
    uint8_t expired=0;
    for(unsigned i=0;i<8;++i)
        if((pulsePending&(1u<<i)) && now-pulseStart[i]>=200)expired|=uint8_t(1u<<i);
    if(!expired)return;
    takeCPU();machine.hw.inputPulses &= uint8_t(~expired);giveCPU();
    pulsePending &= uint8_t(~expired);
}
static void inputAction(unsigned i,bool pulse) {
    if(i>=8)return;
    takeCPU();
    if(machine.hw.legacyIOEnabled && !machine.hw.aciaEnabled && !machine.hw.dualMatrix) {
        if(pulse) { machine.hw.inputPulses |= (1u<<i); pulsePending|=uint8_t(1u<<i); pulseStart[i]=millis(); }
        else machine.hw.inputSwitches ^= (1u<<i);
    }
    giveCPU();
}
static void formatIO(char *out,size_t size,const char *prefix,uint8_t v) {
    char bits[9];
    for(int i=0;i<8;++i)bits[i]=(v&(128>>i))?'1':'0';
    bits[8]=0;
    snprintf(out,size,"%s %02X %s",prefix,v,bits);
}
static void drawRetroRelay(unsigned i,bool on) {
    int x=7+(i%4)*38,y=48+(i/4)*47;
    lcd.fillRect(x,y,35,42,boardGreen);
    lcd.fillRoundRect(x+2,y+2,31,31,2,rgb(48,48,42));
    lcd.drawLine(x+4,y+3,x+30,y+3,rgb(125,120,105));
    char tag[5]; snprintf(tag,sizeof(tag),"R%u",i+1);
    label(x+17,y+10,tag,1,white);
    label(x+17,y+22,"12V",1,muted);
    lcd.fillCircle(x+7,y+37,3,on?0xFA49:0x4822);
    label(x+21,y+37,on?"ON":"OFF",1,white);
}
static void drawInputSwitch(unsigned i,bool on) {
    int x=164+(i%4)*39,y=46+(i/4)*31;
    char text[8]; snprintf(text,sizeof(text),"E%u:%u",i+1,on?1:0);
    button(x,y,36,28,text,on?green:panelColor);
}
static void drawInputPulse(unsigned i,bool on) {
    char text[8]; snprintf(text,sizeof(text),"BP%u",i+1);
    button(164+(i%4)*39,108+(i/4)*31,36,28,text,on?green:panelColor);
}
static void demoControls(const ExtensionDemo &d, bool compatible) {
    const bool loaded=legacySelectionReady(page);
    button(163,157,94,30,personalOutputReady(page)?tr("CHARGE DEMO","LOAD DEMO"):compatible?tr("CHARGER","LOAD"):tr("CONFIG+LOAD","SETUP+LOAD"),green);
    button(260,157,56,30,tr("SUIV.","NEXT"));
    char title[40];snprintf(title,sizeof(title),"%s >",legacyDemoTitle(page,page==EXT_MATRIX?matrixDemo:relayDemo));
    button(7,173,150,22,title,loaded?green:panelColor);
    // The title opens the full catalog. Keep the status line below it.
    (void)d;
}
static char extensionNotice[64]="Choisir un module";
static bool loadInteractive(const uint8_t *bytes, size_t length, bool rtc=false,const char *name="Extension demo") {
    if(guideActive) return false;
    takeCPU();
    bool allowed = rtc ? (machine.hw.watch.enabled && selectedROM==5 && (machine.hw.aciaEnabled || memcmp(machine.hw.rom,flashMonitors[5],8192)==0)) : (machine.hw.legacyIOEnabled && !machine.hw.aciaEnabled);
    allowed=allowed && length<=0x1700;
    if (allowed) {
        resetMachine();
        running=false;
        memcpy(machine.hw.ram+0x100,bytes,length);
        pongGame=(bytes==ledPong);
        breakoutGame=(bytes==ledBreakout);
        machine.cpu.pc=0x2100; machine.cpu.sp=userStack();
        labEntry=labAsmPC=labDisAddress=0x2100;labAsmPreview=false;
        legacyLoadedCode=bytes;legacyLoadedGeneration=machineResetGeneration;
        fileAddress=0x2100; fileLength=length; workshopLoaded=true;identifyProgram(name,0x2100,length);
    }
    giveCPU();
    if (allowed) { captureDemo(bytes,length); memoryAddress=0x2100; resetSerialSession(); }
    snprintf(extensionNotice,sizeof(extensionNotice),"%s",allowed?tr("Charge 2100h : RUN / DEBUG","Loaded 2100h: RUN / DEBUG"):rtc?tr("Activer RTC + ROM 1.8","Enable RTC + ROM 1.8"):tr("Choisir Classic Plus","Select Classic Plus"));
    dirty=true;
    return allowed;
}
// Start only the selected legacy demo, never a stale program or the monitor.
static void runLegacySelection() {
    extensionRunCurrent(page);
}
// Guard dedicated extension RUN against executing an unrelated ROM/program.
static bool preparedExtensionReady(Page target) { // CPU mutex held
    bool ready=extensionProgramReady(target);
    if(target==EXT_MATRIX || target==EXT_RELAYS)
        ready=legacySelectionReady(target) && legacyCompatible(target==EXT_MATRIX && machine.hw.dualMatrix);
    if(target==EXT_RTC)ready=ready && machine.hw.watch.enabled && selectedROM==5;
    if(target>=EXT_APU && target<=EXT_LCD){
        const unsigned n=target-EXT_APU;
        // The comparison experiment deliberately runs with SRAM absent.
        ready=ready && ((machine.hw.aciaEnabled && (machine.hw.science.enabled&(1u<<n))) || (target==EXT_MEM && !strcmp(debugName,memDebugNames[1])));
    }
    if(target>=EXT_CF && target<=EXT_BUS){
        const unsigned n=target-EXT_CF;
        ready=ready && machine.hw.aciaEnabled && (machine.hw.advanced.enabled&(1u<<n));
        if(n==0)ready=ready && !machine.hw.neoMode && machine.hw.advanced.diskMounted;
        if(n==1)ready=ready && machine.hw.advanced.cartMounted;
    }
    return ready;
}
static bool runPreparedExtension(Page target) {
    takeCPU();
    if(running){toggleRun();giveCPU();dirty=true;return true;}
    const bool ready=preparedExtensionReady(target);
    if(ready){
        if(machine.cpu.halted){machine.cpu.pc=debugStart;machine.cpu.sp=userStack();machine.cpu.halted=false;}
        toggleRun();
    }
    giveCPU();dirty=true;return ready;
}
// Browser actions must never apply to a different demo, even on the same page.
static bool demoCommandCurrent(Page target, uint32_t revision) {
    return target==page && revision==debugRevision && preparedExtensionReady(target);
}
static bool executeDemoCommand(Page target,uint32_t revision,const char *action) {
    takeCPU();
    if(!demoCommandCurrent(target,revision)){giveCPU();return false;}
    if(!strcmp(action,"run")) {
        if(!running){
            if(machine.cpu.halted){machine.cpu.pc=debugStart;machine.cpu.sp=userStack();machine.cpu.halted=false;}
            toggleRun();
        }
    } else if(!strcmp(action,"stop") || !strcmp(action,"step") || !strcmp(action,"restart")) {
        if(running)toggleRun();
        if(!strcmp(action,"step") && !machine.cpu.halted)machine.step();
        if(!strcmp(action,"restart")) {
            machine.cpu.pc=debugStart;machine.cpu.sp=userStack();machine.cpu.halted=false;
            machine.cpu.iff1=machine.cpu.iff2=false;machine.cpu.iff_delay=0;
            machine.cpu.int_pending=machine.cpu.nmi_pending=false;
        }
    } else {giveCPU();return false;}
    giveCPU();dirty=true;return true;
}
static void extensionKeys() {
    for(int k=0;k<16;++k) button(164+(k%4)*39,46+(k/4)*31,36,28,keyName(k),keyGreen,2,TFT_BLACK);
}
static bool extensionKeyTap(int x,int y) {
    if(x<164 || x>=320 || y<30 || y>=154 || (x-164)%39>=36 || (y-30)%31>=28) return false;
    if(pendingKey<0) pendingKey=((y-30)/31)*4+(x-164)/39;
    return true;
}
void startGuide(int n,bool automatic);


static bool relaySound=true;
static uint32_t wallClockAt=0;
static void serviceWallClock() {
    uint32_t now=millis(), elapsed=now-wallClockAt;
    if(elapsed<10)return;
    wallClockAt=now;
    takeCPU();machine.hw.watch.tickWall(elapsed);giveCPU();
}
static bool setWallClock(unsigned year,unsigned month,unsigned day,unsigned hour,unsigned minute,unsigned second) {
    takeCPU();
    bool ok=machine.hw.watch.setDate(year,month,day,hour,minute,second);
    if(ok){machine.hw.watch.wallClock=true;wallClockAt=millis();}
    giveCPU();
    if(ok)dirty=true;
    return ok;
}
static void serviceRelayClick() {
    static uint32_t last=0, lastCheck=0;
    const uint32_t now=millis();
    if(now-lastCheck<5)return;
    lastCheck=now;
    takeCPU();uint32_t n=machine.hw.relayTransitions;giveCPU();
    if(n!=last && relaySound && audioOK && mpfAudioOn.load())scRelayClickPending.store(true);
    last=n;
}
static void loadPeripheralPrefs() {
    wallClockAt=millis();
}
static bool restoreArmed=false;
static Page profileReturn = EXT_HUB;
static bool autoBackup=false;
static uint32_t lastBackupCheck=0, savedCRC=0;
static bool savedCRCValid=false;
static RamBackup backupBuffer; // avoid 8 KiB on the loop task stack

static void selectProfile(unsigned profile, bool stopAfter) {
    bool enabled=profile==2;
    takeCPU();
    if(machine.hw.advanced.diskDirty || machine.hw.advanced.transfer){
        giveCPU();snprintf(extensionNotice,sizeof(extensionNotice),"%s",tr("Sauver CF / terminer transfert","Save CF / finish transfer"));dirty=true;return;
    }
    const int baseROM=enabled?5:lastClassicROM;
    memcpy(machine.hw.rom,flashMonitors[baseROM],8192);
    machine.hw.aciaEnabled=enabled;
    machine.hw.neoMode=false;
    machine.hw.dualMatrix=false;
    machine.hw.science.enabled=0;
    machine.hw.advanced.uninstallAll();
    machine.hw.legacyIOEnabled=profile==1;
    if(profile==0)machine.hw.watch.enabled=false;
    if(enabled)patchAciaROM(machine.hw.rom);
    selectedROM=baseROM;romVersion=enabled?"1.8-ACIA":knownMonitors[baseROM].version;romOrigin="FLASH";
    resetMachine();if(stopAfter)running=false;romMapped=true;
    giveCPU();
    resetSerialSession();saveChoice("neo",0);
    snprintf(extensionNotice,sizeof(extensionNotice),"%s",enabled?"Extended : ACIA, matrice/relais isoles":profile==1?"Classic Plus : serie originale + IO":"Classic : carte seule, serie originale");
    restoreArmed=false;dirty=true;
}
static void saveBatteryRAM() {
    takeCPU();
    bool stopped=!running;
    if(stopped)backupBuffer.copyRAM(machine.hw.ram);
    giveCPU();
    if(!stopped){snprintf(extensionNotice,sizeof(extensionNotice),"STOP CPU avant sauvegarde");dirty=true;return;}
    backupBuffer.seal(); // CRC is computed outside the CPU lock.
    Preferences prefs;
    bool ok=prefs.begin("sc-nvram",false);
    if(ok){ok=prefs.putBytes("snapshot",&backupBuffer,sizeof(backupBuffer))==sizeof(backupBuffer);prefs.end();}
    if(ok){savedCRC=backupBuffer.crc;savedCRCValid=true;}
    snprintf(extensionNotice,sizeof(extensionNotice),"%s",ok?"RAM 8 Kio sauvegardee en Flash":"Echec sauvegarde NVS");dirty=true;
}
static void loadAutoBackup() {
    Preferences prefs; uint8_t flag=0;
    if(prefs.begin("sc-nvram",true)){
        prefs.getBytes("auto",&flag,1);autoBackup=flag==1;
        if(autoBackup && prefs.getBytes("snapshot",&backupBuffer,sizeof(backupBuffer))==sizeof(backupBuffer)&&backupBuffer.valid()){
            memcpy(machine.hw.ram,backupBuffer.ram,sizeof(backupBuffer.ram));savedCRC=backupBuffer.crc;savedCRCValid=true;
        }
        prefs.end();
    }
}
static void serviceAutoBackup() {
    if(!autoBackup || guideActive || academyActive || millis()-lastBackupCheck<30000) return;
    lastBackupCheck=millis();
    takeCPU();bool stopped=!running; if(stopped)backupBuffer.copyRAM(machine.hw.ram);giveCPU();
    if(!stopped)return;
    backupBuffer.seal();
    if(savedCRCValid && savedCRC==backupBuffer.crc)return;
    Preferences prefs;
    if(prefs.begin("sc-nvram",false)){
        if(prefs.putBytes("snapshot",&backupBuffer,sizeof(backupBuffer))==sizeof(backupBuffer)){savedCRC=backupBuffer.crc;savedCRCValid=true;}
        prefs.end();
    }
}
static void restoreBatteryRAM() {
    if(!restoreArmed){restoreArmed=true;snprintf(extensionNotice,sizeof(extensionNotice),"RESTORE encore : remplace 8 Kio");dirty=true;return;}
    restoreArmed=false;
    Preferences prefs;
    bool ok=prefs.begin("sc-nvram",true);
    if(ok){ok=prefs.getBytesLength("snapshot")==sizeof(backupBuffer)&&prefs.getBytes("snapshot",&backupBuffer,sizeof(backupBuffer))==sizeof(backupBuffer)&&backupBuffer.valid();prefs.end();}
    if(!ok){snprintf(extensionNotice,sizeof(extensionNotice),"Sauvegarde absente / CRC invalide");dirty=true;return;}
    takeCPU();
    bool stopped=!running;
    if(stopped){memcpy(machine.hw.ram,backupBuffer.ram,sizeof(backupBuffer.ram));machine.hw.watch.resetBus();clearBreakpoints();temporaryBreak=-1;workshopLoaded=false;loadedProgram=-1;machine.trace.clear();labAsmPreview=false;}
    giveCPU();
    snprintf(extensionNotice,sizeof(extensionNotice),"%s",stopped?"RAM restauree ; RESET recommande":"STOP CPU avant restauration");dirty=true;
}
static constexpr const char *modernCards[]={"SC-APU","SC-MEM","SC-ALED","SC-LATCH-LCD","SC-CF","SC-GBCART","SC-DEBUG","SC-CPU","SC-BP"};
static unsigned catalogPage=0;
// Compact replica of the motherboard's seven-segment digits, fed by OUT 84/85.
static void breakoutDigit(int index,uint8_t bits) {
    const int x=index==0?171:index==1?248:281, y=48;
    historicalDigit(x,y,29,25,bits);
}
static void breakoutControls(const View &v) {
    breakoutDigit(0,v.breakoutActive?v.digits[0]:0);
    breakoutDigit(1,v.breakoutActive?v.digits[4]:0);
    breakoutDigit(2,v.breakoutActive?v.digits[5]:0);
    leftText(171,75,tr("VIES        SCORE","LIVES       SCORE"),muted);
    button(164,90,73,34,"4  <",keyGreen,2,TFT_BLACK);
    button(243,90,73,34,"6  >",keyGreen,2,TFT_BLACK);
    button(164,130,152,34,"0 : REJOUER",panelColor);
}
static void matrixGameStatus(const View &v) {
    char line[32];
    if(matrixDemo==1 && legacyActiveIndex(EXT_MATRIX)==1 && v.pongActive) {
        snprintf(line,sizeof(line),"PONG - SCORE %u",v.pongScore);
    } else if(matrixDemo==5 && legacyActiveIndex(EXT_MATRIX)==5 && v.breakoutActive) {
        if(v.breakoutState==1) snprintf(line,sizeof(line),tr("GAGNE %u/16","WON %u/16"),v.pongScore);
        else if(v.breakoutState==2) snprintf(line,sizeof(line),tr("PERDU %u/16","LOST %u/16"),v.pongScore);
        else snprintf(line,sizeof(line),tr("BRK %u/16 VIES %u","BRK %u/16 LIVES %u"),v.pongScore,v.breakoutLives);
    } else {
        snprintf(line,sizeof(line),"%s: %s >",tr("Choix","Select"),legacyDemoTitle(EXT_MATRIX,matrixDemo));
    }
    button(5,175,310,21,line,extensionProgramReady(page)?green:panelColor);
}
static void drawExtensionHub(const View &v) {
    header("EXTENSIONS ORIGINALES",v);
    button(5,25,310,23,v.acia?"PROFIL EXTENDED":v.legacyIO?"PROFIL CLASSIC PLUS":"PROFIL CLASSIC",green);
    const char *names[]={"SC4","SC3 / SC21","SC8","SC7","SC-6850","CRAIG JONES"};
    const char *subs[]={"Matrice LED","8 relais","RTC Dallas","RAM Dallas","Serie (recent)","Autres cartes"};
    for(int i=0;i<6;++i) cardTile(5+(i%3)*105,51+(i/3)*73,names[i],subs[i],i);
    leftText(7,198,tr("Fiche / test : ouvrir carte puis titre","Open card, tap title for test"),muted);
    homeBar("PROFILS","SOURCES","CLAVIER");
}
static void handleExtensionTap(int x,int y) {
    if(y>=207){if(x>=80&&x<160)openHardwareSetup();else go(x<80?HOME:x<240?SOURCES:KEYBOARD);return;}
    if(y>=25&&y<48){openHardwareSetup();return;}
    if(x>=5&&x<315&&y>=51&&y<194&&(x-5)%105<100&&(y-51)%73<70)
        go(static_cast<Page>(EXT_MATRIX+((y-51)/73)*3+(x-5)/105));
}
static void drawExtensionDetail(const View &v) {
    if(legacyPicker&&(page==EXT_MATRIX||page==EXT_RELAYS)){drawLegacyPicker(v);return;}
    char line[64];
    if(page==PROFILE_SELECT){
        if(smartProfileOpen){drawSmartProfile(v);return;}
        if(profileReturn==PROGRAMS){
            header(tr("CONFIGURATION RELAIS","RELAY CONFIGURATION"),v);
            leftText(7,28,programTitle(programIndex),yellow);
            leftText(7,46,tr("Classic Plus requis pour les relais.","Classic Plus required for relays."));
            leftText(7,61,tr("ACIA / double matrice incompatibles.","ACIA / dual matrix incompatible."),muted);
            button(5,82,310,34,tr("Activer Classic Plus + charger","Enable Classic Plus + load"),green);
            leftText(7,124,tr("RESET CPU, changement ROM / cartes.","CPU RESET, ROM / cards may change."),yellow);
            leftText(7,139,tr("Le code a 2100h sera remplace.","Code at 2100h will be replaced."),yellow);
            leftText(7,157,tr("Le programme sera arrete dans DEBUG.","Program will be stopped in DEBUG."));
            button(5,207,310,29,tr("Annuler : retour exemple","Cancel: back to example"));
            return;
        }
        header("PROFILS MATERIELS",v);
        button(5,30,310,34,"CLASSIC - ROM",!v.acia&&!v.legacyIO?green:panelColor);
        leftText(7,67,tr("Serie originale; carte seule","Original serial; base board"),muted);
        button(5,82,310,34,"CLASSIC PLUS - ROM",v.legacyIO?green:panelColor);
        leftText(7,119,profileReturn!=EXT_HUB?tr("Confirmer : charger la demo choisie","Confirm: load selected demo"):tr("Matrice / relais; RTC optionnelle","Matrix / relays; optional RTC"),muted);
        button(5,134,310,34,"EXTENDED - ROM 1.8 ACIA",v.acia&&!machine.hw.neoMode?green:panelColor);
        leftText(7,171,tr("80/81h ACIA; matrice/relais isoles","80/81h ACIA; matrix/relays isolated"),muted);
        button(5,178,310,24,"SCNEO 1.0 - 4E/4F IRQ",machine.hw.neoMode?green:panelColor);
        homeBar("RACK","TERMINAL","CLAVIER");return;
    }
    if(page==EXT_CATALOG){
        header(catalogPage?"CARTES / EPROM EXTERNE":"CARTES CRAIG JONES",v);
        const char *subs[]={"Calcul","Memoire","LED RGB","LCD","CompactFlash","Cartouche","Debug","CPU","Rack"};
        unsigned start=catalogPage?4:0, count=catalogPage?5:4;
        for(unsigned j=0;j<count;++j) cardTile(5+(j%3)*105,35+(j/3)*78,modernCards[start+j],subs[start+j],6+start+j);
        if(catalogPage)cardTile(215,113,"SC5 / SC6","EPROM externe",-1);
        leftText(7,195,"Titre : fiche et test | point = dessin",yellow);
        homeBar("RACK","PREC.","SUIV.");return;
    }
    if(page==EXT_MATRIX && v.dualMatrix){
        header("DOUBLE SC4 16x8",v);
        for(int r=0;r<8;++r) for(int c=0;c<16;++c) lcd.fillCircle(17+c*19,52+r*15,5,matrixInk((c<8?v.matrix[r]:v.matrix2[r])&(128>>(c%8))));
        label(160,185,tr("Double SC4 : test 16x8","Dual SC4: 16x8 test"),1,muted);
        homeBar("RACK",v.run&&legacySelectionReady(page)?"STOP":"RUN","CLAVIER");return;
    }
    if(page==EXT_MATRIX){
        header("MATRICE LED 8x8",v);
        for(int r=0;r<8;++r)for(int c=0;c<8;++c)lcd.fillCircle(17+c*18,50+r*16,6,(v.matrix[r]&(128>>c))?matrixInk(true):matrixInk(false));
        if(legacyActiveIndex(EXT_MATRIX)==5)breakoutControls(v);else extensionKeys();
        matrixGameStatus(v);
    } else if(page==EXT_RELAYS){
        header("SC3 / IO LAB",v);
        if(v.dualMatrix){leftText(7,190,tr("Double SC4 actif : choisir profil IO","Dual SC4 active: select I/O profile"),yellow);}
        for(unsigned i=0;i<8;++i)drawRetroRelay(i,(v.relays>>i)&1);
        formatIO(line,sizeof(line),"OUT81",v.relays);leftText(7,149,line,yellow);
        formatIO(line,sizeof(line),"IN 83",v.inputs);leftText(7,162,line,yellow);
        if(legacyActiveIndex(EXT_RELAYS)==0)extensionKeys();
        else for(unsigned i=0;i<8;++i) { drawInputSwitch(i,(v.inputSwitches>>i)&1); drawInputPulse(i,(v.inputPulses>>i)&1); }
        button(5,175,310,21,legacyDemoTitle(page,relayDemo),panelColor);
    } else if(page==EXT_RTC){
        header("RTC DS1216B",v);
        snprintf(line,sizeof(line),"%02X:%02X:%02X  %02X/%02X/20%02X",v.rtcRegs[3],v.rtcRegs[2],v.rtcRegs[1],v.rtcRegs[5],v.rtcRegs[6],v.rtcRegs[7]);label(160,49,line,2,yellow);
        button(5,70,310,21,machine.hw.watch.wallClock?"TEMPS REEL (SOUS TENSION)":"TEMPS CPU (VIRTUEL)",blue);
        button(5,96,151,35,v.rtc?"DESACTIVER":"ACTIVER",v.rtc?green:panelColor);
        button(164,96,151,35,"CLAVIER Fn F");
        leftText(7,140,tr("Support horloge sous la SRAM","Clock socket under the SRAM"),muted);
        leftText(7,153,tr("Fn F / demo ROM 1.8","Fn F / ROM 1.8 demo"),muted);
    } else if(page==EXT_BACKUP){
        header("RAM DS1213B",v);
        leftText(7,40,tr("SRAM 6264 : 8192 octets (2000-3FFF)","6264 SRAM: 8192 bytes (2000-3FFF)"));
        leftText(7,57,tr("NVS + CRC32; auto optionnelle","NVS + CRC32; optional automatic save"));
        button(5,150,310,30,autoBackup?"AUTO ON (STOP, 30s)":"AUTO OFF",autoBackup?green:panelColor);
        leftText(7,74,tr("STOP obligatoire; pas de snapshot CPU","STOP required; no CPU snapshot"),muted);
        button(5,100,151,42,"SAUVER RAM");
        button(164,100,151,42,restoreArmed?"CONFIRMER":"RESTAURER",restoreArmed?yellow:panelColor,1,restoreArmed?TFT_BLACK:white);
    } else if(page==EXT_ACIA){
        header("SC-6850 / ACIA",v);
        leftText(7,42,machine.hw.neoMode?"SCNEO 1.0 : MC6850 + IRQ":v.acia?"ACTIF : ROM derivee 1.8-ACIA":"NON INSTALLE : choisir Extended",yellow);
        snprintf(line,sizeof(line),"%02Xh : CR %02X  SR %02X",machine.hw.neoMode?0x4e:0x80,v.aciaControl,v.aciaStatus);leftText(7,53,line);
        snprintf(line,sizeof(line),"%02Xh : RX %lu  TX %lu",machine.hw.neoMode?0x4f:0x81,(unsigned long)v.aciaRx,(unsigned long)v.aciaTx);leftText(7,70,line);
        leftText(7,89,machine.hw.neoMode?tr("IRQ IM1 active; transport octet","IM1 IRQ enabled; byte transport"):"Modele octet; IRQ non cablee au Z80",muted);
        button(5,110,151,40,"PROFILS");button(164,110,151,40,"TERMINAL",green);
    }
    if(page!=EXT_MATRIX && page!=EXT_RELAYS)leftText(7,196,extensionNotice,muted);
}
static void handleExtensionDetailTap(int x,int y) {
    if(page==PROFILE_SELECT && smartProfileOpen){handleSmartProfile(x,y);return;}
    if(legacyPicker&&(page==EXT_MATRIX||page==EXT_RELAYS)){
        if(y>=207){legacyPicker=false;dirty=true;return;}
        if(x>=5&&x<315&&y>=30&&y<200&&((y-30)%34)<31&&((x-5)%155)<150)
            selectLegacyPreview(unsigned((y-30)/34*2+(x-5)/155));
        return;
    }
    if((page==EXT_RELAYS||(page==EXT_MATRIX&&!machine.hw.dualMatrix))&&x>=7&&x<157&&y>=173&&y<195){legacyPicker=true;dirty=true;return;}
    if(page==PROFILE_SELECT && profileReturn==PROGRAMS){
        if(y>=207){go(PROGRAMS);openProgramDetail(programIndex);}
        else if(y>=82&&y<116){selectProfile(1,true);go(PROGRAMS);loadAddition();}
        return;
    }
    if(!(page==EXT_BACKUP && y>=100&&y<142&&x>=160))restoreArmed=false;
    if(y>=207){
        if(x<80){profileReturn=EXT_HUB;pendingDual=false;go(HOME);return;}
        if(x<160){profileReturn=EXT_HUB;pendingDual=false;go(EXT_HUB);return;}
        if(page==PROFILE_SELECT){profileReturn=EXT_HUB;pendingDual=false;go(x<240?SERIAL_MONITOR:KEYBOARD);return;}
        if(page==EXT_CATALOG){catalogPage=1-catalogPage;dirty=true;return;}
        if(x<240){
            if(page==EXT_MATRIX || page==EXT_RELAYS)runLegacySelection();
            else if(page==EXT_RTC){if(!runPreparedExtension(page))snprintf(extensionNotice,sizeof(extensionNotice),"%s",tr("Charger la demo horloge","Load clock demo"));}
            else {takeCPU();toggleRun();giveCPU();dirty=true;}
        }else go(KEYBOARD);return;
    }
    if(page==EXT_CATALOG && x>=5 && x<315 && y>=35 && y<183 && (x-5)%105<100 && (y-35)%78<70) {
        unsigned i=((y-35)/78)*3+(x-5)/105;
        if(catalogPage && i==5)go(EXT_EPROM);
        else if(i<(catalogPage?5u:4u))go(static_cast<Page>((catalogPage?EXT_CF:EXT_APU)+i));
        return;
    }
    if (page == PROFILE_SELECT) {
        if (y >= 30 && y < 64) {profileReturn=EXT_HUB;pendingDual=false;selectProfile(0);}
        else if (y >= 82 && y < 116) {
            selectProfile(1,profileReturn!=EXT_HUB);
            if (profileReturn != EXT_HUB) {
                const Page destination = profileReturn;
                const bool wantDual=pendingDual;
                profileReturn = EXT_HUB;
                go(destination);
                if(wantDual && destination==EXT_MATRIX){
                    takeCPU();machine.hw.dualMatrix=true;giveCPU();
                    loadInteractive(dualDemo,sizeof(dualDemo),false,"SC4 : double matrix");
                } else {
                    const auto &d=selectedLegacyDemo(destination);
                    loadInteractive(d.code,d.length,false,d.name);
                }
                pendingDual=false;
            }
        } else if (y >= 134 && y < 168) {profileReturn=EXT_HUB;pendingDual=false;selectProfile(2);}
        else if(y>=178 && y<202){profileReturn=EXT_HUB;pendingDual=false;go(ROMS);}
        return;
    }
    if(page==EXT_MATRIX || page==EXT_RELAYS){
        if(page==EXT_MATRIX && machine.hw.dualMatrix && y>=157 && y<187){
            if(x<160){smartEnsure(EXT_MATRIX,false,-1,-1);}
            else if(smartEnsure(EXT_MATRIX,true,200,172))loadInteractive(dualDemo,sizeof(dualDemo),false,"SC4 : double matrix");
            return;
        }
        if(page==EXT_MATRIX && x<160 && y>=154 && y<172){
            if(x<94)cycleMatrixColor();
            else smartEnsure(EXT_MATRIX,true,-1,-1);
            return;
        }
        if(page==EXT_MATRIX && legacyActiveIndex(EXT_MATRIX)==5 && x>=164 && x<316 && y>=30 && y<154){
            if(pendingKey<0){
                if(y>=74 && y<108)pendingKey=x<240?4:6;
                else if(y>=114 && y<148)pendingKey=0;
            }
            return;
        }
        if(page==EXT_MATRIX || legacyActiveIndex(EXT_RELAYS)==0) {
            if(extensionKeyTap(x,y))return;
        } else if(x>=164 && x<320 && (x-164)%39<36 && y>=30 && y<154 && (y-30)%31<28) {
            unsigned row=(y-30)/31;
            inputAction((row%2)*4+(x-164)/39,row>=2);
            return;
        }
        if(x>=260 && y>=157 && y<187) {
            selectLegacyPreview(((page==EXT_MATRIX?matrixDemo:relayDemo)+1)%legacyDemoCount(page));
            snprintf(extensionNotice,sizeof(extensionNotice),"%s",tr("Selection : CHARGER ou RUN","Selected: LOAD or RUN"));
            dirty=true;
        } else if(x>=163 && x<257 && y>=157 && y<187) {
            if (!smartEnsure(page,false,200,172)) return;
            const auto &d=page==EXT_MATRIX?matrixDemos[matrixDemo]:relayDemos[relayDemo];
            loadInteractive(d.code,d.length,false,d.name);
        }
        return;
    }
    if(page==EXT_RTC && y>=70 && y<91){
        takeCPU();machine.hw.watch.wallClock=!machine.hw.watch.wallClock;wallClockAt=millis();giveCPU();dirty=true;return;
    }
    if(page==EXT_RTC && y>=140 && y<178){if(smartEnsure(EXT_RTC,false,160,159,false,true))loadInteractive(clockInteractive,sizeof(clockInteractive),true,"RTC : clock");return;}
    if(page==EXT_RTC && y>=96&&y<131){
        if(x>=160){go(KEYBOARD);return;}
        if(!machine.hw.watch.enabled && !(machine.hw.legacyIOEnabled||machine.hw.aciaEnabled)){
            smartEnsure(EXT_RTC,false,-1,-1);return;
        }
        takeCPU();bool allowed=machine.hw.legacyIOEnabled||machine.hw.aciaEnabled;
        if(allowed){if(running)toggleRun();machine.hw.watch.enabled=!machine.hw.watch.enabled;machine.hw.watch.resetBus();if(demoPage==page)demoPage=HOME;}
        giveCPU();snprintf(extensionNotice,sizeof(extensionNotice),"%s",allowed?"RTC : configuration modifiee":"Choisir Classic Plus ou Extended");dirty=true;
    }
    if(page==EXT_BACKUP && y>=150&&y<180){
        uint8_t flag=!autoBackup; Preferences prefs;
        if(prefs.begin("sc-nvram",false)){if(prefs.putBytes("auto",&flag,1)==1)autoBackup=flag; prefs.end();}dirty=true;return;
    }
    if(page==EXT_BACKUP && y>=100&&y<142){if(x<160)saveBatteryRAM();else restoreBatteryRAM();}
    if(page==EXT_ACIA && y>=110&&y<150){if(x<160)openSmartProfile(page);else if(smartEnsure(page,false,240,130))go(SERIAL_MONITOR);}
}
