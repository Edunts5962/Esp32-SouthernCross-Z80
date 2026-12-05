#pragma once
#include "IrqExercises.h"
// The workspace is not an extension card. It uses the same machine and tools.
static unsigned irqChoice=0, irqView=0;
static int irqLoaded=-1;
static uint32_t irqLoadedRevision=0;
static bool irqLoadArmed=false;
static uint32_t irqArmRevision=0;
static unsigned irqArmChoice=0;
static char irqNotice[100]{};
static const uint16_t irqRates[]={1,2,5,10,20,50,100,200,500,1000};
static const char *irqName(unsigned i){return english?irqExercises[i].en:irqExercises[i].fr;}
static void irqMessage(const char *msg){snprintf(irqNotice,sizeof(irqNotice),"%s",msg);dirty=true;}
static bool irqLoad(unsigned index,bool confirmed){
    if(index>=irqExerciseCount||guideActive||academyActive||labEdit||bpManager)return false;
    const auto &e=irqExercises[index];
    takeCPU();
    const bool romOK=e.neo?(machine.hw.neoMode&&machine.hw.aciaEnabled):(!machine.hw.neoMode && !machine.hw.aciaEnabled && selectedROM==5 && !memcmp(machine.hw.rom,flashMonitors[5],8192));
    const bool ioOK=!e.io||(machine.hw.legacyIOEnabled&&!machine.hw.aciaEnabled&&!machine.hw.dualMatrix);
    giveCPU();
    if(!romOK||!ioOK){irqMessage(!romOK?(e.neo?tr("Profil SCNEO requis","SCNEO profile required"):tr("ROM 1.8 originale requise","Original ROM 1.8 required")):tr("Profil Classic Plus, 1 matrice requis","Classic Plus, single matrix required"));return false;}
    if(!confirmed && (!irqLoadArmed||irqArmRevision!=debugRevision||irqArmChoice!=index)){
        irqLoadArmed=true;irqArmRevision=debugRevision;irqArmChoice=index;irqMessage(tr("Confirmer CHARGER : remplace la RAM","Confirm LOAD: replaces RAM code"));return false;
    }
    irqLoadArmed=false;
    if(!loadAsmSource(e.source,irqNotice,sizeof(irqNotice),e.name)){dirty=true;return false;}
    takeCPU();machine.irq.start(machine.cpu.sp);machine.irq.vector=e.vector;machine.irq.frequency=e.frequency;
    machine.irq.guardLow=e.neo?0x3600:0x3c00;machine.irq.guardHigh=e.neo?0x3c00:0x3e00;
    giveCPU();irqLoaded=index;irqLoadedRevision=debugRevision;irqChoice=index;
    go(IRQ_LAB);irqView=0;dirty=true;return true;
}
static bool irqManual(bool nmi){
    takeCPU();auto &q=machine.irq;
    if(!q.active)q.start(machine.cpu.sp);
    if(!nmi && machine.cpu.interrupt_mode==0 && ((q.vector&0xc7)!=0xc7||q.vector==0xc7||q.vector==0xf7)){
        giveCPU();irqMessage(tr("IM0 : choisir CF/D7/DF/E7/EF/FF","IM0: choose CF/D7/DF/E7/EF/FF"));return false;}
    const bool added=q.request(machine.cpu,machine.hw.cycles,nmi);giveCPU();
    irqMessage(added?tr("Demande en attente du CPU","Request pending CPU"):tr("Deja en attente : demande fusionnee","Already pending: request coalesced"));return true;
}
static bool irqConfigure(unsigned frequency,unsigned vector,bool autoNmi){
    if(frequency<1||frequency>1000||vector>255)return false;
    takeCPU();auto &q=machine.irq;if(!q.active)q.start(machine.cpu.sp);
    q.frequency=frequency;q.vector=vector;q.autoNmi=autoNmi;
    q.setAuto(q.automatic,machine.hw.cycles,rate);giveCPU();dirty=true;return true;
}
static bool irqToggleAuto(){
    if(irqLoadedRevision==debugRevision&&irqLoaded>=0&&irqExercises[irqLoaded].bug){irqMessage(tr("Exercice bug : AUTO interdit","Bug exercise: AUTO disabled"));return false;}
    takeCPU();auto &q=machine.irq;if(!q.active)q.start(machine.cpu.sp);
    if(!q.automatic && !q.autoNmi && machine.cpu.interrupt_mode==0 && ((q.vector&0xc7)!=0xc7||q.vector==0xc7||q.vector==0xf7)){
        giveCPU();irqMessage(tr("Choisir un vecteur IM0 valide","Choose a valid IM0 vector"));return false;}
    q.setAuto(!q.automatic,machine.hw.cycles,rate);giveCPU();dirty=true;return true;
}
static void irqRun(){takeCPU();if(!machine.irq.active)machine.irq.start(machine.cpu.sp);toggleRun();giveCPU();dirty=true;}
static void irqStep(){takeCPU();if(!machine.irq.active)machine.irq.start(machine.cpu.sp);debugStepLocked();giveCPU();dirty=true;}
static void irqVectorStep(int delta){takeCPU();unsigned v=machine.irq.vector;unsigned f=machine.irq.frequency;bool n=machine.irq.autoNmi;giveCPU();irqConfigure(f,uint8_t(v+delta),n);}
static const char *irqEventName(unsigned k){switch(k){case 1:return "INT";case 2:return "NMI";case 3:return "RETI";case 4:return "RETN";case 5:return "?INT";case 6:return "?NMI";case 7:return "SP-";case 8:return "SP+";default:return "-";}}
static void irqLine(int y,const char *s,uint16_t ink=white){serialText(5,y,310,11,s,ink,bg);}
static void irqDigit(int x,int y,uint8_t bits){
    historicalDigit(x,y,24,31,bits);
}
static void irqSourceLine(const View &v,char *out,size_t cap){
    unsigned target=loadedPCLine(v.pc,v.contextChanged);
    if(!target||!loadedSourceAvailable()){snprintf(out,cap,"%s",tr("PC hors source / RAM modifiee","PC outside source / RAM changed"));return;}
    const char *line=loadedSourceText.get();for(unsigned i=1;i<target&&line;++i){line=strchr(line,'\n');if(line)++line;}
    if(!line){*out=0;return;}snprintf(out,cap,"%03u %.40s",target,line);char *end=strpbrk(out,"\r\n");if(end)*end=0;
}
static void drawIrqBody(const View &v){
    char line[120];
    snprintf(line,sizeof(line),"%.44s%s",v.context,v.contextChanged?" *":"");irqLine(24,line,yellow);
    snprintf(line,sizeof(line),"%s %02u/%02u %.30s",tr("Choix","Choice"),irqChoice+1,irqExerciseCount,irqName(irqChoice));irqLine(38,line,white);
    button(4,51,48,25,"<",blue);button(55,51,48,25,">",blue);button(107,51,104,25,irqLoadArmed?tr("CONFIRMER","CONFIRM"):tr("CHARGER","LOAD"),blue);button(215,51,101,25,tr("VUE >","VIEW >"),blue);
    snprintf(line,sizeof(line),"IM %u IFF %u/%u HALT %u  PC %04X",v.im,v.iff1,v.iff2,v.halted,v.pc);irqLine(80,line,yellow);
    lcd.fillRect(3,95,314,70,bg);
    if(irqView==0){
        snprintf(line,sizeof(line),"SP %04X  AF %02X%02X  BC %02X%02X",v.sp,v.a,v.f,v.b,v.c);irqLine(95,line);
        for(unsigned i=0;i<3;++i){const auto &e=v.irqEvents[i];if(i<v.irqCount){snprintf(line,sizeof(line),"%-4s %04X>%04X SP %04X>%04X",irqEventName(e.kind),e.pc,e.next,e.spBefore,e.spAfter);irqLine(109+i*13,line,i?muted:green);}}
        snprintf(line,sizeof(line),"INT %lu/%lu  NMI %lu/%lu",(unsigned long)v.irqAccepted[0],(unsigned long)v.irqRequested[0],(unsigned long)v.irqAccepted[1],(unsigned long)v.irqRequested[1]);irqLine(150,line);
    }else if(irqView==1){
        snprintf(line,sizeof(line),"SP %04X  MIN %04X  %s",v.sp,v.irqMinSP,v.irqStackWarning?"!":"");irqLine(95,line,yellow);
        for(unsigned i=0;i<6;++i){int x=4+(i%3)*105,y=108+(i/3)*22;snprintf(line,sizeof(line),"%04X: %02X",uint16_t(v.sp+i),v.irqStack[i]);lcd.fillRoundRect(x,y,101,20,3,i==0?green:panelColor);label(x+50,y+10,line,1,white);}
        snprintf(line,sizeof(line),"%s %u B",tr("Profondeur observee","Observed depth"),v.irqInitialSP>=v.irqMinSP?v.irqInitialSP-v.irqMinSP:0);irqLine(153,line,muted);
    }else if(irqView==2){
        for(unsigned i=0;i<8;++i){lcd.fillCircle(16+i*18,106,7,(v.relays&(1<<i))?green:panelColor);}
        for(unsigned r=0;r<8;++r)for(unsigned c=0;c<8;++c)lcd.fillCircle(173+c*8,99+r*8,3,(v.matrix[r]&(128>>c))?red:panelColor);
        for(unsigned i=0;i<6;++i)irqDigit(4+i*25,119,v.digits[i]);
        snprintf(line,sizeof(line),"IN0 %u  RAM 3000: %02X",v.inputs&1,v.irqResult);irqLine(153,line,muted);
    }else if(irqView==3){
        snprintf(line,sizeof(line),"%s %u Hz   %s %02Xh",v.irqAutoNmi?"NMI":"INT",v.irqFrequency,tr("Vecteur","Vector"),v.irqVector);irqLine(95,line,yellow);
        button(4,109,75,25,"Hz -",blue);button(83,109,75,25,"Hz +",blue);button(162,109,75,25,"VEC -",blue);button(241,109,75,25,"VEC +",blue);
        button(4,138,154,26,tr("Type INT / NMI","INT / NMI type"),blue);button(162,138,154,26,tr("Vecteurs usuels","Common vectors"),blue);
    }else if(irqView==4){
        const auto d=studioDecode(v.pc,v.dump);snprintf(line,sizeof(line),"%04X %s",v.pc,d.text);irqLine(95,line,green);
        snprintf(line,sizeof(line),"I %02X R %02X SP %04X",v.i,v.r,v.sp);irqLine(109,line);
        irqSourceLine(v,line,sizeof(line));irqLine(123,line,yellow);
        button(4,139,154,26,tr("Source ASM","ASM source"),blue);button(162,139,154,26,tr("Debogueur","Debugger"),blue);
    }else if(irqView==6){
        const char *cats[]={tr("Debut / INT","Start / INT"),tr("Pile / SP","Stack / SP"),tr("Modes IM","IM modes"),tr("Applications","Applications"),tr("Avance / ACIA","Advanced / ACIA"),tr("Bugs a corriger","Debug tasks")};
        for(unsigned i=0;i<6;++i)button(4+(i%3)*105,96+(i/3)*33,101,30,cats[i],blue);
    }
    irqLine(166,irqNotice,muted);
    button(4,178,101,25,v.irqPending&1?"INT *":"INT",blue);button(109,178,101,25,v.irqPending&2?"NMI *":"NMI",red);button(215,178,101,25,v.irqAutomatic?"AUTO ON":"AUTO OFF",v.irqAutomatic?green:blue);
    button(4,208,101,29,tr("PAS A PAS","STEP"),blue);button(109,208,101,29,v.run?"STOP":"RUN",v.run?red:green);button(215,208,101,29,"DEBUG",blue);
}
static void drawIrqLab(const View &v){
    header(tr("INTERRUPTIONS","INTERRUPTS"),v);drawIrqBody(v);
    drawerRecord(-85,0,tr("Choisir par categorie","Choose by category"),green);
    drawerRecord(-73,0,tr("Fiche exercice","Exercise guide"),blue);
    drawerRecord(-74,0,tr("Debogueur complet","Full debugger"),blue);
    drawerRecord(-71,0,sourceOpenArmedPage==page?tr("Confirmer source ASM","Confirm ASM source"):tr("Source ASM chargee","Loaded ASM source"),green);
    drawerRecord(-75,0,tr("Pile et appels","Stack and calls"),blue);
    drawerRecord(-76,0,tr("Dump memoire","Memory dump"),blue);
    drawerRecord(-77,0,tr("Desassemblage","Disassembly"),blue);
    drawerRecord(-78,0,tr("Registres Z80","Z80 registers"),blue);
    drawerRecord(-79,0,tr("Historique et E/S","History and I/O"),blue);
    drawerRecord(-80,0,tr("Reglages generateur","Generator settings"),blue);
    drawerRecord(-81,0,tr("Source / instruction","Source / instruction"),blue);
    drawerRecord(-86,0,tr("Materiel / profils","Hardware / profiles"),blue);
    if(v.neo)drawerRecord(-83,0,tr("ACIA : envoyer A","ACIA: send A"),green);
    if(v.legacyIO)drawerRecord(-84,0,tr("Basculer entree 0","Toggle input 0"),blue);
}
static void irqGuide(){irqView=5;dirty=true;}
static void drawIrqGuide(const View &v){
    // Replace only the central panel; the interrupt controls remain live.
    if(irqView!=5)return;
    lcd.fillRect(3,95,314,69,bg);const char *task=english?irqExercises[irqChoice].taskEN:irqExercises[irqChoice].taskFR;
    char line[48];size_t n=strlen(task);for(unsigned i=0;i<4&&i*43<n;++i){snprintf(line,sizeof(line),"%.43s",task+i*43);irqLine(96+i*13,line,i?white:yellow);}
    irqLine(151,irqExercises[irqChoice].bug?tr("BUG : pas a pas uniquement","BUG: step only"):irqExercises[irqChoice].neo?"SCNEO 1.0":irqExercises[irqChoice].io?"Classic Plus / ROM 1.8":"Classic / ROM 1.8",muted);
}
static void handleIrqTap(int x,int y){
    if(y>=51&&y<76){if(x<52||x<106){irqChoice=(irqChoice+irqExerciseCount+(x<52?-1:1))%irqExerciseCount;irqLoadArmed=false;dirty=true;}else if(x<213)irqLoad(irqChoice,false);else{irqView=(irqView+1)%6;dirty=true;}return;}
    if(y>=96&&y<162&&irqView==6){const unsigned first[]={0,1,5,8,12,19};unsigned i=unsigned((y-96)/33)*3+std::min<unsigned>(2,unsigned(x/105));if(i<6){irqChoice=first[i];irqLoadArmed=false;irqView=0;dirty=true;}return;}
    if(y>=95&&y<167&&irqView==3){takeCPU();unsigned f=machine.irq.frequency,v=machine.irq.vector;bool n=machine.irq.autoNmi;giveCPU();if(y<136){if(x<160){unsigned i=0;while(i+1<sizeof(irqRates)/sizeof(*irqRates)&&irqRates[i]<f)++i;i=x<80?(i?i-1:0):std::min<unsigned>(i+1,sizeof(irqRates)/sizeof(*irqRates)-1);irqConfigure(irqRates[i],v,n);}else irqVectorStep(x<240?-1:1);}else if(x<160)irqConfigure(f,v,!n);else {const unsigned vals[]={0x10,0x12,0x14,0xcf,0xd7,0xdf,0xe7,0xef,0xff};unsigned i=0;while(i<sizeof(vals)/sizeof(*vals)&&vals[i]!=v)++i;irqConfigure(f,vals[(i+1)%(sizeof(vals)/sizeof(*vals))],n);}return;}
    if(y>=139&&y<167&&irqView==4){if(x<160)openLoadedSource();else go(LISTING);return;}
    if(y>=178&&y<203){if(x<106)irqManual(false);else if(x<213)irqManual(true);else irqToggleAuto();return;}
    if(y>=208){if(x<106)irqStep();else if(x<213)irqRun();else go(LISTING);return;}
}
