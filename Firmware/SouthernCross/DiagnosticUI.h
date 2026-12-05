#pragma once
#include "CardDiagnostics.h"

static Page diagnosticReturn=EXT_HUB;
static CardTest diagnosticCard=CardTest::Matrix;
static CardReport diagnosticReport;
static uint8_t diagnosticBits=0x55, diagnosticOutput=0;
static bool diagnosticBusOK=false;
static bool hasCardDiagnostic(Page p) {
    return (p>=EXT_MATRIX && p<=EXT_ACIA) || (p>=EXT_APU && p<=EXT_BP) || p==EXT_EPROM;
}
static CardTest testForPage(Page p) {
    switch(p) {
        case EXT_MATRIX:return machine.hw.dualMatrix?CardTest::Dual:CardTest::Matrix;
        case EXT_RELAYS:return CardTest::Relay;
        case EXT_RTC:return CardTest::RTC;
        case EXT_BACKUP:return CardTest::Backup;
        case EXT_ACIA:return CardTest::Serial;
        case EXT_APU:return CardTest::Apu;
        case EXT_MEM:return CardTest::Memory;
        case EXT_ALED:return CardTest::RGB;
        case EXT_LCD:return CardTest::LCD;
        case EXT_CF:return CardTest::CF;
        case EXT_CART:return CardTest::Cart;
        case EXT_BUS:return CardTest::Bus;
        case EXT_CPU:return CardTest::CPU;
        case EXT_BP:return CardTest::Rack;
        case EXT_EPROM:return CardTest::Eprom;
        default:return CardTest::Count;
    }
}
static void diagnosticBusRun() {
    auto storage=makeScratch<uint8_t>(sizeof(Machine));
    diagnosticBusOK=false;
    diagnosticOutput=0;
    if(!storage)return;
    Machine *work=new(storage.get()) Machine;
    const uint8_t code[]={0x3e,diagnosticBits,0xd3,0x81,0x76};
    CardReport r;
    diagnosticBusOK=testProgram(*work,r,code,sizeof(code));
    diagnosticOutput=work->hw.relays;
    work->~Machine();
}
static void openCardDiagnostic(Page from) {
    diagnosticReturn=from;
    diagnosticCard=testForPage(from);
    diagnosticReport=runCardDiagnostic(diagnosticCard);
    go(CARD_DIAGNOSTIC);
}
static void drawCardDiagnostic(const View &v) {
    header("TEST CARTE / MODE ISOLE",v);
    char line[64];
    leftText(7,28,cardTestName(diagnosticCard),yellow);
    if(!diagnosticReport.available) {
        leftText(7,49,"Test indisponible : RAM insuffisante",yellow);
    } else {
        for(unsigned i=0;i<diagnosticReport.count;++i) {
            const auto &c=diagnosticReport.checks[i];
            leftText(7,48+17*i,c.name,white);
            label(290,52+17*i,c.passed?"OK":"ECHEC",1,c.passed?0x47E8:0xFA49);
        }
        snprintf(line,sizeof(line),"%u/%u OK | %lu instructions",diagnosticReport.passed(),diagnosticReport.count,(unsigned long)diagnosticReport.instructions);
        leftText(7,126,line,diagnosticReport.passed()==diagnosticReport.count?0x47E8:0xFA49);
    }
    leftText(7,145,"Modele logique ; aucune mesure PCB",muted);
    leftText(7,158,"RAM / SD / NVS utilisateur intactes",muted);
    if(diagnosticCard==CardTest::Relay)button(5,175,310,25,"LAB BUS : LD A / OUT (81h),A",green);
    else if(diagnosticCard==CardTest::Eprom)leftText(7,180,"Outil images BIN/HEX : dossier EPROM",yellow);
    homeBar("RETOUR","RETESTER","CATALOGUE");
}
static void drawBusLab(const View &v) {
    header("LAB BUS / 74HC273",v);
    char line[48];
    snprintf(line,sizeof(line),"LD A,%02Xh / OUT (81h),A",diagnosticBits);
    leftText(7,30,line,yellow);
    label(160,49,"Cliquer sur un bit de D7 a D0",1,muted);
    for(int i=0;i<8;++i) {
        const int x=5+i*39;
        const bool on=diagnosticBits&(128>>i);
        snprintf(line,sizeof(line),"D%d:%d",7-i,on);
        button(x,61,36,32,line,on?green:panelColor);
        lcd.drawLine(x+18,94,x+18,130,on?0x47E8:muted);
        lcd.fillRect(x+3,119,30,14,boardGreen);
        const bool actual=diagnosticBusOK&&(diagnosticOutput&(128>>i));
        lcd.fillCircle(x+18,150,8,actual?0x47E8:0x4208);
        snprintf(line,sizeof(line),"R%d",8-i);label(x+18,170,line,1,white);
    }
    label(160,110,"74HC273 / latch 81h",1,white);
    snprintf(line,sizeof(line),diagnosticBusOK?"Sortie Z80 = %02Xh":"RAM insuffisante",diagnosticOutput);
    leftText(7,188,line,diagnosticBusOK?yellow:muted);
    homeBar("RETOUR","ZERO","TOUT");
}
static void handleDiagnosticTap(int x,int y) {
    if(page==DIAGNOSTIC_BUS) {
        if(y>=207){if(x<80)go(HOME);else if(x<160)go(CARD_DIAGNOSTIC);else {diagnosticBits=x<240?0:255;diagnosticBusRun();dirty=true;}return;}
        if(y>=61&&y<93&&x>=5&&x<317){diagnosticBits^=uint8_t(128>>((x-5)/39));diagnosticBusRun();dirty=true;}
        return;
    }
    if(y>=207) {
        if(x<80)go(HOME);
        else if(x<160)go(diagnosticReturn);
        else if(x<240){diagnosticReport=runCardDiagnostic(diagnosticCard);dirty=true;}
        else go(EXT_HUB);
    } else if(y>=175&&y<200&&diagnosticCard==CardTest::Relay) {
        diagnosticBusRun();go(DIAGNOSTIC_BUS);
    }
}
static void drawEpromLab(const View &v) {
    header("SC5/SC6 - EPROM EXTERNE",v);
    
    leftText(7,45,"8 / 16 / 32 Kio - outil PC BIN / HEX");
    leftText(7,64,"Mode cible Z80 : ROM 8 Kio",white);
    leftText(7,80,"Programme demo a 0000h -> 2200h=2A");
    leftText(7,97,"Ne modifie pas la ROM active",muted);
    leftText(7,126,"Kitsrus : 2764 / 27128 / 27256",yellow);
    leftText(7,166,"8748 / port parallele : non emules",muted);
    leftText(7,182,"EPROM : dossier OUTILS_EPROM",yellow);
    homeBar("CARTES","TEST","SOURCES");
}
