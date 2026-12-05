#pragma once
#include "ScienceDemos.h"
static constexpr const char *scienceNames[]={"SC-APU / AM9511A","SC-MEM / SRAM","SC-ALED / RGB","SC-LATCH-LCD"};
static bool lcdWide=false;
static void drawLCDRow(const View &v,int row) {
    const int offsets[]={0,40,20,60};
    const int cols=lcdWide?20:16;
    char str[21];
    for(int c=0;c<cols;++c) {
        uint8_t b=v.scChars[offsets[row]+c];
        str[c]=v.scLcdOn?(b>=32&&b<127?char(b):'.'):' ';
    }
    str[cols]=0;
    const int y=lcdWide?81+row*20:88+row*32;
    lcd.fillRect(18,y,284,lcdWide?18:26,rgb(166,205,106));
    label(160,y+(lcdWide?9:13),str,2,rgb(28,48,9));
}
static char scienceNotice[64]="Modele experimental - ports virtuels";
static bool memConfirm=false;
static unsigned memZone=2, memExperiment=0;
static bool memEraseConfirm=false;
static int memLoaded=-1;
static bool memLoadedMapped=false;
static uint32_t memGeneration=0;
static void memoryResults(const View &v) {
    char line[80];
    lcd.fillRect(0,164,320,41,bg);
    snprintf(line,sizeof(line),"4000:%02X 8000:%02X | R:%lu W:%lu",v.scMem[0],v.scMem[1],(unsigned long)v.scMemReads,(unsigned long)v.scMemWrites);
    leftText(7,166,line);
    const bool context=memLoaded>=0 && unsigned(memLoaded)==memExperiment && memGeneration==machineResetGeneration && !strcmp(v.context,memDebugNames[memLoaded]);
    const char *result=memLoaded>=0&&unsigned(memLoaded)!=memExperiment?tr("ANCIEN TEST","OLD TEST"):"--";
    if(context && v.halted && !v.contextChanged){
        uint8_t a=memExpected[memLoaded][0],b=memExpected[memLoaded][1];
        if(memLoaded==1&&!memLoadedMapped)a=b=0xFF;
        result=v.scResult[0]==a&&v.scResult[1]==b?"OK":tr("ECHEC","FAIL");
    }else if(context)result=v.run?"RUN":v.contextChanged?tr("MODIFIE","MODIFIED"):"STOP";
    snprintf(line,sizeof(line),"2180/81: %02X %02X | %s",v.scResult[0],v.scResult[1],result);leftText(7,179,line,yellow);
    leftText(7,193,scienceNotice,muted);
}

static void drawMemoryLab(const View &v) {
    const bool active=v.scEnabled&2;
    const bool cart=(v.advEnabled&2)&&v.cartMounted;
    char line[80];
    header("SC-MEM / SRAM",v);
    snprintf(line,sizeof(line),"RAM %u Kio / %s",active?48:8,tr("modele virtuel","virtual model"));
    leftText(7,28,line,yellow);
    const int widths[]={39,39,39,39,156};
    const char *names[]={"ROM","RAM",active?"SRAM":"--",cart?"CART":"--",active?"SRAM 32 Kio":"--"};
    const uint16_t colors[]={blue,green,active?rgb(155,102,35):panelColor,cart?blue:panelColor,active?rgb(155,102,35):panelColor};
    int x=4;
    for(unsigned i=0;i<5;++i){
        lcd.fillRect(x,43,widths[i]-1,25,colors[i]);
        label(x+widths[i]/2,55,names[i],1,white);
        if(i==memZone)lcd.fillRect(x,68,widths[i]-1,3,yellow);
        x+=widths[i];
    }
    const char *ranges[]={"0000-1FFF","2000-3FFF","4000-5FFF","6000-7FFF","8000-FFFF"};
    snprintf(line,sizeof(line),"%s : %s",ranges[memZone],memZone==0?tr("ROM 8 Kio, lecture","ROM 8 KiB, read only"):memZone==1?(machine.hw.neoMode?tr("6 Kio user + 2 reserves","6 KiB user + 2 reserved"):tr("RAM 8 Kio, lecture/ecriture","RAM 8 KiB, read/write")):memZone==3?(cart?tr("Cartouche ROM","Cartridge ROM"):tr("Non mappe","Unmapped")):active?((v.scMemProtect&(memZone==2?1:2))?tr("SRAM, lecture seule","SRAM, read only"):tr("SRAM, lecture/ecriture","SRAM, read/write")):tr("Non mappe","Unmapped"));
    leftText(7,78,line);
    if(active){
        button(5,94,151,25,tr("Retirer +40 Kio","Remove +40 KiB"),green);
        const bool selectable=memZone==2 || memZone==4;
        const bool protectedZone=v.scMemProtect&(memZone==2?1:2);
        button(164,94,151,25,!selectable?tr("Choisir SRAM","Select SRAM"):protectedZone?tr("Zone : LECTURE","Zone: READ ONLY"):tr("Zone : L/E","Zone: R/W"),selectable?blue:panelColor);
    }else button(5,94,310,25,memConfirm?tr("Confirmer Extended + ROM ACIA","Confirm Extended + ACIA ROM"):tr("Ajouter +40 Kio SRAM","Add +40 KiB SRAM"));
    button(5,122,35,20,"<");button(280,122,35,20,">");
    snprintf(line,sizeof(line),"%u/6 %s",memExperiment+1,english?memTitlesEN[memExperiment]:memTitlesFR[memExperiment]);
    label(160,132,line,1,white);
    if(memEraseConfirm)button(5,145,310,18,tr("CONFIRMER EFFACEMENT SRAM","CONFIRM SRAM ERASE"),red);
    else leftText(7,149,tr("Charger le test par le bouton du bas","Load test with the bottom button"),muted);
    memoryResults(v);
    homeBar(tr("CARTES","CARDS"),v.run?"STOP":"RUN","DEBUG");
}
static void drawScience(const View &v) {
    unsigned n=page-EXT_APU;
    if(n==1){drawMemoryLab(v);return;}
    bool active=v.scEnabled&(1u<<n);
    char line[64];
    header(scienceNames[n],v);
    if(n==0){
        button(5,42,310,27,active?tr("Retirer SC-APU","Remove SC-APU"):tr("Installer SC-APU","Install SC-APU"),active?green:panelColor);
    }else{
        leftText(7,47,active?tr("INSTALLE - modele virtuel","INSTALLED - virtual model"):tr("ABSENT - ACT. pour installer","MISSING - ACT. to install"),active?green:yellow);
    }
    if(n==0){
        snprintf(line,sizeof(line),"40h DATA  41h CMD/SR  CMD %02X",v.scCommand);leftText(7,77,line);
        snprintf(line,sizeof(line),tr("Statut %02X  Pile %u/16  Ops %lu","Status %02X  Stack %u/16  Ops %lu"),v.scStatus,v.scDepth,(unsigned long)v.scCount);leftText(7,92,line);
        char bytes[50]="";for(unsigned i=0;i<v.scDepth;++i)snprintf(bytes+3*i,sizeof(bytes)-3*i,"%02X ",v.scStack[i]);
        leftText(7,107,tr("Pile (bas -> sommet)","Stack (bottom -> top)"),muted);leftText(7,121,bytes);
        const auto timing=ScientificExtensions::referenceTiming(v.scCommand);
        if((v.scCount || v.apuBusy) && timing.maximum){
            snprintf(line,sizeof(line),"AMD: %u-%u cycles",timing.minimum,timing.maximum);
            leftText(7,139,line);
        }else leftText(7,139,"6C-6F : 16 bits | 76 : MUL H");
        if(v.apuTimed){snprintf(line,sizeof(line),"BUSY %lu | WAIT logique",(unsigned long)v.apuBusy);leftText(7,153,line);}
        else leftText(7,153,"2C-2F : 32 bits | 10-13 : FP");
        snprintf(line,sizeof(line),"5+7 ; RAM 2180h = %02X%02X",v.scResult[1],v.scResult[0]);leftText(7,169,line,yellow);
    }else if(n==1){
        leftText(7,77,"RAM 4000-5FFF (8 Kio)");leftText(7,93,"RAM 8000-FFFF (32 Kio)");
        leftText(7,109,tr("6000-7FFF non mappe; ROM preservee","6000-7FFF unmapped; ROM preserved"),muted);
        snprintf(line,sizeof(line),tr("Bus : %lu lectures / %lu ecritures","Bus: %lu reads / %lu writes"),(unsigned long)v.scMemReads,(unsigned long)v.scMemWrites);leftText(7,125,line);
        snprintf(line,sizeof(line),"4000 = %02X   8000 = %02X",v.scMem[0],v.scMem[1]);leftText(7,143,line,yellow);
        leftText(7,160,tr("Demo : A5 et 5A relus vers 2180/81","Demo: A5 and 5A read back to 2180/81"));
    }else if(n==2){
        leftText(7,61,tr("8 pixels RGB (modele) : 42h/43h","8 RGB pixels (model): 42h/43h"),muted);
        for(int i=0;i<8;++i){int x=43+(i%4)*78,y=91+(i/4)*53;
            lcd.fillRoundRect(x-21,y-20,42,40,4,rgb(214,216,203));
            lcd.fillCircle(x,y,18,muted);
            lcd.fillCircle(x,y,16,rgb(v.scRGB[i][0],v.scRGB[i][1],v.scRGB[i][2]));
            snprintf(line,sizeof(line),"LED %d",i);label(x,y+24,line);}
        snprintf(line,sizeof(line),tr("Trames %lu | erreurs %u","Frames %lu | errors %u"),(unsigned long)v.scFrames,v.scLedError);leftText(7,183,line);
    }else{
        lcd.fillRoundRect(6,66,308,105,4,rgb(32,93,67));
        lcd.fillRoundRect(12,75,296,88,3,rgb(25,49,42));
        for(int row=0;row<(lcdWide?4:2);++row)drawLCDRow(v,row);
        snprintf(line,sizeof(line),tr("%lu caracteres | %s","%lu characters | %s"),(unsigned long)v.scLcdWrites,v.scLcdOn?"ON":"OFF");leftText(7,183,line);
        button(220,175,95,26,lcdWide?"20 x 4":"16 x 2",blue);
    }
    if(n==0)leftText(7,190,scienceNotice,muted);
    homeBar("CARTES",v.run?"STOP":"RUN","DEBUG");
}
static void handleScienceTap(int x,int y){
    const unsigned n=page-EXT_APU;
    if(y>=207){if(x<80)go(HOME);else if(x<160)go(EXT_CATALOG);else if(x<240){if(!runPreparedExtension(page))snprintf(scienceNotice,sizeof(scienceNotice),"%s",tr("Charger la demo avant RUN","Load demo before RUN"));}else go(LISTING);return;}
    if(n==3 && y>=173 && y<189 && x>=220){lcdWide=!lcdWide;dirty=true;return;}
    if(n==1){
        if(y>=43 && y<72){memEraseConfirm=false;memZone=x<43?0:x<82?1:x<121?2:x<160?3:4;memConfirm=false;dirty=true;return;}
        if(y>=94 && y<119){
            if(x>=160 && (scienceEnabledNow()&2)){
                if(memZone==2 || memZone==4){
                    takeCPU();if(running)toggleRun();machine.hw.science.memoryProtect^=memZone==2?1:2;giveCPU();
                    memLoaded=-1;if(demoPage==page)demoPage=HOME;dirty=true;
                }
                return;
            }
            memConfirm=false;memEraseConfirm=false;memLoaded=-1;x=80;y=55;
        } else if(y>=122 && y<143 && (x<40||x>=280)){
            memExperiment=(memExperiment+(x<40?5:1))%6;memEraseConfirm=false;if(demoPage==page)demoPage=HOME;takeCPU();if(running)toggleRun();giveCPU();
            const char *fr[]={"A5/5A: ecrire puis relire","Sans SRAM: FF/FF; avec: A5/5A","4000-400F: remplir avec 3C","4000 vers 8000: copie 4 octets","Test destructif des 40960 octets","CALL 8000h: A=42h puis RET"};
            const char *en[]={"A5/5A: write then read","No SRAM: FF/FF; with: A5/5A","4000-400F: fill with 3C","4000 to 8000: copy 4 bytes","Destructive test of 40960 bytes","CALL 8000h: A=42h then RET"};
            snprintf(scienceNotice,sizeof(scienceNotice),"%s",english?en[memExperiment]:fr[memExperiment]);dirty=true;return;
        } else if(y>=145 && y<163){
            memConfirm=false;
            if(memExperiment!=1 && !smartEnsure(page,false,160,154))return;
            if(memExperiment==4&&!memEraseConfirm){memEraseConfirm=true;snprintf(scienceNotice,sizeof(scienceNotice),"Efface toute la SRAM / erases SRAM");dirty=true;return;}
            memEraseConfirm=false;x=240;y=55;
        }
        else return;
    }
    if(y<42 || y>=69)return;
    bool loaded=false;
    const bool installed=scienceEnabledNow()&(1u<<n);
    if(x<160 && !installed){smartEnsure(page,false,-1,-1);return;}
    if(x>=160 && !(n==1 && memExperiment==1) && !smartEnsure(page,false,n==1?160:240,n==1?154:55))return;
    takeCPU();
    if(running)toggleRun();
    if(!machine.hw.aciaEnabled && !(n==1&&x>=160&&memExperiment==1))snprintf(scienceNotice,sizeof(scienceNotice),"Choisir profil Extended dans Profils");
    else if(running)snprintf(scienceNotice,sizeof(scienceNotice),"STOP obligatoire avant modification");
    else if(x<160){bool ok=machine.hw.toggleCard(n+2);if(ok && demoPage==page)demoPage=HOME;snprintf(scienceNotice,sizeof(scienceNotice),"%s",!ok?"Rack plein (6 slots)":machine.hw.science.enabled&(1u<<n)?"Module installe":"Module retire");}
    else if(n==1 && machine.hw.science.memoryProtect && (machine.hw.science.enabled&2))snprintf(scienceNotice,sizeof(scienceNotice),"%s",tr("Desactiver protection SRAM avant test","Disable SRAM protection before test"));
    else if(!(machine.hw.science.enabled&(1u<<n)) && !(n==1&&memExperiment==1))snprintf(scienceNotice,sizeof(scienceNotice),"Installer le module avant la demo");
    else{
        const auto &d=n==1?memoryDemos[memExperiment]:scienceDemos[n];
        // Explicit load; reset CPU and peripheral state, preserve RAM outside program.
        resetMachine();running=false;loaded=true;
        memcpy(machine.hw.ram+0x100,d.bytes,d.size);
        machine.cpu.pc=0x2100;machine.cpu.sp=userStack();
        labEntry=labAsmPC=labDisAddress=0x2100;memoryAddress=n==1?0x4000:0x2180;
        fileAddress=0x2100;fileLength=d.size;labAsmPreview=false;workshopLoaded=true;
        const char *names[]={"SC-APU : 5 + 7","SC-MEM : SRAM test","SC-ALED : RGB","SC-LCD : Z80 OK"};
        if(n==1){
            machine.hw.ram[0x180]=machine.hw.ram[0x181]=0;
            memLoaded=memExperiment;memLoadedMapped=machine.hw.science.enabled&2;memGeneration=machineResetGeneration;
        }
        identifyProgram(n==1?memDebugNames[memExperiment]:names[n],0x2100,d.size);
        snprintf(scienceNotice,sizeof(scienceNotice),"%s",tr("Charge en 2100h. RUN ou DEBUG / STEP","Loaded at 2100h. RUN or DEBUG / STEP"));
    }
    giveCPU();
    if(loaded){const auto &d=n==1?memoryDemos[memExperiment]:scienceDemos[n];captureDemo(d.bytes,d.size);resetSerialSession();}
    dirty=true;
}
