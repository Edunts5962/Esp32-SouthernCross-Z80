#pragma once
#include "HistoricalPhoto.h"
#include "MuseumPhotos.h"
static const char *const boardRevisions[]={"1.1 / 1992","2.0 / 2001","3.0 / 2021","3.2 / 2022"};
// Historical card display: raw little-endian RGB565, 130 x 98 pixels.
// A missing image is explicitly identified; a fictitious card is never shown.
static constexpr int PhotoW=130, PhotoH=98;

static bool photoReady=false;
static void loadHomePhoto() {
    Preferences prefs;
    if(prefs.begin("sc-visual",true)){prefs.getBytes("board",&boardSkin,1);prefs.end();}
    if(boardSkin>3)boardSkin=1;
    photoReady=false;
#if SC_HAS_FLASH_PHOTO
    // The historical images are already stored in flash.
    photoReady=true;
    return;
#endif
    // The museum images are compiled into flash independently.
    photoReady = museumBoards[boardSkin] != nullptr;
}
static void homeDigits(const View &v,const View *before=nullptr) {
    if(!before)lcd.fillRect(165,32,151,31,0x1000);
    for (int i=0;i<6;++i) {
        if(before&&before->digits[i]==v.digits[i])continue;
        historicalDigit(168+i*23+(i>=4?3:0),32,22,31,v.digits[i]);
    }
}
static void homeStatus(const View &v, bool full=true) {
    char line[64];
    lcd.fillRect(0,224,320,16,bg);
    if(full){
    lcd.fillRoundRect(3,194,154,29,3,green);
    snprintf(line,sizeof(line),"ROM %s >",romVersion);
    label(80,208,line,1,white);
    lcd.fillRoundRect(162,194,155,29,3,blue);
    label(239,208,tr("COMPARATIF ROM","ROM COMPARISON"),1,white);
    }
    char target[12];
    if(v.targetHz) snprintf(target,sizeof(target),"%lu",(unsigned long)(v.targetHz/1000));
    else snprintf(target,sizeof(target),"MAX");
    snprintf(line,sizeof(line),"SD %s | %lu/%s kHz",sdOK?"OK":"--",(unsigned long)(v.hz/1000),target);
    leftText(7,228,line,muted);
}
static void drawHomeKeys() {
    for(int r=0;r<4;++r) for(int c=0;c<5;++c) {
        const int x=165+c*30,y=72+r*24;
        historicalKey(x,y,28,22,r,c,activeKey==codes[r][c]);
    }
}
static void drawHome(const View &v) {
    lcd.fillRoundRect(3,26,154,165,3,panelColor);
    label(80,34,boardRevisions[boardSkin],1,white);
    for(int i=0;i<4;++i) {
        lcd.fillRoundRect(7+i*37,39,34,8,2,i==boardSkin?yellow:gridColor);
    }
    if (photoReady) {
        lcd.setSwapBytes(true);
        lcd.pushImage(7,49,PhotoW,PhotoH,museumBoards[boardSkin]);
        lcd.setSwapBytes(false);

    } else {
        leftText(12,60,"Photo historique",white);
        leftText(12,76,"Non installee",yellow);
        leftText(12,101,tr("Photo non fournie","Photo not included"),muted);
        leftText(12,115,tr("Voir documentation","See documentation"),muted);
    }
    lcd.fillRoundRect(162,26,155,165,3,keyTheme().pcb);
    homeDigits(v);
    
    if(boardSkin==3)lcd.fillRoundRect(163,70,152,97,3,keyTheme().edge);
    drawHomeKeys();
    const auto &theme=keyTheme();
    // Round RESET aligned immediately left of the minus key.
    lcd.fillCircle(151,155,9,TFT_BLACK);
    lcd.fillCircle(151,155,7,theme.reset);
    label(151,172,"R",1,white);
    button(240,168,76,21,tr("CLAVIER +","KEYPAD +"),panelColor);
    homeStatus(v);
}
static void updateHome(const View &v,const View &before) {
    lcd.startWrite();
    if(memcmp(v.digits,before.digits,6)!=0) homeDigits(v,&before);
    if(v.hz/1000!=before.hz/1000 || v.targetHz!=before.targetHz) homeStatus(v,false);
    lcd.endWrite();
}
static void handleHomeTap(int x,int y) {
    if(y>=225) { go(EXT_CPU); return; }
    if(y>=194 && y<224){go(x<160?ROMS:ROM_COMPARE);return;}
    if(x>=7 && x<152 && y>=39 && y<49) {
        uint8_t next=uint8_t(std::min(3,std::max(0,(x-7)/37)));
        if(next==boardSkin)return;
        boardSkin=next;
        Preferences prefs;if(prefs.begin("sc-visual",false)){prefs.putBytes("board",&boardSkin,1);prefs.end();}
        dirty=true;
    } else if(x>=139 && x<162 && y>=144 && y<178) {
        takeCPU();resetMachine();giveCPU();dirty=true;
    } else if(x>=165 && x<315 && y>=72 && y<168 && (x-165)%30<28 && (y-72)%24<22) {
        const int code=codes[(y-72)/24][(x-165)/30];
        if(activeKey<0 && !releasePending && pendingKey<0) {
            activeKey=code;
            keyDown=millis();
            fingerOnKey=true;
            takeCPU();
            machine.hw.press(code);
            giveCPU();
        } else if(pendingKey<0) {
            pendingKey=code;
            fingerOnKey=false;
        }
    } else if(y>=168 && y<189 && x>=165) {
        if(x>=240) go(KEYBOARD);
    }
}
static const Page studioDest[6]={LAB_ASM,LEARN,EXT_HUB,PROGRAMS,FILES,SETTINGS};
static void drawStudioMenu(const View &v) {
    static const char *titles[]={"PROGRAMMER","ACADEMIE","EXTENSIONS","PROGRAMMES","CARTE SD","REGLAGES"};
    static const char *sub[]={"Editeur ASM","Exercices","Cartes et tests","Bibliotheque","Fichiers / ROM","Systeme / WiFi"};
    const uint16_t colors[]={blue,green,0x6A85,0x514C,0x326B,0x4208};
    header("SOUTHERN CROSS STUDIO",v);
    for(int i=0;i<6;++i) {
        const int x=4+(i%3)*105, y=28+(i/3)*86;
        lcd.fillRoundRect(x,y,102,80,5,colors[i]);
        label(x+51,y+27,interfaceCaption(titles[i],english),1,white);
        label(x+51,y+50,i==0?tr("Editeur ASM","ASM editor"):i==2?tr("Cartes et tests","Cards / tests"):interfaceCaption(sub[i],english),1,white);
    }
    button(4,207,312,29,tr("LABORATOIRE INTERRUPTIONS","INTERRUPT LABORATORY"),green);
}
static void handleStudioMenuTap(int x,int y) {
    if(y>=207) {go(IRQ_LAB);return;}
    if(x<4 || x>=316 || y<28 || y>=194) return;
    const int c=(x-4)/105,r=(y-28)/86;
    if(c<3 && r<2 && (x-4)%105<102 && (y-28)%86<80) go(studioDest[r*3+c]);
}
