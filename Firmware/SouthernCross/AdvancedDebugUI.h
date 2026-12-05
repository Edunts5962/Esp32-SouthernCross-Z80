#pragma once
// Guided inspector: four tools and a separate landing page. CPU data is
// copied before painting; freezing the view never changes CPU execution.
static unsigned advancedTab = 0, traceOffset = 0;
static bool advancedFromSerial = false;
static bool advancedFrozen = false, advancedExpert = false, advancedHelp = false;
static bool advancedDemoPending=false;
static char advancedDemoNotice[100]{};
static char inspectorCache[16][80]{};
static uint16_t inspectorInk[16]{};
static unsigned inspectorRow = 0;
static int inspectorX[16]{}, inspectorY[16]{};
static bool inspectorRecordShown=false;
static bool inspectorForce = true;
static constexpr unsigned inspectorPageSize = 5;
static const char *inspectorName(unsigned tab) {
    switch(tab) {
        case 0: return tr("Historique", "History");
        case 1: return tr("Pile et appels", "Stack and calls");
        case 2: return tr("Entrees / sorties", "Input / output");
        case 3: return tr("Interruptions", "Interrupts");
        default: return tr("Outils de debogage", "Debugging tools");
    }
}
static const char *inspectorPortName(uint16_t address, const View &v) {
    const uint8_t p = uint8_t(address);
    // These are logical emulator assignments, not a claim about all hardware revisions.
    if(p == 0x4e && v.acia && v.neo) return "ACIA SR/CR";
    if(p == 0x4f && v.acia && v.neo) return "ACIA DATA";
    if((v.scEnabled & ScientificExtensions::APU) && p>=0x40 && p<=0x41) return p==0x40?"APU DATA":"APU CMD/SR";
    if((v.scEnabled & ScientificExtensions::ALED) && p>=0x42 && p<=0x43) return "SC-ALED";
    if((v.scEnabled & ScientificExtensions::LCD) && p>=0x44 && p<=0x45) return "SC-LCD";
    if((v.advEnabled & AdvancedExtensions::CF) && p>=0x48 && p<=0x4f) return "SC-CF";
    if((v.advEnabled & AdvancedExtensions::CART) && p>=0x50 && p<=0x51) return "SC-GBCART";
    if(p >= 0x80 && p <= 0xBF) {
        switch(p & 7) {
            case 0: return v.acia && !v.neo ? "ACIA SR/CR" : v.legacyIO?tr("Matrice X", "Matrix X"):tr("IO inactive", "I/O disabled");
            case 1: return v.acia && !v.neo ? "ACIA DATA" : !v.legacyIO?tr("IO inactive", "I/O disabled"): v.dualMatrix ? tr("Matrice 2 X", "Matrix 2 X") : tr("Relais", "Relays");
            case 2: return v.legacyIO?tr("Matrice Y", "Matrix Y"):tr("IO inactive", "I/O disabled");
            case 3: return v.dualMatrix ? tr("Matrice 2 Y", "Matrix 2 Y") : tr("Entrees", "Inputs");
            case 4: return tr("Segments", "Segments");
            case 5: return tr("Afficheurs", "Display select");
            case 6: return tr("Clavier", "Keypad");
            default: break;
        }
    }
    return tr("Port brut", "Raw port");
}
static void inspectorText(int x,int y,const char *line,uint16_t ink=white) {
    unsigned i=inspectorRow++;
    if(i>=16)return;
    inspectorX[i]=x; inspectorY[i]=y;
    if(inspectorForce || strcmp(inspectorCache[i],line) || inspectorInk[i]!=ink) {
        serialText(x,y,320-x-3,12,line,ink,bg);
        snprintf(inspectorCache[i],sizeof(inspectorCache[i]),"%s",line);
        inspectorInk[i]=ink;
    }
}
static const char *inspectorDemoSource(unsigned tab){
    static const char *sources[]={
        "ORG 2100h\nLD A,05h\nADD A,07h\nHALT\n",
        "ORG 2100h\nCALL 2104h\nHALT\nLD A,0Ch\nRET\n",
        "ORG 2100h\nLD A,0Ch\nOUT (84h),A\nIN A,(86h)\nHALT\n",
        "ORG 2100h\nDI\nIM 1\nEI\nNOP\nHALT\n"};
    return sources[tab];
}
static void loadInspectorDemo(){
    const unsigned tab=advancedTab;
    if(tab>=4)return;
    takeCPU();bool transfer=machine.hw.advanced.transfer!=0;giveCPU();
    if(transfer){snprintf(advancedDemoNotice,sizeof(advancedDemoNotice),"%s",tr("Transfert CF actif : reessayer","CF transfer active: retry"));advancedDemoPending=false;dirty=true;return;}
    if(loadAsmSource(inspectorDemoSource(tab),advancedDemoNotice,sizeof(advancedDemoNotice),inspectorName(tab))){
        go(ADV_DEBUG);advancedTab=tab;advancedExpert=false;advancedHelp=false;advancedFrozen=false;
        if(tab==0){takeCPU();machine.trace.clear();machine.trace.enabled=true;giveCPU();traceOffset=0;}
    }
    advancedDemoPending=false;dirty=true;
}
static const char *inspectorTraceInstruction(const TraceEntry &entry,const char *decoded){
    // During interrupt acknowledge the opcode at the old PC was NOT executed.
    if(entry.event==1)return tr("Prise INT","INT acknowledge");
    if(entry.event==2)return tr("Prise NMI","NMI acknowledge");
    return decoded;
}
static const char *inspectorGuide(unsigned tab,unsigned row) {
    static const char *fr[4][7]={
        {"1. Arreter le CPU si necessaire.","2. Activer Enregistrer.","3. Faire Pas a pas ou Executer.","4. Lire du plus recent au plus ancien.","PC avant : execute ; apres : suivant.","A : accumulateur ; F : indicateurs.","T : cycles ; 128 entrees maximum."},
        {"SP indique le sommet de la pile.","1. Observer SP avant un CALL.","2. Faire Pas a pas sur CALL.","SP baisse de 2 ; le retour est empile.","3. Observer RET : SP remonte de 2.","PUSH/POP empilent/depilent 2 octets.","Les mots ne sont pas tous des retours."},
        {"1. Executer un IN ou un OUT.","2. Lire le port et la valeur echangee.","IN : lecture ; OUT : ecriture.","Les 8 derniers acces sont conserves.","Expert : compteurs historiques 80-87.","Les autres ports restent visibles", "dans la vue des derniers acces."},
        {"1. Arreter le CPU avant le test.","2. Choisir INT ou NMI.","3. Faire Pas a pas pour la prise en compte.","INT depend de EI/DI et du mode IM.","NMI n'est pas masquable par DI.","Verifier PC, SP et la routine de retour.","INT FF fournit FFh sur le bus."}
    };
    static const char *en[4][7]={
        {"1. Stop the CPU if needed.","2. Enable Record.","3. Use Step or Run.","4. Read newest to oldest.","PC before: executed; after: next.","A: accumulator; F: flags.","T: cycles; 128 entries maximum."},
        {"SP points to the top of the stack.","1. Observe SP before CALL.","2. Step through CALL.","SP falls by 2; return address pushed.","3. Observe RET: SP increases by 2.","PUSH/POP move two bytes.","Not every word is a return address."},
        {"1. Execute IN or OUT.","2. Read the port and exchanged value.","IN: read; OUT: write.","The latest 8 accesses are retained.","Expert: historical 80-87 counters.","Other ports remain visible", "in the recent access view."},
        {"1. Stop the CPU before testing.","2. Choose INT or NMI.","3. Step to observe acceptance.","INT depends on EI/DI and IM mode.","NMI cannot be masked by DI.","Check PC, SP and the return routine.","INT FF supplies FFh on the bus."}
    };
    return english ? en[tab][row] : fr[tab][row];
}
static void drawAdvancedBody(const View &v, bool force) {
    if(advancedFrozen){
        if(force){
            for(unsigned i=0;i<inspectorRow && i<16;++i)serialText(inspectorX[i],inspectorY[i],320-inspectorX[i]-3,12,inspectorCache[i],inspectorInk[i],bg);
            if(advancedTab==0&&!advancedHelp){button(3,180,102,22,inspectorRecordShown?tr("Arret rec.","Stop rec."):tr("Enregistrer","Record"));button(109,180,65,22,tr("Recent","Newer"));button(177,180,65,22,tr("Ancien","Older"));button(245,180,72,22,tr("Effacer","Clear"));}
            if(advancedTab==3&&!advancedHelp){button(3,166,153,34,tr("Tester NMI","Test NMI"));button(163,166,154,34,tr("Tester INT FF","Test INT FF"));}
        }
        return;
    }
    inspectorForce=force; inspectorRow=0;
    if(advancedTab>=4)return;
    if(advancedHelp){
        if(advancedDemoPending){
            inspectorText(5,76,tr("Charger un exercice en RAM 2100h ?","Load an exercise at RAM 2100h?"),yellow);
            inspectorText(5,94,tr("Le code a cette adresse sera remplace.","Code at that address will be replaced."));
            inspectorText(5,112,tr("PC/SP et points d'arret modifies.","PC/SP and breakpoints will change."));
            inspectorText(5,130,tr("Le document ASM reste inchange.","The ASM document remains unchanged."));
            if(force){button(3,176,153,26,tr("Annuler","Cancel"));button(163,176,154,26,tr("Charger exercice","Load exercise"),green);}
        }else{
            for(unsigned i=0;i<7;++i)inspectorText(5,74+i*14,inspectorGuide(advancedTab,i),i==0?yellow:white);
            if(advancedDemoNotice[0])inspectorText(5,172,advancedDemoNotice,yellow);
            if(force)button(3,185,314,19,tr("Charger un exercice guide","Load guided exercise"),green);
        }
        return;
    }
    char line[80];
    if (advancedTab == 0) {
        TraceEntry entries[inspectorPageSize]{}; unsigned count; bool enabled;
        takeCPU(); count=machine.trace.count; enabled=machine.trace.enabled;
        for(unsigned i=0;i<inspectorPageSize;++i) entries[i]=machine.trace.latest(traceOffset+i);
        giveCPU();
        inspectorRecordShown=enabled;
        snprintf(line,sizeof(line),"%u/128 | %s | %s %u",count,enabled?tr("ACTIF","ON"):tr("ARRET","OFF"),tr("Recul","Offset"),traceOffset);inspectorText(5,75,line,yellow);
        inspectorText(5,88,advancedExpert?"PC   NEXT  INSTRUCTION         A  F  T":tr("Adresse   Instruction executee","Address   Executed instruction"),muted);
        for(unsigned i=0;i<inspectorPageSize;++i) {
            if(traceOffset+i>=count){const char *empty=i==0&&count==0?(enabled?tr("Faire Pas a pas ou Executer","Use Step or Run"):tr("Enregistrer, puis Pas a pas","Record, then Step")):"";inspectorText(5,101+i*13,empty);continue;}
            const auto &e=entries[i]; auto d=studioDecode(e.pc,e.bytes);
            if(advancedExpert)snprintf(line,sizeof(line),"%04X %04X %-16.16s %02X %02X %lu",e.pc,e.next,inspectorTraceInstruction(e,d.text),e.a,e.f,(unsigned long)e.ticks);
            else snprintf(line,sizeof(line),"%04Xh    %.35s%s",e.pc,inspectorTraceInstruction(e,d.text),e.event?" *":"");
            inspectorText(5,101+i*13,line,e.event?yellow:white);
        }
        inspectorText(5,166,advancedExpert?tr("A: accumulateur F: flags T: cycles","A: accumulator F: flags T: cycles"):tr("Ordre : du plus recent au plus ancien","Order: newest to oldest"),muted);
        if(force){button(3,180,102,22,enabled?tr("Arret rec.","Stop rec."):tr("Enregistrer","Record"),enabled?red:green);
            button(109,180,65,22,tr("Recent","Newer"));button(177,180,65,22,tr("Ancien","Older"));button(245,180,72,22,tr("Effacer","Clear"));}
    } else if (advancedTab == 1) {
        uint16_t stack[8]; uint16_t sp;
        takeCPU(); sp=machine.cpu.sp; for(int i=0;i<8;++i) {uint16_t a=sp+i*2;stack[i]=machine.hw.read(a)|(uint16_t(machine.hw.read(a+1))<<8);}giveCPU();
        snprintf(line,sizeof(line),tr("SP %04Xh : sommet de pile","SP %04Xh : top of stack"),sp);inspectorText(5,75,line,yellow);
        for(int i=0;i<(advancedExpert?8:6);++i){snprintf(line,sizeof(line),advancedExpert?"%s %04X : %04X":"%s %04Xh    %04Xh",i?"  ":"SP",uint16_t(sp+i*2),stack[i]);inspectorText(10,91+i*(advancedExpert?12:15),line,i?white:yellow);}
        inspectorText(5,184,tr("CALL/PUSH : SP - 2 ; RET/POP : SP + 2","CALL/PUSH: SP - 2; RET/POP: SP + 2"),muted);
    } else if (advancedTab == 2) {
        if(advancedExpert){
            uint8_t values[8];uint32_t reads[8],writes[8];
            takeCPU();memcpy(values,machine.hw.portLast,8);memcpy(reads,machine.hw.portReads,sizeof(reads));memcpy(writes,machine.hw.portWrites,sizeof(writes));giveCPU();
            inspectorText(5,73,tr("PORT OUT  LECTURES    ECRITURES","PORT OUT  READS       WRITES"),yellow);
            for(int i=0;i<8;++i){snprintf(line,sizeof(line),"%02X    %02X   %-11lu %lu",0x80+i,values[i],(unsigned long)reads[i],(unsigned long)writes[i]);inspectorText(5,86+i*12,line);}
            inspectorText(5,184,tr("Compteurs historiques 80h-87h","Historical counters 80h-87h"),muted);
        }else{
            inspectorText(5,73,tr("Sens Port  Valeur  Peripherique","Dir  Port  Value   Peripheral"),yellow);
            for(unsigned i=0;i<8;++i){
                if(i<v.ioCount){const auto &e=v.ioEvents[i];snprintf(line,sizeof(line),"%s %04X %02Xh   %s",e.kind==AdvancedExtensions::PortRead?"IN ":"OUT",e.address,e.value,inspectorPortName(e.address,v));}
                else snprintf(line,sizeof(line),"%s",i==0?tr("Executer un IN ou un OUT","Execute IN or OUT"):"");
                inspectorText(5,86+i*12,line);
            }
            inspectorText(5,184,tr("8 derniers acces - tous les ports","8 latest accesses - all ports"),muted);
        }
    } else {
        bool irq,nmi;uint8_t last;uint16_t from,table;
        takeCPU();irq=machine.cpu.int_pending;nmi=machine.cpu.nmi_pending;last=machine.cpu.debug_event;from=machine.cpu.debug_from;table=machine.cpu.debug_table;giveCPU();
        if(advancedExpert){
            snprintf(line,sizeof(line),"IM %d | IFF1 %d | IFF2 %d | I %02X",v.im,v.iff1,v.iff2,v.i);inspectorText(5,75,line,yellow);
            snprintf(line,sizeof(line),"INT %d / NMI %d",irq,nmi);inspectorText(5,90,line);
            snprintf(line,sizeof(line),tr("Evenement %u | PC %04X","Event %u | PC %04X"),last,from);inspectorText(5,105,line);
            snprintf(line,sizeof(line),"IM2 %04X | HALT %d",table,v.halted);inspectorText(5,120,line);
            inspectorText(5,135,"1 INT / 2 NMI / 3 RETI / 4 RETN",muted);
        }else{
            snprintf(line,sizeof(line),tr("INT autorisee : %s | IM %u","INT enabled: %s | IM %u"),v.iff1?tr("OUI","YES"):tr("NON","NO"),v.im);inspectorText(5,75,line,yellow);
            snprintf(line,sizeof(line),tr("En attente : INT %s / NMI %s","Pending: INT %s / NMI %s"),irq?tr("oui","yes"):tr("non","no"),nmi?tr("oui","yes"):tr("non","no"));inspectorText(5,90,line);
            const char *event=last==1?"INT":last==2?"NMI":last==3?"RETI":last==4?"RETN":tr("aucun","none");
            snprintf(line,sizeof(line),tr("Dernier evenement : %s","Last event: %s"),event);inspectorText(5,105,line);
            inspectorText(5,120,tr("INT : selon EI/DI ; NMI : prioritaire","INT: depends on EI/DI; NMI: priority"),muted);
            inspectorText(5,135,tr("Tester, puis Pas a pas pour observer","Test, then Step to observe"),muted);
        }
        if(force){button(3,166,153,34,tr("Tester NMI","Test NMI"),blue);button(163,166,154,34,tr("Tester INT FF","Test INT FF"),blue);}
    }
}
static void drawAdvanced(const View &v) {
    header(advancedTab>=4?tr("OUTILS Z80","Z80 TOOLS"):advancedFrozen?tr("OUTILS / FIGE","TOOLS / FROZEN"):tr("OUTILS / DIRECT","TOOLS / LIVE"),v);
    if(advancedTab>=4){
        inspectorRow=0;
        leftText(5,30,tr("Que veux-tu observer ?","What do you want to observe?"),yellow);
        for(unsigned i=0;i<4;++i){
            int x=3+(i%2)*159,y=49+(i/2)*73;
            button(x,y,155,42,inspectorName(i));
            label(x+77,y+52,i==0?tr("Instructions executees","Executed instructions"):i==1?tr("Appels et retours","Calls and returns"):i==2?tr("Echanges CPU/cartes","CPU / card exchanges"):tr("Reactions du CPU","CPU events"),1,muted);
        }
        button(3,207,314,30,advancedFromSerial?tr("Retour terminal","Back to terminal"):tr("Retour au debogueur","Back to debugger"));
        return;
    }
    const char *names[]={tr("Hist.","History"),tr("Pile","Stack"),tr("E/S","I/O"),"INT/NMI"};
    for(int i=0;i<4;++i) button(3+i*79,25,76,23,names[i],advancedTab==unsigned(i)?green:panelColor);
    button(3,50,72,21,tr("Outils","Tools"),panelColor);
    button(79,50,76,21,advancedHelp?tr("Retour","Back"):tr("Aide","Help"),advancedHelp?green:panelColor);
    button(159,50,76,21,advancedExpert?tr("Simple","Simple"):tr("Expert","Expert"),advancedExpert?green:panelColor);
    button(239,50,78,21,advancedFrozen?tr("Direct","Live"):tr("Figer","Freeze"),advancedFrozen?yellow:panelColor);
    drawAdvancedBody(v,true);
    button(3,207,76,30,tr("Accueil","Home"),panelColor);button(83,207,76,30,advancedFromSerial?"TERMINAL":"DEBUG");
    button(163,207,76,30,v.run?tr("Arreter","Stop"):tr("Executer","Run"),v.run?red:green);button(243,207,74,30,tr("Pas a pas","Step"));
}
static void updateAdvanced(const View &v, const View &old) {
    lcd.startWrite();
    if(v.run!=old.run || v.halted!=old.halted) {
        headerStatus(v);
        if(advancedTab<4)button(163,207,76,30,v.run?tr("Arreter","Stop"):tr("Executer","Run"),v.run?red:green);
    }
    if(advancedTab<4 && !advancedFrozen && !advancedHelp && millis()-labRefresh>=150) {labRefresh=millis();drawAdvancedBody(v,false);}
    lcd.endWrite();
}
static void toggleInspectorFreeze() {
    advancedFrozen=!advancedFrozen;
    // Do not repaint the captured rows when freezing, even while CPU runs.
    const View &v = captureUiView();
    header(advancedFrozen?tr("OUTILS / FIGE","TOOLS / FROZEN"):tr("OUTILS / DIRECT","TOOLS / LIVE"),v);
    button(239,50,78,21,advancedFrozen?tr("Direct","Live"):tr("Figer","Freeze"),advancedFrozen?yellow:panelColor);
    if(!advancedFrozen)drawAdvancedBody(v,true);
}
static void handleAdvancedTap(int x,int y) {
    if(advancedTab>=4){
        if(y>=207){go(advancedFromSerial?SERIAL_MONITOR:LISTING);return;}
        if(y>=49&&y<195){advancedTab=(y>=122?2:0)+(x>=160);advancedFrozen=advancedHelp=advancedDemoPending=false;traceOffset=0;dirty=true;}
        return;
    }
    if(y<24){if(!advancedHelp)toggleInspectorFreeze();return;}
    if(y>=25&&y<49){advancedTab=x/80;traceOffset=0;advancedFrozen=advancedHelp=advancedDemoPending=false;dirty=true;return;}
    if(y>=50&&y<72){
        if(x>=239){if(!advancedHelp)toggleInspectorFreeze();return;}
        advancedDemoPending=false;advancedDemoNotice[0]=0;
        if(x<77)advancedTab=4;
        else if(x<157)advancedHelp=!advancedHelp;
        else {advancedExpert=!advancedExpert;advancedHelp=false;}
        advancedFrozen=false;dirty=true;return;
    }
    if(y>=207){
        if(x<80)go(HOME);else if(x<160)go(advancedFromSerial?SERIAL_MONITOR:LISTING);
        else {takeCPU();if(x<240)toggleRun();else {debugStepLocked();}giveCPU();if(!advancedFrozen)dirty=true;}
        return;
    }
    if(advancedHelp){
        if(advancedDemoPending&&y>=176&&y<203){if(x<160){advancedDemoPending=false;dirty=true;}else loadInspectorDemo();}
        else if(!advancedDemoPending&&y>=185&&y<204){advancedDemoPending=true;dirty=true;}
        return;
    }
    if(advancedFrozen)return;
    if(advancedTab==0&&y>=180&&y<203){
        takeCPU();
        if(x<107)machine.trace.enabled=!machine.trace.enabled;
        else if(x<176)traceOffset=traceOffset>=inspectorPageSize?traceOffset-inspectorPageSize:0;
        else if(x<245){if(traceOffset+inspectorPageSize<machine.trace.count)traceOffset+=inspectorPageSize;}
        else{machine.trace.clear();traceOffset=0;}
        giveCPU();dirty=true;
    }else if(advancedTab==3&&y>=166&&y<201){takeCPU();if(x<160)z80_gen_nmi(&machine.cpu);else z80_gen_int(&machine.cpu,255);giveCPU();dirty=true;}
}
