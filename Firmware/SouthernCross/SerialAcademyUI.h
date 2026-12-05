#pragma once
#include "SerialAcademy.h"

static unsigned academyIndex=0, academyStep=0;
// 0 catalog, 1 boot, 2 ready, 3 waiting, 4 success, 5 failure.
static unsigned academyPhase=0;
static bool academyActive=false, academyAuto=false;
static uint8_t academyBackup[Hardware::Size];
static uint32_t academyRate=4000000, academyDeadline=0, academyNextAt=0, academyPortBefore=0;
static char academyOutput[1024]{};
static size_t academyOutputSize=0;
static char academyNotice[80]="Choisir un exercice";
static const char *academyGroups[]={"Decouverte","Memoire","Calcul Z80","CPU / flags","Communication"};
static bool academyCategoryView=false;
static const char *academyGroupTitle(unsigned group){return machine.hw.neoMode?"SCNEO 1.0":interfaceCaption(academyGroups[group],english);}

static unsigned activeSerialLessonCount() {
    return machine.hw.neoMode ? sizeof(neoLessons)/sizeof(neoLessons[0]) : serialLessonCount;
}
static const SerialLesson &activeSerialLesson(unsigned index) {
    return machine.hw.neoMode ? neoLessons[index % activeSerialLessonCount()] : serialLessons[index % serialLessonCount];
}
static bool serialAcademySupported() {
    return (selectedROM==5 || machine.hw.neoMode) && machine.serial.enabled;
}
static void academyCapture(char c) {
    if(academyActive && academyPhase==3 && c && academyOutputSize+1<sizeof(academyOutput)) {
        academyOutput[academyOutputSize++]=c;
        academyOutput[academyOutputSize]=0;
    }
}
static void academyLeave() {
    if(!academyActive)return;
    takeCPU();
    memcpy(machine.hw.ram,academyBackup,sizeof(academyBackup));
    rate=academyRate;
    resetMachine();
    running=false;
    giveCPU();
    academyActive=academyAuto=false;
    academyPhase=academyStep=serialStartPhase=0;
    serialReady=false;terminal.clear();terminalOffset=0;
    snprintf(serialNotice,sizeof(serialNotice),tr("RAM restauree; DEMARRER pour repartir","RAM restored; START to restart"));
    snprintf(academyNotice,sizeof(academyNotice),tr("RAM restauree; CPU STOP apres RESET","RAM restored; CPU STOP after RESET"));
}
static void academyStart(unsigned index) {
    if(index>=activeSerialLessonCount() || guideActive)return;
    if(!serialAcademySupported()){snprintf(academyNotice,sizeof(academyNotice),tr("ROM 1.8 / SCNEO requise","ROM 1.8 / SCNEO required"));dirty=true;return;}
    if(academyActive)academyLeave();
    takeCPU();
    memcpy(academyBackup,machine.hw.ram,sizeof(academyBackup));
    academyRate=rate;
    memset(machine.hw.ram+0x100,0,0x20);
    giveCPU();
    academyIndex=index;academyStep=0;academyPhase=1;academyActive=true;academyAuto=false;
    academyDeadline=millis()+30000;
    snprintf(academyNotice,sizeof(academyNotice),tr("Demarrage reel du moniteur...","Starting real monitor..."));
    startSerialMonitor();dirty=true;
}
static void academyAdvance() {
    ++academyStep;
    academyPhase=academyStep==activeSerialLesson(academyIndex).count?4:2;
    academyNextAt=millis()+900;
    snprintf(academyNotice,sizeof(academyNotice),"%s",academyPhase==4?tr("REUSSI : controles Z80 valides","PASS: Z80 checks verified"):tr("Etape validee. Continuer.","Step passed. Continue."));
    dirty=true;
}
static void academySend() {
    if(academyPhase!=2 || !serialReady)return;
    const auto &s=activeSerialLesson(academyIndex).steps[academyStep];
    academyOutputSize=0;academyOutput[0]=0;
    takeCPU();academyPortBefore=machine.hw.portWrites[7];giveCPU();
    if(s.kind==SerialCheck::Reject) {
        static char rejected[SerialBridge::Capacity];size_t used=0;
        if(terminal.prompt() && !scHexTransfer(s.input,rejected,sizeof(rejected),used))academyAdvance();
        else {academyPhase=5;snprintf(academyNotice,sizeof(academyNotice),tr("ECHEC : HEX invalide accepte","FAIL: invalid HEX accepted"));}
        dirty=true;return;
    }
    bool ok=s.kind==SerialCheck::Hex?sendSerialHex(s.input):sendSerial(s.input,strlen(s.input));
    if(ok){academyPhase=3;academyDeadline=millis()+20000;snprintf(academyNotice,sizeof(academyNotice),tr("Attente de la reponse Z80...","Waiting for Z80 response..."));}
    else {academyPhase=5;snprintf(academyNotice,sizeof(academyNotice),tr("ECHEC : envoi refuse","FAIL: send rejected"));}
    dirty=true;
}
static void academyTick() {
    if(!academyActive)return;
    if(academyPhase==1 && serialReady && terminal.prompt()) {
        academyPhase=2;academyNextAt=millis()+900;
        snprintf(academyNotice,sizeof(academyNotice),tr("Invite > recue. Envoyer la commande.","Prompt > received. Send command."));dirty=true;
    } else if(academyPhase==3) {
        const auto &s=activeSerialLesson(academyIndex).steps[academyStep];
        bool exit=s.kind==SerialCheck::Exit;
        if((exit?!serialReady:serialReady) && strstr(academyOutput,s.output) && terminal.prompt()==s.prompt) {
            takeCPU();
            bool ok=(!s.address || machine.hw.read(s.address)==s.value) &&
                (s.kind!=SerialCheck::Toggle || machine.hw.portWrites[7]>academyPortBefore) &&
                (s.kind!=SerialCheck::Transport || (machine.hw.aciaEnabled ? (machine.hw.acia.rxCount && machine.hw.acia.txCount) : (machine.serial.received && machine.serial.transmitted)));
            giveCPU();
            if(ok)academyAdvance();
            else {academyPhase=5;snprintf(academyNotice,sizeof(academyNotice),tr("ECHEC : etat RAM / I/O inattendu","FAIL: unexpected RAM / I/O state"));dirty=true;}
        }
    }
    if((academyPhase==1||academyPhase==3) && int32_t(millis()-academyDeadline)>=0) {
        academyPhase=5;academyAuto=false;
        snprintf(academyNotice,sizeof(academyNotice),tr("ECHEC : delai depasse; recommencer","FAIL: timeout; retry"));dirty=true;
    }
    if(academyPhase==2 && academyAuto && int32_t(millis()-academyNextAt)>=0)academySend();
}
static void academyCommand(char *out,size_t cap) {
    if(academyPhase!=2 && academyPhase!=3){snprintf(out,cap,"-");return;}
    const auto &s=activeSerialLesson(academyIndex).steps[academyStep];
    if(s.kind==SerialCheck::Hex||s.kind==SerialCheck::Reject){snprintf(out,cap,"I + Intel HEX%s",s.kind==SerialCheck::Reject?" (invalide)":"");return;}
    size_t n=0;
    for(const char *p=s.input;*p && n+6<cap;++p) {
        const char *word=*p==27?" ESC":*p=='\r'?" CR":*p==' '?"SPACE":nullptr;
        if(word){size_t len=strlen(word);memcpy(out+n,word,len);n+=len;}
        else out[n++]=*p;
    }
    out[n]=0;
}
static void drawAcademyTerminal() {
    lcd.fillRect(4,89,312,77,TFT_BLACK);
    int count = terminal.size() > 7 ? 7 : terminal.size();
    for (int i = 0; i < count; ++i)
        serialText(4, 91 + i * 10, 312, 10, terminal.line(count - 1 - i), serialInk(), TFT_BLACK);
    serialRefreshPending=false;
}
static void drawAcademy(const View &v) {
    serialRefreshPending=false;
    header(tr("ACADEMIE SERIE","SERIAL ACADEMY"),v);
    if(!academyActive) {
        char line[64];academyIndex%=activeSerialLessonCount();unsigned group=academyIndex/5;
        if(academyCategoryView){
            leftText(6,27,tr("Choisir une famille d'exercices","Choose a lesson category"),yellow);
            for(unsigned i=0;i<activeSerialLessonCount()/5;++i)button(5+(i%2)*155,43+(i/2)*50,150,46,academyGroupTitle(i),i==group?green:panelColor);
            button(5,207,310,30,tr("Retour liste","Back to list"));return;
        }
        snprintf(line,sizeof(line),"%s >  | %s",academyGroupTitle(group),v.acia?"ACIA":"ORIG");button(5,25,310,23,line,panelColor);
        for(unsigned i=0;i<5;++i){unsigned k=group*5+i;snprintf(line,sizeof(line),"%02u  %s",k+1,interfaceCaption(activeSerialLesson(k).title,english));button(5,51+i*25,310,23,line,k==academyIndex?green:panelColor);}
        leftText(6,181,tr("RAM sauvegardee; RESET CPU au depart","RAM backed up; CPU reset at start"),muted);
        leftText(6,193,serialAcademySupported()?tr("Choisir une ligne pour commencer","Select a lesson to start"):tr("ROM 1.8 / SCNEO requise","ROM 1.8 / SCNEO required"),serialAcademySupported()?muted:yellow);
        homeBar(tr("PREC.","PREV."),tr("SUIV.","NEXT"),"TERMINAL");return;
    }
    const auto &l=activeSerialLesson(academyIndex);char line[64];
    snprintf(line,sizeof(line),"%02u/%u %s",academyIndex+1,activeSerialLessonCount(),interfaceCaption(l.title,english));leftText(6,27,line,yellow);
    snprintf(line,sizeof(line),tr("%s | Etapes %u/%u","%s | Steps %u/%u"),machine.hw.neoMode?"SCNEO":v.acia?"ACIA":"ORIG",academyStep,l.count);leftText(6,40,line,muted);
    lcd.fillRect(6,53,308,4,panelColor);lcd.fillRect(6,53,308*academyStep/l.count,4,green);
    if(academyPhase==2||academyPhase==3){academyCommand(line,sizeof(line));leftText(6,62,line,yellow);leftText(6,75,l.steps[academyStep].hint);}
    else leftText(6,66,academyPhase==4?tr("Exercice termine","Lesson completed"):academyPhase==5?tr("Verification non validee","Check failed"):tr("Initialisation du moniteur","Starting monitor"));
    drawAcademyTerminal();
    leftText(6,173,academyNotice,academyPhase==5?yellow:white);
    leftText(6,186,tr("Quitter : restaure RAM, CPU STOP","Exit: restore RAM, CPU STOP"),muted);
    button(3,207,76,30,tr("QUITTER","EXIT"),panelColor);
    button(83,207,76,30,academyPhase>=4?tr("REFAIRE","RETRY"):tr("ENVOYER","SEND"),academyPhase==2||academyPhase>=4?green:panelColor);
    button(163,207,76,30,academyAuto?"PAUSE":"DEMO",academyAuto?yellow:blue,1,academyAuto?TFT_BLACK:white);
    button(243,207,74,30,tr("LISTE","LIST"));
}
static void handleAcademyTap(int x,int y) {
    if(!academyActive){
        if(academyCategoryView){
            if(y>=207){academyCategoryView=false;dirty=true;return;}
            if(x>=5&&x<315&&y>=43&&y<193&&(y-43)%50<46){unsigned group=(y-43)/50*2+(x-5)/155;if(group<activeSerialLessonCount()/5){academyIndex=group*5;academyCategoryView=false;dirty=true;}}
            return;
        }
        if(y>=25&&y<48){academyCategoryView=true;dirty=true;return;}
        if(y>=51&&y<176&&(y-51)%25<23){academyStart((academyIndex%activeSerialLessonCount())/5*5+(y-51)/25);return;}
        if(y>=207){if(x<80)go(HOME);else if(x<160)academyIndex=(academyIndex+activeSerialLessonCount()-5)%activeSerialLessonCount();else if(x<240)academyIndex=(academyIndex+5)%activeSerialLessonCount();else go(SERIAL_MONITOR);dirty=true;}
        return;
    }
    if(y<207)return;
    if(x<80)go(SERIAL_MONITOR);
    else if(x<160){if(academyPhase>=4)academyStart(academyIndex);else academySend();}
    else if(x<240){academyAuto=!academyAuto;academyNextAt=millis()+900;dirty=true;}
    else {academyLeave();dirty=true;}
}
static void drawSerialReference(const View &v) {
    header(machine.hw.neoMode?tr("COMMANDES SCNEO 1.0","SCNEO 1.0 COMMANDS"):tr("COMMANDES SC 1.8","SC 1.8 COMMANDS"),v);
    static const char *lines[]={"H          Aide native","D AAAA     Lire 16 octets","SPACE      Bloc suivant (D)","M AAAA DD  Modifier, adresse +1","G AAAA CR  Executer; RET revient","I          Recevoir Intel HEX","T          OUT 87h; latch non emule","X          Quitter vers clavier","ESC        Annuler / quitter D ou M","ENTREE     Valider G et D (CR)","1.9 : S/R/L/B non natifs en 1.8","Studio : STEP / REG / DIS / BP"};
    static const char *en[]={"H          Native help","D AAAA     Read 16 bytes","SPACE      Next block (D)","M AAAA DD  Modify, address +1","G AAAA CR  Execute; RET returns","I          Receive Intel HEX","T          OUT 87h; latch not emulated","X          Return to keypad","ESC        Cancel / exit D or M","ENTER      Confirm G and D (CR)","1.9: S/R/L/B not native in 1.8","Studio: STEP / REG / DIS / BP"};
    for(unsigned i=0;i<sizeof(lines)/sizeof(lines[0]);++i) {
        const char *line=english?en[i]:lines[i];
        if(machine.hw.neoMode) {
            static const char *neoFR[]={"H          Aide native","D AAAA     Afficher donnees","M AAAA     Modifier donnees","G AAAA     Executer","I          Recevoir Intel HEX","T          Basculer pas a pas","X          Quitter vers clavier","ACIA 4E/4F : IRQ IM1","RAM user : 2000-37FF","T : latch materiel non emule","Studio : STEP / REG / DIS / BP",""};
            static const char *neoEN[]={"H          Native help","D AAAA     Display data","M AAAA     Modify data","G AAAA     Execute","I          Receive Intel HEX","T          Toggle single stepper","X          Return to keypad","ACIA 4E/4F: IM1 IRQ","User RAM: 2000-37FF","T: hardware latch not emulated","Studio: STEP / REG / DIS / BP",""};
            line=english?neoEN[i]:neoFR[i];
        }
        leftText(6,27+i*13,line,i>=10?yellow:white);
    }
    button(5,184,153,19,tr("COULEUR CRT","CRT COLOR"));
    leftText(168,190,"HEX = I + DEMO",muted);
    homeBar("TERMINAL",tr("EXERCICES","LESSONS"),tr("OUTILS","TOOLS"));
}
static void handleSerialReferenceTap(int x,int y) {
    if(y>=207)go(x<80?HOME:x<160?SERIAL_MONITOR:x<240?SERIAL_ACADEMY:ADV_DEBUG);
    else if(y>=184 && y<203 && x<160){serialPhosphor=(serialPhosphor+1)%3;saveTerminalPrefs();dirty=true;}
}
