#pragma once
// Shared TFT/Web commands. Never use RUN to load the currently selected demo.
static void extensionFeedback(const char *text) {
    snprintf(extensionActionNotice,sizeof(extensionActionNotice),"%s",text);smartMessage(text);
}
static bool extensionRunCurrent(Page target, bool returning) {
    if(!extensionWorkbench(target) || guideActive || academyActive || labEdit || bpManager)return false;
    takeCPU();
    if(running && !returning){toggleRun();giveCPU();dirty=true;return true;}
    const bool loaded=workshopLoaded && debugSize;
    giveCPU();
    if(!loaded){extensionFeedback(tr("Charger un programme RAM avant RUN","Load a RAM program before RUN"));return false;}
    if(!extensionConfigReady(target) && !(target==EXT_MEM && extensionProgramReady(target) && !strcmp(debugName,memDebugNames[1]))){
        extensionFeedback(tr("Configurer cette extension avant RUN","Configure this extension before RUN"));
        if(!returning)openSmartProfile(target);
        return false;
    }
    if(target==EXT_CF && !machine.hw.advanced.diskMounted){extensionFeedback(tr("Monter la CF avant RUN","Mount CF before RUN"));return false;}
    if(target==EXT_CART && !machine.hw.advanced.cartMounted){extensionFeedback(tr("Monter la cartouche avant RUN","Mount cartridge before RUN"));return false;}
    if(returning)go(target);
    takeCPU();
    // Restart a completed program only on an explicit RUN. After step/patch,
    // preserve PC, registers and RAM so execution continues exactly there.
    if(machine.cpu.halted){machine.cpu.pc=debugStart;machine.cpu.sp=userStack();machine.cpu.halted=false;}
    if(!running)toggleRun();
    if((target==EXT_MATRIX || target==EXT_RELAYS) && !extensionProgramReady(target)){personalOutputPage=target;personalOutputRevision=debugRevision;}
    giveCPU();dirty=true;return true;
}
static bool returnToExtension(bool run) {
    if(!returnWorkspace(extensionDebugReturn)||!extensionDebugChain(page)||labEdit||bpManager)return false;
    const Page target=extensionDebugReturn;
    if(target==IRQ_LAB){go(target);if(run){takeCPU();if(!running)toggleRun();giveCPU();}return true;}
    if(run)return extensionRunCurrent(target,true);
    takeCPU();if(running)toggleRun();giveCPU();go(target);return true;
}
static bool extensionLoadSelected(bool confirmed=false) {
    if(!extensionWorkbench(page)||guideActive||academyActive)return false;
    if(!extensionHasDemo(page)){
        if(page==EXT_BP)openHardwareSetup();
        else if(page==EXT_EPROM)openCardDiagnostic(page);
        else if(workshopCount(page))openHardwareWorkshop();
        else openExtensionAbout(page);
        return true;
    }
    takeCPU();const bool loaded=workshopLoaded && debugSize;
    const bool transfer=machine.hw.advanced.transfer;giveCPU();
    if(transfer){extensionFeedback(tr("Terminer le transfert CF","Finish CF transfer"));return false;}
    if(loaded && !confirmed && (extensionLoadArmed!=page || extensionLoadRevision!=debugRevision)){
        extensionLoadArmed=page;extensionLoadRevision=debugRevision;
        extensionFeedback(tr("Confirmer : remplace le programme RAM","Confirm: replaces RAM program"));return false;
    }
    extensionLoadArmed=HOME;extensionActionNotice[0]=0;
    // Existing handlers retain prerequisite, SRAM protection and media checks.
    if(page==EXT_MATRIX||page==EXT_RELAYS)handleExtensionDetailTap(200,172);
    else if(page==EXT_RTC)handleExtensionDetailTap(160,159);
    else if(page==EXT_MEM)handleScienceTap(160,154);
    else if(page>=EXT_APU&&page<=EXT_LCD)handleScienceTap(240,55);
    else if(page>=EXT_CF&&page<=EXT_CPU)handleAdvancedExtensionTap(page==EXT_CPU?80:240,55);
    dirty=true;return true;
}
static void extensionFooterTap(int x) {
    if(x<106)extensionLoadSelected();
    else if(x<213){extensionLoadArmed=HOME;extensionRunCurrent(page);}
    else {extensionLoadArmed=HOME;go(LISTING);}
}

// Source study never writes RAM. A second TFT request is required before
// replacing a nonempty editor; the browser obtains explicit confirmation.
static uint32_t sourceOpenArmedRevision=0,sourceOpenArmedHash=0;
static Page sourceOpenArmedPage=HOME;
static bool openLoadedSource(bool confirmed=false){
    if((!returnWorkspace(page)&&!extensionDebugChain(page))||guideActive||academyActive||labAsmLine[0])return false;
    if(!ensureLoadedSource()){extensionFeedback(tr("Source non disponible / RAM modifiee","Source unavailable / RAM changed"));return false;}
    const uint32_t h=sdHash(reinterpret_cast<const uint8_t*>(labSource),strlen(labSource));
    if(labSource[0]&&!confirmed&&(sourceOpenArmedPage!=page||sourceOpenArmedRevision!=debugRevision||sourceOpenArmedHash!=h)){
        sourceOpenArmedPage=page;sourceOpenArmedRevision=debugRevision;sourceOpenArmedHash=h;
        extensionFeedback(tr("Sauver brouillon; confirmer Source ASM","Save draft; confirm ASM source"));return false;
    }
    sourceOpenArmedPage=HOME;
    allocateSourceEditor();size_t n=strlen(loadedSourceText.get());
    if(n>=sourceScratchCapacity){extensionFeedback(tr("Source trop longue pour TFT","Source too long for TFT"));return false;}
    memcpy(sourceScratch,loadedSourceText.get(),n+1);
    if(!importEditableSource(sourceScratch,n,debugName)){extensionFeedback(sourceImportError);return false;}
    takeCPU();if(running)toggleRun();const unsigned line=loadedPCLine(machine.cpu.pc,codeHash(debugStart,debugSize)!=debugHash);giveCPU();
    sourceEditorRevision=debugRevision;sourceEditorOrigin=labAsmPC;sourceEditorHash=sdHash(reinterpret_cast<const uint8_t*>(labSource),strlen(labSource));
    const unsigned mapped=sourceEditorLine(line);if(mapped){labSourceScroll=mapped>3?mapped-3:0;labSelected=int(mapped)-1;}
    go(LAB_ASM);labSourceView=true;labSourceFiles=asmBrowse=exampleBrowse=false;
    labStatus(loadedSourceOriginal?tr("Source assemblee - RAM intacte","Assembled source - RAM unchanged"):tr("Source reconstruite - RAM intacte","Reconstructed source - RAM unchanged"));
    return true;
}
static bool sourceBreakpoint(unsigned line){
    if(!line||!loadedSourceAvailable()||!loadedSourceMap)return false;
    takeCPU();bool ok=false;
    if(!running&&codeHash(debugStart,debugSize)==debugHash){
        for(unsigned i=0;i<debugSize;++i)if(loadedSourceMap[i]==line){ok=toggleBreakpoint(debugStart+i);break;}
    }
    giveCPU();dirty=true;return ok;
}

static void editorSourceBreakpoint(){
    if(!sourceEditorMapped()||labSelected<0){labStatus(tr("Source non associee","Source not associated"));return;}
    unsigned line=unsigned(labSelected)+1;
    if(sourceImportRemovedLine&&line>=sourceImportRemovedLine)++line;
    labStatus(sourceBreakpoint(line)?tr("Point arret modifie","Breakpoint toggled"):tr("STOP / instruction / RAM identique","STOP / instruction / matching RAM"));
}
