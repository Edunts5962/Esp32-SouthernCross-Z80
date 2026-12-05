#pragma once
// One shared prerequisite resolver for TFT, browser coordinate actions and workshops.
// This models the emulator's profiles, not a new historical wiring specification.
struct SmartExtensionRequest {
    Page target=EXT_HUB, destination=EXT_HUB;
    bool dual=false, originalAcia=false, rtcClock=false;
    int x=-1, y=-1;
    unsigned selected=0;
    bool general=false, runLoaded=false;
    uint32_t programRevision=0;
};
static SmartExtensionRequest smartRequest;
static uint32_t smartRevision=0;
static char smartNotice[80]="";
static const char *smartProfileName(unsigned p) {
    static const char *names[]={"Classic","Classic Plus","Extended","SCNEO 1.0"};
    return names[p<4?p:0];
}
static unsigned currentExtensionProfile() {
    const auto &h=machine.hw;
    return h.neoMode?3:h.aciaEnabled?2:h.legacyIOEnabled?1:0;
}
static bool smartProfileCompatible(const SmartExtensionRequest &q,unsigned p) {
    if(p>=4)return false;
    if(q.target==EXT_MATRIX || q.target==EXT_RELAYS)return p==1;
    if(q.target==EXT_RTC)return p==1 || p==2 || (!q.rtcClock && p==3);
    if(q.target==EXT_ACIA)return p==2 || (!q.originalAcia && p==3);
    if(q.target==EXT_CF)return p==2; // 4E/4F conflict with SCNEO ACIA
    if((q.target>=EXT_APU && q.target<=EXT_LCD) || q.target==EXT_CART || q.target==EXT_BUS)return p==2 || p==3;
    return true; // CPU, backup, backplane and external EPROM need no specific profile
}
static unsigned smartRecommended(const SmartExtensionRequest &q) {
    const unsigned current=currentExtensionProfile();
    if(q.general && smartPreferred<4)return smartPreferred;
    if(smartProfileCompatible(q,current))return current;
    if(smartPreferred<4 && smartProfileCompatible(q,smartPreferred))return smartPreferred;
    for(unsigned p=1;p<4;++p)if(smartProfileCompatible(q,p))return p;
    return 0;
}
static unsigned smartCard(const SmartExtensionRequest &q) {
    if(q.target>=EXT_APU && q.target<=EXT_LCD)return unsigned(q.target-EXT_APU)+2;
    if(q.target>=EXT_CF && q.target<=EXT_BUS)return unsigned(q.target-EXT_CF)+6;
    return 0;
}
static bool smartInstalled(const SmartExtensionRequest &q) {
    const unsigned id=smartCard(q);
    if(id>=2 && id<=5)return machine.hw.science.enabled&(1u<<(id-2));
    if(id>=6)return machine.hw.advanced.enabled&(1u<<(id-6));
    if(q.target==EXT_RTC)return machine.hw.watch.enabled;
    return true;
}
static bool smartNeedsReset(const SmartExtensionRequest &q,unsigned p) {
    return currentExtensionProfile()!=p ||
        ((q.target==EXT_MATRIX || q.target==EXT_RELAYS) && machine.hw.dualMatrix!=q.dual) ||
        (q.rtcClock && selectedROM!=5);
}
static bool smartReady(const SmartExtensionRequest &q) {
    const unsigned p=currentExtensionProfile();
    return smartProfileCompatible(q,p) && !smartNeedsReset(q,p) && smartInstalled(q);
}
static void smartMessage(const char *msg) {
    snprintf(smartNotice,sizeof(smartNotice),"%s",msg);
    snprintf(extensionNotice,sizeof(extensionNotice),"%s",msg);
    snprintf(scienceNotice,sizeof(scienceNotice),"%s",msg);
    snprintf(advNotice,sizeof(advNotice),"%s",msg);
    snprintf(workshopNotice,sizeof(workshopNotice),"%s",msg);
    dirty=true;
}
static bool smartApply(const SmartExtensionRequest &q,unsigned p) {
    if(!smartProfileCompatible(q,p))return false;
    const bool reset=smartNeedsReset(q,p);
    takeCPU();
    const bool preserve=(q.general||q.runLoaded||q.x<0) && workshopLoaded && debugSize;
    const uint16_t savedStart=debugStart,savedSize=debugSize;
    const uint32_t savedHash=debugHash;
    const bool savedZero=debugAllZero;
    char savedName[sizeof(debugName)];snprintf(savedName,sizeof(savedName),"%s",debugName);
    if(q.runLoaded && (!preserve || q.programRevision!=debugRevision)){
        giveCPU();smartMessage(tr("Programme change : recharger","Program changed: reload"));return false;
    }
    if(reset && preserve && (savedStart<0x2000 || uint32_t(savedStart)+savedSize>(p==3?0x3800u:0x4000u))){
        giveCPU();smartMessage(tr("Programme hors RAM du profil","Program outside profile RAM"));return false;
    }
    // Never implicitly interrupt an active transfer. A profile switch also
    // cannot remove the modified disk until its SD copy has been saved.
    if(machine.hw.advanced.transfer || (reset && machine.hw.advanced.diskDirty)){
        giveCPU();smartMessage(tr("Sauver CF / terminer transfert","Save CF / finish transfer"));return false;
    }
    if(!reset && !smartInstalled(q) && smartCard(q) && machine.hw.slotsUsed()>=6){
        giveCPU();smartMessage(tr("Rack plein : retirer une carte","Rack full: remove a card"));return false;
    }
    if(!reset && smartInstalled(q) && q.x<0){
        giveCPU();smartMessage(tr("Configuration prete","Configuration ready"));return true;
    }
    if(running)toggleRun();
    giveCPU();
    if(currentExtensionProfile()!=p || (q.rtcClock && selectedROM!=5)){
        if(q.rtcClock && p==1)lastClassicROM=5;
        if(p==3){chooseROM(7);takeCPU();if(running)toggleRun();giveCPU();}
        else selectProfile(p,true);
        // chooseROM changes the visible page. The caller restores its context.
        if(currentExtensionProfile()!=p){smartMessage(tr("Profil non applique","Profile not applied"));return false;}
    }
    takeCPU();
    if((q.target==EXT_MATRIX || q.target==EXT_RELAYS) && machine.hw.dualMatrix!=q.dual){
        machine.hw.dualMatrix=q.dual;resetMachine();running=false;
    }
    if(q.target==EXT_RTC && !machine.hw.watch.enabled){machine.hw.watch.enabled=true;machine.hw.watch.resetBus();}
    if(reset && preserve){
        identifyProgram(savedName,savedStart,savedSize);debugHash=savedHash;debugAllZero=savedZero;
        workshopLoaded=true;loadedProgram=-1;
        machine.cpu.pc=savedStart;machine.cpu.sp=userStack();machine.cpu.halted=false;
        machine.cpu.iff1=machine.cpu.iff2=false;machine.cpu.iff_delay=0;
        machine.cpu.int_pending=machine.cpu.nmi_pending=false;
        labEntry=labDisAddress=savedStart;running=false;demoPage=HOME;demoLength=0;
    }
    const unsigned id=smartCard(q);
    bool ok=!id || smartInstalled(q) || machine.hw.toggleCard(id);
    giveCPU();
    if(!ok){smartMessage(tr("Installation refusee : rack / conflit","Install refused: rack / conflict"));return false;}
    smartMessage(tr("Configuration prete","Configuration ready"));return true;
}
static void showSmartRequest(const SmartExtensionRequest &q) {
    smartRequest=q;smartRequest.selected=q.general?currentExtensionProfile():smartRecommended(q);++smartRevision;
    smartNotice[0]=0;smartProfileOpen=true;
    profileReturn=q.destination;pendingDual=q.dual;
    go(PROFILE_SELECT);dirty=true;
}
static void openHardwareSetup() {
    SmartExtensionRequest q;q.general=true;q.destination=page;
    showSmartRequest(q);
}
// Explicit user choice of output. Never substitute a built-in demonstration.
static bool runLoadedOutput(Page target) {
    if(target!=EXT_RELAYS && target!=EXT_MATRIX)return false;
    if(guideActive||academyActive||labEdit||bpManager)return false;
    takeCPU();const bool valid=workshopLoaded && debugSize && !machine.hw.advanced.transfer;
    const uint32_t rev=debugRevision;giveCPU();
    if(!valid){smartMessage(tr("Charger un programme RAM","Load a RAM program"));return false;}
    SmartExtensionRequest q;q.target=target;q.destination=page;q.runLoaded=true;q.programRevision=rev;
    if(!smartReady(q)){showSmartRequest(q);return true;}
    go(target);takeCPU();if(!running){
        machine.cpu.pc=debugStart;machine.cpu.sp=userStack();machine.cpu.halted=false;
        machine.cpu.iff1=machine.cpu.iff2=false;machine.cpu.iff_delay=0;
        machine.cpu.int_pending=machine.cpu.nmi_pending=false;toggleRun();
    }personalOutputPage=target;personalOutputRevision=debugRevision;giveCPU();dirty=true;return true;
}
static bool extensionConfigReady(Page target) {
    SmartExtensionRequest q;q.target=target;q.dual=target==EXT_MATRIX && machine.hw.dualMatrix;
    return smartReady(q);
}
static void openSmartProfile(Page target) {
    SmartExtensionRequest q;
    q.target=target;q.destination=page;q.dual=target==EXT_MATRIX && machine.hw.dualMatrix;
    showSmartRequest(q);
}
static bool smartEnsure(Page target,bool dual,int x,int y,bool originalAcia,bool rtcClock) {
    SmartExtensionRequest q;
    q.target=target;q.destination=page;q.dual=dual;q.x=x;q.y=y;q.originalAcia=originalAcia;q.rtcClock=rtcClock;
    const unsigned p=smartRecommended(q);
    // A compatible profile with the required card already installed is a
    // fast path. Explicit LOAD remains an explicit overwrite of 2100h.
    takeCPU();
    const bool userRunning=running && (workshopLoaded || machine.cpu.pc>=0x2000);
    const bool transfer=machine.hw.advanced.transfer;
    if(x>=0 && personalOutputReady(page) && !smartExecuting){giveCPU();showSmartRequest(q);return false;}
    if(smartReady(q) && !transfer && (!userRunning || smartExecuting || (x<0 && y<0))){
        if(x>=0 && running)toggleRun();
        giveCPU();return true;
    }
    giveCPU();
    if(!smartNeedsReset(q,p) && !userRunning && !transfer)return smartApply(q,p);
    showSmartRequest(q);return false;
}
static void drawSmartProfile(const View &v) {
    header(smartRequest.general?tr("CONFIG. MATERIEL","HARDWARE SETUP"):tr("PROFIL EXTENSION","EXTENSION PROFILE"),v);
    char line[64];const auto *a=aboutFor(smartRequest.target);
    fitCaption(smartRequest.general?tr("Choisir selon votre usage","Choose for your purpose"):a?a->name:"Extension",48,line,sizeof(line));leftText(6,27,line,yellow);
    snprintf(line,sizeof(line),tr("Actuel : %s","Current: %s"),smartProfileName(currentExtensionProfile()));leftText(6,41,line);
    for(unsigned p=0;p<4;++p){
        const bool compatible=smartProfileCompatible(smartRequest,p);
        const char *usage[]={tr("Kit original","Original kit"),tr("LED / relais","LED / relays"),tr("Cartes / ACIA","Cards / ACIA"),"SCNEO / IRQ"};
        snprintf(line,sizeof(line),"%s%s%s",smartRequest.general?usage[p]:smartProfileName(p),p==smartRecommended(smartRequest)?" *":"",compatible?"":" [X]");
        button(5+(p%2)*155,57+(p/2)*31,150,28,line,p==smartRequest.selected?green:panelColor);
    }
    if(smartNeedsReset(smartRequest,smartRequest.selected)){
        leftText(6,124,tr("RESET CPU / ROM / cartes peuvent changer","CPU RESET / ROM / cards may change"),yellow);
        leftText(6,138,tr("RAM conservee; sauver CF modifiee","RAM preserved; save modified CF"),muted);
    }else leftText(6,124,tr("Profil conserve; CPU arrete si besoin","Keep profile; stop CPU if needed"),muted);
    if(smartRequest.general || smartRequest.runLoaded){
        snprintf(line,sizeof(line),tr("Choix : %s","Choice: %s"),smartProfileName(smartRequest.selected));leftText(6,152,line);
    }else if(smartRequest.x>=0)leftText(6,152,tr("Demo : code a 2100h remplace","Demo: code at 2100h replaced"),yellow);
    if(smartNotice[0]){fitCaption(smartNotice,48,line,sizeof(line));leftText(6,167,line,yellow);}
    else leftText(6,167,smartRequest.general?tr("C / C+ / EXT / NEO : profil actif","C / C+ / EXT / NEO: active profile"):tr("* recommande | X incompatible","* recommended | X incompatible"),muted);
    button(5,184,151,23,smartRequest.general?tr("PREFERE","PREFERRED"):tr("RECOMMANDE","RECOMMENDED"),blue);
    button(164,184,151,23,smartRequest.runLoaded?tr("APPL. + LANCER","APPLY + RUN"):tr("APPLIQUER","APPLY"),green);
    button(5,210,310,26,tr("ANNULER / RETOUR","CANCEL / BACK"));
}
void handleTap(int x,int y);
static void handleSmartProfile(int x,int y) {
    if(y>=210){Page target=smartRequest.destination;go(target);return;}
    if(y>=57 && y<116){
        unsigned p=unsigned((y-57)/31*2+(x>=160));
        if(p<4 && smartProfileCompatible(smartRequest,p)){smartRequest.selected=p;smartNotice[0]=0;++smartRevision;}
        else smartMessage(tr("Profil incompatible avec cette carte","Profile incompatible with this card"));
        dirty=true;return;
    }
    if(y<184 || y>=207)return;
    if(x<160){smartRequest.selected=smartRecommended(smartRequest);++smartRevision;dirty=true;return;}
    const auto q=smartRequest;
    if(!smartApply(q,q.selected))return;
    smartPreferred=uint8_t(q.selected);saveChoice("extprof",smartPreferred);
    smartProfileOpen=false;profileReturn=EXT_HUB;pendingDual=false;
    if(q.runLoaded){
        // Profile RESET preserves the program bytes and restores the entry.
        runLoadedOutput(q.target);return;
    }
    go(q.destination);smartExecuting=true;
    if(q.x>=0)handleTap(q.x,q.y);
    smartExecuting=false;
}
