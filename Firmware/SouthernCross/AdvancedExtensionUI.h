#pragma once
#include "AdvancedDemos.h"
#include <stdlib.h>

static constexpr const char *slotNames[]={"LIBRE","SC-6850","SC-APU","SC-MEM","SC-ALED","SC-LCD","SC-CF","SC-GBCART","SC-DEBUG"};
static constexpr const char *busNames[]={"MEM RD","MEM WR","IO RD","IO WR"};
static char advNotice[80]="Modele de laboratoire, non certifie PCB";
static const char *diskPath="/SouthernCross/MEDIA/CF_DEMO.img";
static unsigned cfMediaIndex=0;
static void cfMediaPath(char *path,size_t size) {
    if(!cfMediaIndex)snprintf(path,size,"%s",diskPath);
    else snprintf(path,size,"/SouthernCross/MEDIA/CF_SAVE%02u.img",cfMediaIndex);
}
static void nextCFMedia() {
    if(!sdOK)return;
    for(unsigned i=0;i<100;++i){
        cfMediaIndex=(cfMediaIndex+1)%100;
        char path[80];cfMediaPath(path,sizeof(path));
        if(!cfMediaIndex || SD_MMC.exists(path))break;
    }
    char path[80];cfMediaPath(path,sizeof(path));
    snprintf(advNotice,sizeof(advNotice),"%s",strrchr(path,'/')+1);dirty=true;
}
static const char *cartPath="/SouthernCross/MEDIA/CART_DEMO.bin";
static void advMessage(const char *text) {
    snprintf(advNotice,sizeof(advNotice),"%s",text);
    dirty=true;
}
static bool advancedReady(unsigned n) {
    return n==3 || (machine.hw.aciaEnabled && !(n==0 && machine.hw.neoMode) && (machine.hw.advanced.enabled&(1u<<n)));
}
static void mountAdvancedMedia(bool disk) {
    takeCPU();
    bool allowed=!running && advancedReady(disk?0:1) && (!disk || (!machine.hw.advanced.diskDirty && !machine.hw.advanced.transfer));
    giveCPU();
    if(!allowed){advMessage("STOP / installer; sauver CF modifiee");return;}
    if(!sdOK){advMessage("SD absente; installer les fichiers MEDIA");return;}
    if(sdTransactionPending()){advMessage(tr("Recuperation SD requise","SD recovery required"));return;}
    char selected[80];cfMediaPath(selected,sizeof(selected));
    if(!readableSDPath(disk?selected:cartPath)){advMessage(tr("Image SD en recuperation","SD image awaiting recovery"));return;}
    File f=SD_MMC.open(disk?selected:cartPath,FILE_READ);
    size_t size=f?f.size():0;
    bool lengthOK=disk?size==AdvancedExtensions::DiskSize:
        AdvancedExtensions::validCartSize(size);
    auto tmpBuffer=makeScratch<uint8_t>(lengthOK?size:0);
    uint8_t *tmp=tmpBuffer.get();
    bool ok=lengthOK && tmp && f && !f.isDirectory() && f.read(tmp,size)==size && f.size()==size;
    if(f)f.close();
    takeCPU();
    if(ok && !running && advancedReady(disk?0:1)){
        auto &a=machine.hw.advanced;
        ok=disk?(!a.transfer && a.mountDisk(tmp,size)):a.mountCart(tmp,size);
    }else ok=false;
    giveCPU();
    advMessage(ok?tr("Image SD montee","SD image mounted"):tr("Echec image (taille/memoire/SD)","Image failed (size/memory/SD)"));
}
static void saveAdvancedDisk() {
    takeCPU();
    auto &a=machine.hw.advanced;
    bool allowed=!running && advancedReady(0) && a.diskMounted && !a.transfer;
    giveCPU();
    if(!allowed || !sdOK){advMessage("STOP / CF montee / SD, sans transfert");return;}
    // CPU is stopped. Copy a bounded snapshot, no SD I/O under CPU lock.
    uint8_t *tmp=static_cast<uint8_t*>(malloc(AdvancedExtensions::DiskSize));
    if(!tmp){advMessage("Memoire insuffisante");return;}
    takeCPU();memcpy(tmp,a.disk,AdvancedExtensions::DiskSize);giveCPU();
    char path[80]="";bool found=false;
    for(unsigned i=1;i<=99;++i){
        snprintf(path,sizeof(path),"/SouthernCross/MEDIA/CF_SAVE%02u.img",i);
        if(newSDPathAvailable(path)){found=true;break;}
    }
    bool ok=found && saveNewVerifiedSD(path,tmp,AdvancedExtensions::DiskSize);
    takeCPU();if(ok && !memcmp(tmp,a.disk,AdvancedExtensions::DiskSize))a.diskDirty=false;giveCPU();free(tmp);
    if(ok){snprintf(advNotice,sizeof(advNotice),"Sauve / verifie : %s",strrchr(path,'/')+1);dirty=true;}
    else advMessage("Echec copie; modifications RAM conservees");
}
static void loadAdvancedDemo(unsigned n) {
    takeCPU();auto &a=machine.hw.advanced;
    bool ok=advancedReady(n) && (n!=0 || (a.diskMounted && !a.transfer)) && (n!=1 || a.cartMounted);
    if(ok){
        if(running)toggleRun();
        resetMachine();running=false;
        auto d=advancedDemos[n];memcpy(machine.hw.ram+0x100,d.bytes,d.length);
        machine.cpu.pc=0x2100;machine.cpu.sp=userStack();
        labEntry=labAsmPC=labDisAddress=0x2100;memoryAddress=0x2180;
        fileAddress=0x2100;fileLength=d.length;labAsmPreview=false;workshopLoaded=true;
        const char *names[]={"SC-CF : sector test","SC-CART : bank test","SC-BUS : bus test","SC-CPU : arithmetic"};
        identifyProgram(names[n],0x2100,d.length);
    }
    giveCPU();if(ok){captureDemo(advancedDemos[n].bytes,advancedDemos[n].length);resetSerialSession();}
    advMessage(ok?"Demo chargee 2100h; RUN ou STEP":"STOP, installer, monter le media");
}
static void drawAdvancedExtension(const View &v) {
    const unsigned n=page-EXT_CF;
    header(modernCards[n+4],v);
    char line[80];
    if(n==4){
        snprintf(line,sizeof(line),tr("Fond de panier virtuel   %u/6 slots","Virtual backplane   %u/6 slots"),v.slotsUsed);leftText(7,165,line,yellow);
        for(unsigned i=0;i<6;++i){
            snprintf(line,sizeof(line),"%u : %s",i+1,interfaceCaption(slotNames[v.slots[i]],english));
            button(5+(i%2)*157,47+(i/2)*38,153,33,line,v.slots[i]?green:panelColor);
        }
        
        leftText(7,180,machine.hw.neoMode?"SCNEO 4E/4F : CF incompatible":"ACIA reserve 80/81h en Extended",muted);
        homeBar("CARTES",v.run?"STOP":"RUN","PROFILS");return;
    }
    if(n<3){

        bool active=v.advEnabled&(1u<<n);
        button(5,42,151,27,active?"RETIRER":v.acia?"INSTALLER":"EXT + INSTALL",active?green:panelColor);
        leftText(170,52,tr("Modele virtuel","Virtual model"),muted);
    }
    if(n==0){
        char media[80];cfMediaPath(media,sizeof(media));
        button(5,74,116,29,strrchr(media,'/')+1);button(124,74,32,29,">");
        button(164,74,151,29,"SAUVER COPIE");
        snprintf(line,sizeof(line),tr("4 Kio / 8 secteurs | %s %s","4 KiB / 8 sectors | %s %s"),v.cfMounted?tr("MONTE","MOUNTED"):tr("ABSENT","MISSING"),v.cfDirty?tr("MODIFIE","MODIFIED"):"");leftText(7,110,line);
        snprintf(line,sizeof(line),"CMD %02X SR %02X ERR %02X LBA %lu",v.cfCommand,v.cfStatus,v.cfError,(unsigned long)v.cfLba);leftText(7,125,line);
        snprintf(line,sizeof(line),"48-4Fh | %s %u/512 | N=%u",v.cfTransfer==1?"RD":v.cfTransfer==2?"WR":v.cfTransfer==3?(v.cfCommand==0xe4?"BUF RD":"ID"):v.cfTransfer==4?"BUF WR":"IDLE",v.cfOffset,v.cfRemaining);leftText(7,140,line);
        snprintf(line,sizeof(line),tr("Secteurs R %lu W %lu | octet0 %02X","Sectors R %lu W %lu | byte0 %02X"),(unsigned long)v.cfReads,(unsigned long)v.cfWrites,v.cfFirst);leftText(7,155,line);
        snprintf(line,sizeof(line),"RAM 2180/81 : %02X %02X",v.scResult[0],v.scResult[1]);leftText(7,170,line,yellow);
    }else if(n==1){
        button(5,74,310,29,"MONTER CARTOUCHE SD");
        snprintf(line,sizeof(line),tr("Lecture seule : %u banques de 8 Kio","Read-only: %u banks of 8 KiB"),v.cartBanks);leftText(7,112,line);
        leftText(7,127,tr("50h banque, 51h nombre, 6000-7FFF","50h bank, 51h count, 6000-7FFF"));
        snprintf(line,sizeof(line),tr("%s | Banque %u | 6000 = %02X","%s | Bank %u | 6000 = %02X"),v.cartMounted?tr("MONTEE","MOUNTED"):tr("ABSENTE","MISSING"),v.cartBank,v.cartFirst);leftText(7,142,line);
        snprintf(line,sizeof(line),tr("Lectures CPU %lu / resultat %02X %02X","CPU reads %lu / result %02X %02X"),(unsigned long)v.cartReads,v.scResult[0],v.scResult[1]);leftText(7,159,line,yellow);
    }else if(n==2){
        button(5,74,151,24,v.busIO?"FILTRE : I/O":"FILTRE : TOUT");button(164,74,151,24,"EFFACER TRACE");
        for(unsigned i=0;i<6 && i<v.busCount;++i){auto e=v.busEvents[i];snprintf(line,sizeof(line),"%s  %04X : %02X",busNames[e.kind],e.address,e.value);leftText(12,104+i*12,line);}
        snprintf(line,sizeof(line),tr("Bus logique (dernier en haut) %u/64","Logic bus (newest at top) %u/64"),v.busCount);leftText(7,178,line,yellow);
    }else{
        leftText(7,28,tr("Banc CPU : un seul Z80 / map SBC","CPU bench: one Z80 / SBC map"),yellow);
        button(164,42,151,27,"STEP");
        snprintf(line,sizeof(line),"PC %04X SP %04X AF %02X%02X",v.pc,v.sp,v.a,v.f);leftText(7,77,line);
        snprintf(line,sizeof(line),"BC %02X%02X DE %02X%02X HL %02X%02X",v.b,v.c,v.d,v.e,v.h,v.l);leftText(7,92,line);
        snprintf(line,sizeof(line),"IM %u IFF %u/%u | %s",v.im,v.iff1,v.iff2,v.halted?"HALT":v.run?"RUN":"STOP");leftText(7,107,line);
        if (!v.targetHz) snprintf(line,sizeof(line),tr("MAX | mesure %lu kHz","MAX | measured %lu kHz"),(unsigned long)(v.hz/1000));
                else snprintf(line,sizeof(line),tr("Cible %lu kHz | mesure %lu kHz","Target %lu kHz | measured %lu kHz"),(unsigned long)(v.targetHz/1000),(unsigned long)(v.hz/1000));leftText(7,122,line);
        const char *speeds[]={"1 MHz","2 MHz","4 MHz","6 MHz","8 MHz","MAX"};
        const uint32_t values[]={1000000,2000000,4000000,6000000,8000000,0};
        for (unsigned i=0;i<6;++i) {
            button(5+(i%3)*105,140+(i/3)*25,99,23,speeds[i],v.targetHz==values[i]?green:panelColor);
        }
    }
    leftText(7,192,advNotice,muted);homeBar("CARTES",v.run?"STOP":"RUN","DEBUG");
}
static void handleAdvancedExtensionTap(int x,int y) {
    unsigned n=page-EXT_CF;
    if(y>=207){
        if(x<80)go(HOME);else if(x<160)go(EXT_CATALOG);
        else if(x<240){if(n==4){takeCPU();toggleRun();giveCPU();dirty=true;}else if(!runPreparedExtension(page))advMessage(tr("Charger la demo avant RUN","Load demo before RUN"));}
        else if(n==4)openHardwareSetup();else go(LISTING);
        return;
    }
    if(n==4){
        if(y>=47 && y<161 && (y-47)%38<33){
            unsigned slot=(y-47)/38*2+(x>=160);takeCPU();uint8_t id=machine.hw.slot(slot);giveCPU();
            if(id==1)go(EXT_ACIA);else if(id>=2 && id<=5)go(static_cast<Page>(EXT_APU+id-2));
            else if(id>=6)go(static_cast<Page>(EXT_CF+id-6));else go(EXT_CATALOG);
        }
        return;
    }
    if(y>=42 && y<69){
        if(n==3){
            if(x<160){if(smartEnsure(page,false,80,55))loadAdvancedDemo(n);}
            else {takeCPU();bool ready=extensionProgramReady(page);
                if(ready && !running && !machine.cpu.halted)machine.step();giveCPU();
                if(!ready)advMessage(tr("Charger la demo CPU","Load CPU demo"));else dirty=true;}
            return;
        }
        if(x>=160){
            if(!smartEnsure(page,false,240,55))return;
            if(n==0 && !machine.hw.advanced.diskMounted)mountAdvancedMedia(true);
            if(n==1 && !machine.hw.advanced.cartMounted)mountAdvancedMedia(false);
            if((n==0&&!machine.hw.advanced.diskMounted)||(n==1&&!machine.hw.advanced.cartMounted))return;
            loadAdvancedDemo(n);return;
        }
        if(!(advancedEnabledNow()&(1u<<n))){smartEnsure(page,false,-1,-1);return;}
        takeCPU();if(running)toggleRun();bool ok=machine.hw.toggleCard(n+6);if(ok && demoPage==page)demoPage=HOME;giveCPU();
        advMessage(ok?"Configuration modifiee":"STOP / Extended / slot libre / CF sauvee");return;
    }
    if(n==0 && y>=74 && y<103){if(x<124){if(smartEnsure(page,false,80,87))mountAdvancedMedia(true);}else if(x<160)nextCFMedia();else saveAdvancedDisk();return;}
    if(n==1 && y>=74 && y<103){if(smartEnsure(page,false,160,87))mountAdvancedMedia(false);return;}
    if(n==2 && y>=74 && y<98){takeCPU();if(x<160)machine.hw.advanced.ioOnly=!machine.hw.advanced.ioOnly;machine.hw.advanced.clearTrace();giveCPU();dirty=true;return;}
    if(n==3 && y>=140 && y<190){
        const uint32_t values[]={1000000,2000000,4000000,6000000,8000000,0};
        unsigned index=(y>=165?3:0)+(x<106?0:x<212?1:2);
        takeCPU();rate=values[index];++clockEpoch;giveCPU();dirty=true;
    }
}
