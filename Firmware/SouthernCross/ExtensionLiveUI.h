#pragma once

// Live refresh for the 14 dedicated extension screens, the hub, catalog and
// profile selector. Called only after the current page has been rendered once.
// A snapshot is acquired under the CPU lock in Studio.cpp; no LCD work is
// performed under that lock. Never clear the complete screen in this path.
static bool isExtensionPage(Page p) {
    return p==EXT_HUB || (p>=PROFILE_SELECT && p<=EXT_BP);
}

// Draw an opaque, fixed-height line only when its displayed text changes.
// Font0 at size 1 is 6x8 pixels. Clearing the line also removes trailing
// characters when a counter shrinks (e.g. after reset).
static void extensionLiveText(int x,int y,const char *text,uint16_t ink=white) {
    lcd.fillRect(x,y,320-x,8,bg);
    leftText(x,y,text,ink);
}

static void updateLegacyExtension(const View &v,const View &old) {
    char line[80];
    switch(page) {
        case EXT_MATRIX:
            if(v.dualMatrix){
                for(int r=0;r<8;++r) for(int c=0;c<16;++c){
                    uint8_t a=c<8?v.matrix[r]:v.matrix2[r], b=c<8?old.matrix[r]:old.matrix2[r];
                    if((a^b)&(128>>(c%8))) lcd.fillCircle(17+c*19,52+r*15,5,matrixInk(a&(128>>(c%8))));
                }
                break;
            }
            for(int r=0;r<8;++r) {
                uint8_t changed=v.matrix[r]^old.matrix[r];
                for(int c=0;c<8;++c) {
                    if(changed&(128>>c)) {
                        lcd.fillCircle(17+c*18,50+r*16,6,
                            matrixInk((v.matrix[r]&(128>>c))!=0));
                    }
                }
            }
            if(legacyActiveIndex(EXT_MATRIX)==5 && v.breakoutActive){
                if(v.digits[0]!=old.digits[0] || !old.breakoutActive)breakoutDigit(0,v.digits[0]);
                if(v.digits[4]!=old.digits[4] || !old.breakoutActive)breakoutDigit(1,v.digits[4]);
                if(v.digits[5]!=old.digits[5] || !old.breakoutActive)breakoutDigit(2,v.digits[5]);
            }
            if((legacyActiveIndex(EXT_MATRIX)==1 || legacyActiveIndex(EXT_MATRIX)==5) &&
               (v.pongScore!=old.pongScore || v.pongActive!=old.pongActive ||
                v.breakoutActive!=old.breakoutActive || v.breakoutLives!=old.breakoutLives ||
                v.breakoutState!=old.breakoutState)) matrixGameStatus(v);
            break;
        case EXT_RELAYS:
            for(int i=0;i<8;++i) {
                if((v.relays^old.relays)&(1<<i)) {
                    drawRetroRelay(i,(v.relays&(1<<i))!=0);
                }
            }
            if(v.relays!=old.relays) {
                lcd.fillRect(7,149,150,8,bg);
                formatIO(line,sizeof(line),"OUT81",v.relays);
                leftText(7,149,line,yellow);
            }
            if(v.inputs!=old.inputs) {
                lcd.fillRect(7,162,150,8,bg);
                formatIO(line,sizeof(line),"IN 83",v.inputs);
                leftText(7,162,line,yellow);
            }
            if(legacyActiveIndex(EXT_RELAYS)!=0)for(unsigned i=0;i<8;++i) {
                if((v.inputSwitches^old.inputSwitches)&(1u<<i))drawInputSwitch(i,(v.inputSwitches>>i)&1);
                if((v.inputPulses^old.inputPulses)&(1u<<i))drawInputPulse(i,(v.inputPulses>>i)&1);
            }
            break;
        case EXT_RTC:
            // Do not redraw on hundredths or on the hidden weekday register.
            if(memcmp(v.rtcRegs+1,old.rtcRegs+1,3)!=0 ||
               memcmp(v.rtcRegs+5,old.rtcRegs+5,3)!=0) {
                snprintf(line,sizeof(line),"%02X:%02X:%02X  %02X/%02X/20%02X",
                    v.rtcRegs[3],v.rtcRegs[2],v.rtcRegs[1],
                    v.rtcRegs[5],v.rtcRegs[6],v.rtcRegs[7]);
                lcd.fillRect(0,41,320,16,bg);
                label(160,49,line,2,yellow);
            }
            break;
        case EXT_ACIA:
            if(v.aciaControl!=old.aciaControl || v.aciaStatus!=old.aciaStatus) {
                snprintf(line,sizeof(line),"%02Xh : CR %02X  SR %02X",machine.hw.neoMode?0x4e:0x80,v.aciaControl,v.aciaStatus);
                extensionLiveText(7,53,line);
            }
            if(v.aciaRx!=old.aciaRx || v.aciaTx!=old.aciaTx) {
                snprintf(line,sizeof(line),"%02Xh : RX %lu  TX %lu",machine.hw.neoMode?0x4f:0x81,
                    (unsigned long)v.aciaRx,(unsigned long)v.aciaTx);
                extensionLiveText(7,70,line);
            }
            break;
        default:
            break; // RAM backup has no live data; actions mark the page dirty.
    }
}

static void updateScienceLive(const View &v,const View &old) {
    char line[80];
    switch(page) {
        case EXT_APU:
            if(v.scCommand!=old.scCommand) {
                snprintf(line,sizeof(line),"40h DATA  41h CMD/SR  CMD %02X",v.scCommand);
                extensionLiveText(7,77,line);
            }
            if(v.scCommand!=old.scCommand || ((v.scCount||v.apuBusy)!=(old.scCount||old.apuBusy))) {
                const auto timing=ScientificExtensions::referenceTiming(v.scCommand);
                if((v.scCount || v.apuBusy) && timing.maximum)
                    snprintf(line,sizeof(line),"AMD: %u-%u cycles",timing.minimum,timing.maximum);
                else snprintf(line,sizeof(line),"6C-6F : 16 bits | 76 : MUL H");
                extensionLiveText(7,139,line);
            }
            if(v.apuTimed!=old.apuTimed || v.apuBusy!=old.apuBusy){
                if(v.apuTimed)snprintf(line,sizeof(line),"BUSY %lu | WAIT logique",(unsigned long)v.apuBusy);
                else snprintf(line,sizeof(line),"2C-2F : 32 bits | 10-13 : FP");
                extensionLiveText(7,153,line);
            }
            if(v.scStatus!=old.scStatus || v.scDepth!=old.scDepth || v.scCount!=old.scCount) {
                snprintf(line,sizeof(line),tr("Statut %02X  Pile %u/16  Ops %lu","Status %02X  Stack %u/16  Ops %lu"),
                    v.scStatus,v.scDepth,(unsigned long)v.scCount);
                extensionLiveText(7,92,line);
            }
            if(v.scDepth!=old.scDepth || memcmp(v.scStack,old.scStack,v.scDepth)!=0) {
                char bytes[50]="";
                for(unsigned i=0;i<v.scDepth && i<16;++i) {
                    snprintf(bytes+3*i,sizeof(bytes)-3*i,"%02X ",v.scStack[i]);
                }
                extensionLiveText(7,121,bytes);
            }
            if(memcmp(v.scResult,old.scResult,2)!=0) {
                snprintf(line,sizeof(line),"5+7 ; RAM 2180h = %02X%02X",v.scResult[1],v.scResult[0]);
                extensionLiveText(7,169,line,yellow);
            }
            break;
        case EXT_MEM:
            // Refresh the current SRAM layout.
            if(v.scMemReads!=old.scMemReads || v.scMemWrites!=old.scMemWrites ||
               memcmp(v.scMem,old.scMem,2) || memcmp(v.scResult,old.scResult,2) ||
               v.halted!=old.halted || v.run!=old.run || v.contextChanged!=old.contextChanged || strcmp(v.context,old.context))
                memoryResults(v);
            break;
        case EXT_ALED:
            for(int i=0;i<8;++i) {
                uint16_t color=rgb(v.scRGB[i][0],v.scRGB[i][1],v.scRGB[i][2]);
                uint16_t before=rgb(old.scRGB[i][0],old.scRGB[i][1],old.scRGB[i][2]);
                if(color!=before)lcd.fillCircle(43+(i%4)*78,91+(i/4)*53,16,color);
            }
            if(v.scFrames!=old.scFrames || v.scLedCount!=old.scLedCount || v.scLedError!=old.scLedError) {
                snprintf(line,sizeof(line),tr("Trames %lu | erreurs %u","Frames %lu | errors %u"),(unsigned long)v.scFrames,v.scLedError);
                extensionLiveText(7,183,line);
            }
            break;
        case EXT_LCD:
            for(int row=0;row<(lcdWide?4:2);++row) {
                const int offsets[]={0,40,20,60};
                const int cols=lcdWide?20:16;
                if(v.scLcdOn!=old.scLcdOn || (v.scLcdOn && memcmp(v.scChars+offsets[row],old.scChars+offsets[row],cols)!=0))drawLCDRow(v,row);
            }
            if(v.scCursor!=old.scCursor || v.scLcdWrites!=old.scLcdWrites || v.scLcdOn!=old.scLcdOn) {
                snprintf(line,sizeof(line),tr("%lu caracteres | %s","%lu characters | %s"),(unsigned long)v.scLcdWrites,v.scLcdOn?"ON":"OFF");
                lcd.fillRect(7,183,210,8,bg);leftText(7,183,line);
            }
            break;
        default:
            break;
    }
}

static void updateAdvancedExtensionLive(const View &v,const View &old) {
    char line[80];
    switch(page) {
        case EXT_CF:
            if(v.cfMounted!=old.cfMounted || v.cfDirty!=old.cfDirty) {
                snprintf(line,sizeof(line),tr("4 Kio / 8 secteurs | %s %s","4 KiB / 8 sectors | %s %s"),
                    v.cfMounted?tr("MONTE","MOUNTED"):tr("ABSENT","MISSING"),v.cfDirty?tr("MODIFIE","MODIFIED"):"");
                extensionLiveText(7,110,line);
            }
            if(v.cfCommand!=old.cfCommand || v.cfStatus!=old.cfStatus ||
               v.cfError!=old.cfError || v.cfLba!=old.cfLba) {
                snprintf(line,sizeof(line),"CMD %02X SR %02X ERR %02X LBA %lu",
                    v.cfCommand,v.cfStatus,v.cfError,(unsigned long)v.cfLba);
                extensionLiveText(7,125,line);
            }
            if(v.cfTransfer!=old.cfTransfer || v.cfOffset!=old.cfOffset || v.cfRemaining!=old.cfRemaining) {
                snprintf(line,sizeof(line),"48-4Fh | %s %u/512 | N=%u",
                    v.cfTransfer==1?"RD":v.cfTransfer==2?"WR":v.cfTransfer==3?(v.cfCommand==0xe4?"BUF RD":"ID"):v.cfTransfer==4?"BUF WR":"IDLE",v.cfOffset,v.cfRemaining);
                extensionLiveText(7,140,line);
            }
            if(v.cfReads!=old.cfReads || v.cfWrites!=old.cfWrites || v.cfFirst!=old.cfFirst) {
                snprintf(line,sizeof(line),tr("Secteurs R %lu W %lu | octet0 %02X","Sectors R %lu W %lu | byte0 %02X"),
                    (unsigned long)v.cfReads,(unsigned long)v.cfWrites,v.cfFirst);
                extensionLiveText(7,155,line);
            }
            if(memcmp(v.scResult,old.scResult,2)!=0) {
                snprintf(line,sizeof(line),"RAM 2180/81 : %02X %02X",v.scResult[0],v.scResult[1]);
                extensionLiveText(7,170,line,yellow);
            }
            break;
        case EXT_CART:
            if(v.cartBanks!=old.cartBanks){
                snprintf(line,sizeof(line),tr("Lecture seule : %u banques de 8 Kio","Read-only: %u banks of 8 KiB"),v.cartBanks);
                extensionLiveText(7,112,line);
            }
            if(v.cartMounted!=old.cartMounted || v.cartBank!=old.cartBank || v.cartFirst!=old.cartFirst) {
                snprintf(line,sizeof(line),tr("%s | Banque %u | 6000 = %02X","%s | Bank %u | 6000 = %02X"),
                    v.cartMounted?tr("MONTEE","MOUNTED"):tr("ABSENTE","MISSING"),v.cartBank,v.cartFirst);
                extensionLiveText(7,142,line);
            }
            if(v.cartReads!=old.cartReads || memcmp(v.scResult,old.scResult,2)!=0) {
                snprintf(line,sizeof(line),tr("Lectures CPU %lu / resultat %02X %02X","CPU reads %lu / result %02X %02X"),
                    (unsigned long)v.cartReads,v.scResult[0],v.scResult[1]);
                extensionLiveText(7,159,line,yellow);
            }
            break;
        case EXT_BUS:
            for(unsigned i=0;i<6;++i) {
                bool visible=i<v.busCount, wasVisible=i<old.busCount;
                const auto &e=v.busEvents[i];
                const auto &before=old.busEvents[i];
                if(visible!=wasVisible || (visible &&
                   (e.address!=before.address || e.value!=before.value || e.kind!=before.kind))) {
                    if(visible) {
                        snprintf(line,sizeof(line),"%s  %04X : %02X",busNames[e.kind],e.address,e.value);
                    } else line[0]=0;
                    extensionLiveText(12,104+i*12,line);
                }
            }
            if(v.busCount!=old.busCount) {
                snprintf(line,sizeof(line),tr("Bus logique (dernier en haut) %u/64","Logic bus (newest at top) %u/64"),v.busCount);
                extensionLiveText(7,178,line,yellow);
            }
            break;
        case EXT_CPU:
            if(v.pc!=old.pc || v.sp!=old.sp || v.a!=old.a || v.f!=old.f) {
                snprintf(line,sizeof(line),"PC %04X SP %04X AF %02X%02X",v.pc,v.sp,v.a,v.f);
                extensionLiveText(7,77,line);
            }
            if(v.b!=old.b || v.c!=old.c || v.d!=old.d || v.e!=old.e || v.h!=old.h || v.l!=old.l) {
                snprintf(line,sizeof(line),"BC %02X%02X DE %02X%02X HL %02X%02X",v.b,v.c,v.d,v.e,v.h,v.l);
                extensionLiveText(7,92,line);
            }
            if(v.im!=old.im || v.iff1!=old.iff1 || v.iff2!=old.iff2 || v.halted!=old.halted || v.run!=old.run) {
                snprintf(line,sizeof(line),"IM %u IFF %u/%u | %s",
                    v.im,v.iff1,v.iff2,v.halted?"HALT":v.run?"RUN":"STOP");
                extensionLiveText(7,107,line);
            }
            if(v.targetHz/1000!=old.targetHz/1000 || v.hz/1000!=old.hz/1000) {
                if (!v.targetHz) snprintf(line,sizeof(line),tr("MAX | mesure %lu kHz","MAX | measured %lu kHz"),(unsigned long)(v.hz/1000));
                else snprintf(line,sizeof(line),tr("Cible %lu kHz | mesure %lu kHz","Target %lu kHz | measured %lu kHz"),
                    (unsigned long)(v.targetHz/1000),(unsigned long)(v.hz/1000));
                extensionLiveText(7,122,line);
            }
            break;
        case EXT_BP:
            if(v.slotsUsed!=old.slotsUsed) {
                snprintf(line,sizeof(line),tr("Fond de panier virtuel   %u/6 slots","Virtual backplane   %u/6 slots"),v.slotsUsed);
                extensionLiveText(7,165,line,yellow);
            }
            for(unsigned i=0;i<6;++i) {
                if(v.slots[i]!=old.slots[i]) {
                    snprintf(line,sizeof(line),"%u : %s",i+1,slotNames[v.slots[i]]);
                    button(5+(i%2)*157,47+(i/2)*38,153,33,line,v.slots[i]?green:panelColor);
                }
            }
            break;
        default:
            break;
    }
}

static void updateExtensionLive(const View &v,const View &old) {
    lcd.startWrite();
    if(legacyPicker || extensionInputOpen){lcd.endWrite();return;}
    if(v.run!=old.run || (!v.run && v.halted!=old.halted))headerStatus(v);
    if(extensionWorkbench(page)){
        if(v.run!=old.run || v.halted!=old.halted)drawExtensionActions(v);
        if(v.contextSize!=old.contextSize || v.contextChanged!=old.contextChanged || strcmp(v.context,old.context))drawExtensionProgram(v);
    }
    // Profile selection, installation/removal, catalog pagination and notices
    // are explicit UI actions which set dirty. They are drawn once by render().
    if(page>=EXT_MATRIX && page<=EXT_ACIA)updateLegacyExtension(v,old);
    else if(page>=EXT_APU && page<=EXT_LCD)updateScienceLive(v,old);
    else if(page>=EXT_CF && page<=EXT_BP)updateAdvancedExtensionLive(v,old);
    lcd.endWrite();
}
