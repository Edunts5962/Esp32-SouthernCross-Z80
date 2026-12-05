#include <Arduino.h>
#include <atomic>
#include <type_traits>
#if defined(ARDUINO_ARCH_ESP32)
#include <esp_system.h>
#include <esp_heap_caps.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#endif
#include "SafeSD.h"
#include <math.h>
#include <Wire.h>
#include <Preferences.h>
#include "Machine.h"
#include "AciaROM.h"
#include "ClockBudget.h"
#include "Display.h"
#include "InterfaceText.h"
#include "RomSD.h"
#include "ScratchBuffer.h"
#include "SDHex.h"
#include "monitor_rom.h"
#include "FlashMonitors.h"
#include "NeoROM.h"
#include "Decoder.h"
#include "MPF1_Lab.h"
#include "MPF1_DebugRegisters.h"

// The MPF-I decoder accepts a six-byte snapshot, including prefix chains.
static Decoded studioDecode(uint16_t pc, const uint8_t *bytes) {
    Decoded d{};
    d.length = labDisasm(bytes, pc, d.text, sizeof(d.text));
    return d;
}
#include "Programs.h"
#include "Lessons.h"
#include "MPF1_Audio.h"

Display lcd;
Machine machine;
SemaphoreHandle_t lockCPU;
// The UI owns all TFT, SD and HTTP operations. Only the CPU worker and
// audio DMA consumer run as separate tasks. Give waiting UI work a turn.
static std::atomic<uint32_t> uiCpuWaiters{0};
static bool physicalTouchHeld=false;
// UI-side lock telemetry: only the UI task writes and reads these counters.
static uint32_t uiLockSamples=0,uiLockMaxUs=0,uiLockSlow=0;
static uint64_t uiLockTotalUs=0;
#ifndef SC_Z80_CORE
#define SC_Z80_CORE 0
#endif
#ifndef SC_AUDIO_CORE
#define SC_AUDIO_CORE 1
#endif
static_assert(SC_Z80_CORE==0 || SC_Z80_CORE==1,"Invalid Z80 core");
static_assert(SC_AUDIO_CORE==0 || SC_AUDIO_CORE==1,"Invalid audio core");
const char *romVersion = "1.8", *romOrigin = "FLASH";
std::atomic<bool> running{true}; // Worker writes; UI may read without the CPU mutex.
bool audioOK = false, touchOK = false, sdOK = false;
uint32_t clockEpoch = 0;
uint32_t machineResetGeneration = 0;
static bool pongGame = false;
static bool breakoutGame = false;
char romStatus[64] = "SD facultative : non testee";
bool romMapped = false;
uint32_t rate = 4000000, measured = 0;
// CPU task telemetry protected by lockCPU.
static uint32_t cpuSliceMaxUs=0, cpuSliceLimit=4096, cpuWindowSlices=0;
static uint32_t cpuWindowBusyUs=0, cpuWindowWallUs=0, cpuLastHz=0, cpuLastTarget=0;
static uint32_t cpuNextSlice(uint32_t limit,uint32_t elapsed) {
    if(elapsed>1200 && limit>256) return std::max<uint32_t>(256u,limit/2);
    if(elapsed<600 && limit<4096) return std::min<uint32_t>(4096u,limit+256);
    return limit;
}

float affine[6] = {0,1,0,-1,0,239};
enum Page { HOME, KEYBOARD, EXTENSIONS, DEBUG, ROMS, REGISTERS, LEARN, GUIDE, PROGRAMS, SETTINGS, COLORS, HELP, FILES, LISTING, FILE_OPTIONS, LAB_DUMP, LAB_DIS, LAB_ASM, LAB_REG, SERIAL_MONITOR, ADV_DEBUG, EXT_HUB, SERIAL_ACADEMY, SERIAL_REFERENCE, PROFILE_SELECT, EXT_MATRIX, EXT_RELAYS, EXT_RTC, EXT_BACKUP, EXT_ACIA, EXT_CATALOG, EXT_APU, EXT_MEM, EXT_ALED, EXT_LCD, EXT_CF, EXT_CART, EXT_BUS, EXT_CPU, EXT_BP, STUDIO_MENU, SOURCES, PHOTO_VIEW, CARD_DIAGNOSTIC, DIAGNOSTIC_BUS, EXT_EPROM, EXT_WORKSHOP, EXT_IO_LIVE, ROM_COMPARE, SYSTEM_DIAGNOSTIC, EXT_ABOUT, IRQ_LAB };
Page page = HOME;
int activeKey = -1;
int lessonIndex = 0, lessonList = 0, guideStep = 0, guidePhase = 0;
bool guideActive = false, autoGuide = false, guidePass = false;
uint64_t guideAt = 0;
uint8_t guideBackup[Hardware::Size];
char notice[72] = "";
bool dirty = true;
const char *version = "Studio";
uint32_t guideOldRate = 4000000;
bool wrongKey = false, guideHint = false;
char networkStatus[48] = "Web : desactive (WifiConfig.h)";
int selectedROM = 5, programIndex = 0;
static int lastClassicROM = 5;
static uint8_t english=0, romCompareGroup=0;
static int pendingROM=-1;
static const char *tr(const char *fr,const char *en){return english?en:fr;}
static void saveChoice(const char *key,uint8_t value){Preferences p;if(p.begin("sc-options",false)){p.putBytes(key,&value,1);p.end();}}
static void toggleLanguage(){english=!english;saveChoice("english",english);dirty=true;}
// Contiguous groups correspond to the existing, tested demonstration catalog.
static constexpr int categoryStart[]={0,4,8,14,19,26,programCount};
static constexpr const char *categoryNames[]={"Calcul simple","Logique","Bits / rotations","Calcul / boucles","CPU / memoire","Entrees / sorties"};
static constexpr const char *categoryNamesEN[]={"Arithmetic","Logic","Bits / rotations","Math / loops","CPU / memory","Input / output"};
// 0 = categories, 1 = list, 2 = program details. No program is loaded by browsing.
static uint8_t programView=0;
static int programGroup=0;
static int programCategory() {
    for(int i=0;i<6;++i)if(programIndex<categoryStart[i+1])return i;
    return 5;
}
static const char *programTitle(int i) {
    static constexpr const char *names[]={"Addition 5 + 7","Subtraction 25 - 9","Increment A","Decrement A","AND mask","OR mask","XOR inversion","Complement CPL","Rotate RLCA","Rotate RRCA","Shift SLA","Shift SRL","Bit SET 5","Bit RES 2","Addition with carry","Subtraction with carry","BCD 09 + 08","DJNZ loop 10","Multiplication 6 x 7","Stack PUSH POP","Exchange EX AF","Indirect memory","Index IX","Index IY","Branch JR Z","Subroutine CALL","Even relays","Odd relays","All relays ON","All relays OFF"};
    static_assert(sizeof(names)/sizeof(names[0])==programCount,"Example names");
    return english?names[i]:programs[i].name;
}
static const char *programCategoryTitle(int i){return english?categoryNamesEN[i]:categoryNames[i];}
static void openProgramCategories(){programView=0;dirty=true;}
static void openProgramGroup(int group){if(group<0||group>=6)return;programGroup=group;programView=1;dirty=true;}
static void openProgramDetail(int index){if(index<0||index>=programCount)return;programIndex=index;programGroup=programCategory();programView=2;dirty=true;}

uint16_t fileAddress=0x2100, fileLength=64;
char fileName[64]="ATELIER.bin";
char filePath[112]="/SouthernCross/PROGRAMS/BIN/ATELIER.bin";
static constexpr char binDir[]="/SouthernCross/PROGRAMS/BIN";
static char fileNamesFallback[64][64];
static char (*fileNames)[64]=fileNamesFallback;
static ScratchBuffer<char> fileNameBuffer;
static unsigned fileCapacity=64;
static bool fileScanLimited=false, fileScanError=false;
static bool asmFiles=false;
static uint32_t fileIndexRevision=0;
static char fileConfirmPath[112]="";

static bool hexFiles = false;
static constexpr char hexDir[]="/SouthernCross/PROGRAMS/HEX";
int fileCount=0, fileSelection=-1;
static uint32_t selectedFileBytes=0;
static bool fileSaveMode=false;
static constexpr int sdRowsPerPage=5, sdRowY=47, sdRowPitch=27;
static bool sdSaveContext=false;
static bool sdSavedASM=false, sdSavedHEX=false;
static uint16_t sdSavedAddress=0, sdSavedLength=0;
static char sdSavedPath[112]="", sdSavedName[64]="";
#include "LibraryCatalog.h"
#include "ProgramGuide.h"
static const LibraryEntry *sourceLibraryEntry=nullptr;
static uint32_t sourceLibraryHash=0;
static uint16_t sourceLibraryAddress=0;
static char fileQuery[29]="", fileQueryDraft[29]="";
static bool fileSortName=false, fileSortDraft=false, fileFilterEdit=false, fileDetails=false;
static bool fileTechnical=false;
static bool containsFileText(const char *text,const char *query){
    if(!*query)return true;
    for(;*text;++text){const char *a=text,*b=query;while(*a&&*b&&toupper((unsigned char)*a)==toupper((unsigned char)*b)){++a;++b;}if(!*b)return true;}
    return false;
}
static void identifyLibraryFile(){
    selectedLibraryEntry=nullptr;
    if(!sdOK || fileSelection<0 || strncmp(filePath,"/SouthernCross/PROGRAMS/",sizeof("/SouthernCross/PROGRAMS/")-1))return;
    const char *relative=filePath+sizeof("/SouthernCross/PROGRAMS/")-1;
    for(const auto &entry:libraryCatalog){
        if(strcmp(relative,entry.path)||selectedFileBytes!=entry.size)continue;
        File input=SD_MMC.open(filePath,FILE_READ);
        uint8_t bytes[128];uint32_t hash=2166136261u;size_t remaining=entry.size;
        while(input&&remaining){size_t n=std::min(remaining,sizeof(bytes));if(input.read(bytes,n)!=n)break;for(size_t i=0;i<n;++i)hash=(hash^bytes[i])*16777619u;remaining-=n;}
        if(input)input.close();
        if(!remaining&&hash==entry.hash)selectedLibraryEntry=&entry;
        break;
    }
}
static const LibraryNote *selectedLibraryNote(){
    if(!selectedLibraryEntry)return nullptr;
    const char *base=strrchr(selectedLibraryEntry->path,'/');base=base?base+1:selectedLibraryEntry->path;
    const char *dot=strrchr(base,'.');size_t n=dot?size_t(dot-base):strlen(base);
    for(const auto &note:libraryNotes)if(strlen(note.stem)==n&&!strncmp(base,note.stem,n))return &note;
    return nullptr;
}
static const ProgramGuide *selectedProgramGuide(){
    if(!selectedLibraryEntry)return nullptr;
    const char *base=strrchr(selectedLibraryEntry->path,'/');base=base?base+1:selectedLibraryEntry->path;
    const char *dot=strrchr(base,'.');size_t n=dot?size_t(dot-base):strlen(base);
    for(const auto &g:programGuides)if(strlen(g.stem)==n&&!strncmp(g.stem,base,n))return &g;
    return nullptr;
}
// A catalogue BIN/HEX may refer to a verified source in the canonical ASM folder.
static const LibraryEntry *relatedAsmEntry(){
    if(!selectedLibraryEntry || asmFiles)return nullptr;
    const char *base=strrchr(selectedLibraryEntry->path,'/');base=base?base+1:selectedLibraryEntry->path;
    const char *dot=strrchr(base,'.');if(!dot)return nullptr;
    const size_t n=size_t(dot-base);
    for(const auto &entry:libraryCatalog){
        if(strncmp(entry.path,"ASM/",4))continue;
        const char *a=entry.path+4;const char *d=strrchr(a,'.');
        if(d && size_t(d-a)==n && !strncmp(a,base,n) && (!strcmp(d,".asm")||!strcmp(d,".ASM")))return &entry;
    }
    return nullptr;
}
static const char *libraryHow(bool en){const auto *g=selectedProgramGuide();return g?(en?g->howEN:g->howFR):(en?"Inspect source or disassembly first.":"Consulter source ou desassemblage avant RUN.");}
static const char *libraryExpected(bool en){const auto *g=selectedProgramGuide();return g?(en?g->expectedEN:g->expectedFR):(en?"Purpose/result unknown; no assumption.":"Fonction et resultat inconnus.");}
static const char *libraryPurpose(bool english){
    if(const auto *g=selectedProgramGuide())return english?g->purposeEN:g->purposeFR;
    const auto *note=selectedLibraryNote();if(note)return english?note->en:note->fr;
    return selectedLibraryEntry?libraryLabels[selectedLibraryEntry->category][english?1:0]:english?"Personal or unlisted file":"Fichier personnel / hors catalogue";
}
static const char *libraryRequirement(bool english){
    const auto *note=selectedLibraryNote();if(note)return english?note->requireEN:note->requireFR;
    return selectedLibraryEntry?libraryLabels[selectedLibraryEntry->category][english?3:2]:english?"Requirements not verified":"Prerequis non verifies";
}
void takeCPU();
void giveCPU();
// Checked against the live hardware, not just the descriptive catalog.
// This helper is called on the UI task with the CPU mutex held.
static bool libraryStem(const LibraryEntry *entry,const char *stem) {
    if(!entry)return false;
    const char *base=strrchr(entry->path,'/');base=base?base+1:entry->path;
    const char *dot=strrchr(base,'.');const size_t n=dot?size_t(dot-base):strlen(base);
    return strlen(stem)==n && !strncmp(base,stem,n);
}
struct LibraryCheck { const char *message; Page target; };
static LibraryCheck libraryCheck(const LibraryEntry *entry) {
    const auto &h=machine.hw;
    if(!entry)return {nullptr,FILES}; // personal file: no inferred requirement
    const bool classicIO=h.legacyIOEnabled&&!h.aciaEnabled;
    switch(entry->category) {
        case 0:
            if(libraryStem(entry,"SC_MANDELBROT")&&(selectedROM!=5||h.aciaEnabled))return {tr("ROM 1.8 originale requise","Original ROM 1.8 required"),ROMS};
            break;
        case 1: if(!classicIO||h.dualMatrix)return {tr("Activer IO Classic Plus","Enable Classic Plus IO"),EXT_MATRIX};break;
        case 2: if(!classicIO||!h.dualMatrix)return {tr("Activer double matrice","Enable dual matrix"),EXT_MATRIX};break;
        case 3: if(!classicIO||h.dualMatrix)return {tr("Activer relais SC3","Enable SC3 relays"),EXT_RELAYS};break;
        case 4: if(!libraryStem(entry,"SRAM_COMPARE")&&!(h.science.enabled&ScientificExtensions::MEM))return {tr("Installer SC-MEM","Install SC-MEM"),EXT_MEM};break;
        case 5: if(!(h.science.enabled&ScientificExtensions::APU))return {tr("Installer SC-APU","Install SC-APU"),EXT_APU};break;
        case 6: if(!(h.science.enabled&ScientificExtensions::LCD))return {tr("Installer SC-LCD","Install SC-LCD"),EXT_LCD};break;
        case 7: if(!(h.science.enabled&ScientificExtensions::ALED))return {tr("Installer SC-ALED","Install SC-ALED"),EXT_ALED};break;
        case 8:
            if(selectedROM!=5||h.neoMode)return {tr("ROM 1.8 / ACIA requise","ROM 1.8 / ACIA required"),ROMS};
            if(!h.watch.enabled)return {tr("Activer horloge DS1216B","Enable DS1216B clock"),EXT_RTC};
            if(libraryStem(entry,"SC_RTC_READ"))return {tr("Lancer par G2100 au terminal","Run via G2100 in terminal"),SERIAL_MONITOR};
            break;
        case 9:
            if(libraryStem(entry,"SC_ACIA_PORTS")&&(!h.aciaEnabled||h.neoMode))return {tr("Profil 1.8-ACIA requis","1.8-ACIA profile required"),EXT_ACIA};
            if(selectedROM!=5||h.neoMode)return {tr("ROM 1.8 / ACIA requise","ROM 1.8 / ACIA required"),ROMS};
            return {tr("Lancer par G2100 au terminal","Run via G2100 in terminal"),SERIAL_MONITOR};
        case 10: if(h.neoMode||!(h.advanced.enabled&AdvancedExtensions::CF)||!h.advanced.diskMounted)return {tr("Installer / monter CompactFlash","Install / mount CompactFlash"),EXT_CF};break;
        case 11: if(!(h.advanced.enabled&AdvancedExtensions::CART)||!h.advanced.cartMounted)return {tr("Installer / monter cartouche","Install / mount cartridge"),EXT_CART};break;
        case 12: if(!(h.advanced.enabled&AdvancedExtensions::DEBUG))return {tr("Installer SC-DEBUG","Install SC-DEBUG"),EXT_BUS};break;
        case 13:
            if(!h.neoMode)return {tr("ROM SCNEO 1.0 requise","SCNEO 1.0 ROM required"),ROMS};
            if(libraryStem(entry,"SCNEO_TRANSFER"))return {tr("Terminal : I puis G2100","Terminal: I then G2100"),SERIAL_MONITOR};
            break;
        case 14:return {tr("Image ROM : pas un programme RAM","ROM image: not a RAM program"),ROMS};
    }
    return {nullptr,FILES};
}
static bool prepareCatalogProgram(const LibraryEntry *entry,int x,int y);
static void finishCatalogRun(const LibraryEntry *entry);
static LibraryCheck selectedFileCheck(){
    takeCPU();const auto check=libraryCheck(selectedLibraryEntry);giveCPU();return check;
}
bool workshopLoaded=false;
int loadedProgram=-1;
static char debugName[64]="";
static uint16_t debugStart=0, debugSize=0;
uint16_t memoryAddress=0x2110;
static uint16_t memoryFirst=0, memoryLast=0xFFFF;
static bool memoryKeypadFocus=false, memoryScrollPending=false;
static uint32_t memorySeenKeypadRevision=UINT32_MAX;
static int32_t memorySeenDisplay=-1;
static uint32_t memoryHighlightUntil=0;
static char memoryNotice[48]="";
static constexpr unsigned memoryRows=7, memoryColumns=8, memoryWindow=56, webMemoryWindow=256;
static uint16_t memoryMaxTop(){
    const uint32_t rows=(uint32_t(memoryLast)-memoryFirst+8)/8;
    return uint16_t(memoryFirst+(rows>memoryRows?(rows-memoryRows)*8:0));
}
static void memoryMove(int32_t rows){
    int32_t next=int32_t(memoryAddress)+rows*8;
    next=std::max(int32_t(memoryFirst),std::min(int32_t(memoryMaxTop()),next));
    if(memoryAddress!=uint16_t(next)){
        memoryAddress=uint16_t(next);memoryNotice[0]=0;
        if(page==LAB_DUMP)memoryScrollPending=true;else dirty=true;
    }
}
static void memoryRange(uint16_t first,uint16_t last,uint16_t focus){
    if(first>last)return;
    memoryFirst=first;memoryLast=last;memoryNotice[0]=0;
    uint32_t pos=focus<first?first:focus>last?last:focus;
    memoryAddress=uint16_t(first+((pos-first)/8)*8);
    memoryMove(0);dirty=true;
}
// Caller holds CPU lock. The address is taken from confirmed monitor writes,
// or the displayed address when no write has been observed.
static bool focusKeypadMemory(bool preferDisplayed=false){
    const int32_t displayed=machine.hw.keypadDisplayedAddress();
    int32_t a=preferDisplayed?displayed:machine.hw.keypadLastWrite;
    if(a<0)a=preferDisplayed?machine.hw.keypadLastWrite:displayed;
    if(a<0)return false;
    uint16_t block=uint16_t(a)&0xFF00;
    memoryRange(block,block|0xFF,uint16_t(a)&0xFFF8);
    memoryKeypadFocus=true;
    memorySeenKeypadRevision=machine.hw.keypadWriteRevision;
    memorySeenDisplay=machine.hw.keypadDisplayedAddress();
    return true;
}
static uint32_t debugHash=0;
static bool debugAllZero=false;
static uint32_t debugRevision=0; // invalidates stale browser demo commands
// Called with CPU lock held. Hash the actual loaded bytes, not the editor.
static uint32_t codeHash(uint16_t start,uint16_t size){
    // The usual program ranges are contiguous. Avoid address decoding for
    // each byte while the UI holds the CPU mutex. Other mappings and wrap
    // around retain the original per-address behavior.
    const uint32_t end=uint32_t(start)+size;
    if(end<=0x2000u) return sdHash(machine.hw.rom+start,size);
    if(start>=0x2000u && end<=0x4000u) return sdHash(machine.hw.ram+start-0x2000u,size);
    uint32_t h=2166136261u;
    for(unsigned i=0;i<size;++i) h=(h^machine.hw.read(uint16_t(start+i)))*16777619u;
    return h;
}
static void identifyProgram(const char *name,uint16_t start,uint16_t size){
    snprintf(debugName,sizeof(debugName),"%s",name);
    debugStart=start;debugSize=size;debugHash=codeHash(start,size);
    memoryKeypadFocus=false;memoryRange(0,0xFFFF,start);
    debugAllZero=size!=0;for(unsigned i=0;i<size&&debugAllZero;++i)debugAllZero=machine.hw.read(uint16_t(start+i))==0;
    machine.irq.reset(); // new program invalidates generator and trace
    ++debugRevision;
}

uint64_t overDeadline=0;
int breakpoint = -1, temporaryBreak = -1;
// Additional persistent breakpoints, shared by LCD and CPU worker under lockCPU.
int extraBreaks[7] = {-1,-1,-1,-1,-1,-1,-1};
static bool hasBreakpoint(uint16_t address) {
    if (breakpoint == address) return true;
    for (int b : extraBreaks) if (b == address) return true;
    return false;
}
static bool anyBreakpoint() {
    if (breakpoint >= 0) return true;
    for (int b : extraBreaks) if (b >= 0) return true;
    return false;
}
static void clearBreakpoints() {
    breakpoint = -1;
    for (int &b : extraBreaks) b = -1;
}
static bool toggleBreakpoint(uint16_t address) {
    if (breakpoint == address) { breakpoint = -1; return true; }
    for (int &b : extraBreaks) if (b == address) { b = -1; return true; }
    if (breakpoint < 0) { breakpoint = address; return true; }
    for (int &b : extraBreaks) if (b < 0) { b = address; return true; }
    return false;
}
bool breakSkip = false;
const char *programFile = filePath;

uint32_t keyDown = 0, releaseAt = 0;
int pendingKey = -1;
bool fingerOnKey = false;
bool releasePending = false;
const char *keys[4][5] = {{"Fn","0","1","2","3"},{"AD","4","5","6","7"},{"+","8","9","A","B"},{"-","C","D","E","F"}};
const int codes[4][5] = {{16,0,1,2,3},{17,4,5,6,7},{18,8,9,10,11},{19,12,13,14,15}};

void takeCPU() {
    const uint32_t started=micros();
    uiCpuWaiters.fetch_add(1,std::memory_order_relaxed);
    xSemaphoreTake(lockCPU, portMAX_DELAY);
    uiCpuWaiters.fetch_sub(1,std::memory_order_relaxed);
    const uint32_t waited=micros()-started;
    if(uiLockSamples!=UINT32_MAX){++uiLockSamples;uiLockTotalUs+=waited;}
    uiLockMaxUs=std::max(uiLockMaxUs,waited);
    if(waited>=2000u && uiLockSlow!=UINT32_MAX)++uiLockSlow;
}
void giveCPU() { xSemaphoreGive(lockCPU); }
// Caller owns CPU mutex: invalidate queued sound on a mode transition.
static void setAudioEnabledLocked(bool enable) {
    const bool value=audioOK && enable;
    if(bool(mpfAudioOn.load())==value)return;
    mpfAudioOn.store(value);
    mpfAudioReset(static_cast<uint32_t>(machine.cpu.cyc));
    scRelayClickPending.store(false);
}
void audioAdvance(uint32_t cycles, bool level) {
    static const uint8_t unused[16] = {};
    mpfAudioAdvance(cycles, level, unused, false);
}
void resetMachine() {
    machine.reset();
    ++machineResetGeneration;
    ++debugRevision;
    pongGame=false;
    breakoutGame=false;
    machine.serial.enabled = machine.hw.neoMode || (selectedROM == 5 && (machine.hw.aciaEnabled || memcmp(machine.hw.rom,flashMonitors[5],8192)==0));
    clearBreakpoints(); temporaryBreak = -1; breakSkip = false; workshopLoaded=false; loadedProgram=-1; debugName[0]=0; debugSize=0;
    activeKey = pendingKey = -1;
    fingerOnKey = releasePending = false;
    ++clockEpoch;
    mpfAudioReset(0);
    running = true;
}
// Called with the CPU mutex held, also exercised by native tests.
uint32_t runTracked(uint32_t due) {
    uint32_t used=0;
    const bool checkAddress=anyBreakpoint() || temporaryBreak>=0;
    while(used<due && running) {
        if((temporaryBreak>=0 && machine.hw.cycles>=overDeadline) ||
           (checkAddress && !breakSkip && (hasBreakpoint(machine.cpu.pc) || machine.cpu.pc==temporaryBreak))) {
            running=false;
            temporaryBreak=-1;
            break;
        }
        breakSkip=false;
        uint32_t n=machine.step();
        if(!n)break;
        used+=n;
        if(machine.cpu.halted || machine.hw.ioBreakHit){running=false;temporaryBreak=-1;}
    }
    if(machine.audio)machine.audio(static_cast<uint32_t>(machine.cpu.cyc),(machine.hw.select&0x80)!=0);
    // Drop queued sound when execution stops at a breakpoint or HALT.
    if(!running && machine.audio)mpfAudioReset(static_cast<uint32_t>(machine.cpu.cyc));
    return used;
}
void cpuWorker(void*) {
    uint32_t previous = micros(), report = previous, epoch = 0;
    uint64_t executed = 0;
    uint32_t busy=0, slices=0, maxSlice=0;
    uint32_t burstStart = previous;
    ClockBudget budget;
    while (true) {
        uint32_t now = micros(), elapsed = now - previous;
        previous = now;
        if (uiCpuWaiters.load(std::memory_order_relaxed)) vTaskDelay(1);
        xSemaphoreTake(lockCPU, portMAX_DELAY);
        if (epoch != clockEpoch) {
            budget.clear();
            epoch = clockEpoch;
            elapsed = 0;
            executed = 0;
            report = now;
            measured = 0;
            busy=slices=maxSlice=0;
        }
        bool backlog = false;
        if (running) {
            if (rate) budget.accrue(elapsed, rate);
            const bool tracked=anyBreakpoint() || temporaryBreak>=0 || workshopLoaded || machine.hw.ioBreakMode;
            uint32_t due = rate ? budget.due() : 12000;
            // Release the mutex between bounded slices even without breakpoints.
            if (due > cpuSliceLimit) due = cpuSliceLimit;
            if (due) {
                const uint32_t start=micros();
                const uint32_t used = !tracked ? machine.run(due) : runTracked(due);
                const uint32_t elapsedSlice=micros()-start;
                if(elapsedSlice)cpuSliceLimit=cpuNextSlice(cpuSliceLimit,elapsedSlice);
                busy+=elapsedSlice;++slices;maxSlice=std::max(maxSlice,elapsedSlice);
                if (rate) budget.consume(used);
                executed += used;
                backlog = running && used && (!rate || budget.due());
            }
        } else budget.clear();
        const uint32_t sample = micros();
        const uint32_t interval = sample - report;
        if (interval >= 1000000) {
            measured = uint32_t(executed * 1000000ULL / interval);
            if(running && executed) {
                cpuLastHz=measured;cpuLastTarget=rate;
                cpuWindowBusyUs=busy;cpuWindowWallUs=interval;cpuWindowSlices=slices;cpuSliceMaxUs=maxSlice;
            }
            report = sample;
            executed = 0;
            busy=slices=maxSlice=0;
        }
        if (!running) measured = 0;
        giveCPU();
        // Bound catch-up to protect idle, Wi-Fi and audio tasks.
        if (!backlog || uiCpuWaiters.load(std::memory_order_relaxed) || uint32_t(sample - burstStart) >= 3000) {
            vTaskDelay(1);
            burstStart = micros();
        }
    }
}

void toggleRun() {
    running = !running;
    if(running) machine.hw.ioBreakHit=false;
    breakSkip = running && hasBreakpoint(machine.cpu.pc);
    if(!running) temporaryBreak=-1;
    ++clockEpoch;
    mpfAudioReset(static_cast<uint32_t>(machine.cpu.cyc));
}
static void resetSerialSession();
static uint16_t userRAMEnd() { return machine.hw.neoMode ? 0x3800 : 0x4000; }
// SCNEO reserves 3800-3BFF for the stack; 3C00 is its native initial SP.
static uint16_t userStack() { return machine.hw.neoMode ? 0x3C00 : 0x3F00; }
static void selectProfile(unsigned profile, bool stopAfter=false);
void chooseROM(int index) {
    if(index == 6) {
        const char *error="SD absente";
        bool ok=sdOK && loadMonitorSD(nullptr,knownMonitors[selectedROM==7?6:selectedROM].path,selectedROM==7?6:selectedROM,&error);
        snprintf(romStatus,sizeof(romStatus),ok?"Copie SD originale conforme":"SD facultative : %s",error);
        dirty=true; return;
    }
    if(index==8){selectProfile(2);snprintf(romStatus,sizeof(romStatus),"SD facultative : non testee");page=ROMS;dirty=true;return;}
    if(index==7){
        takeCPU();
        if(machine.hw.advanced.diskDirty || machine.hw.advanced.transfer){
            giveCPU();snprintf(romStatus,sizeof(romStatus),"%s",tr("Sauver CF / terminer transfert","Save CF / finish transfer"));dirty=true;return;
        }
        machine.hw.neoMode=true;machine.hw.aciaEnabled=true;machine.hw.legacyIOEnabled=false;
        machine.hw.dualMatrix=false;machine.hw.watch.enabled=false;
        machine.hw.science.enabled=0;machine.hw.advanced.uninstallAll();
        memcpy(machine.hw.rom,neoROM,8192);
        selectedROM=7;romVersion="SCNEO 1.0";romOrigin="FLASH";
        resetMachine();romMapped=memcmp(machine.hw.rom,neoROM,8192)==0;
        giveCPU();resetSerialSession();saveChoice("neo",1);
        snprintf(romStatus,sizeof(romStatus),"MC6850 4E/4F | IRQ IM1");
        page=ROMS;dirty=true;return;
    }
    if(index<0 || index>=6)return;
    takeCPU();
    if(machine.hw.advanced.diskDirty || machine.hw.advanced.transfer){
        giveCPU();snprintf(romStatus,sizeof(romStatus),"%s",tr("Sauver CF / terminer transfert","Save CF / finish transfer"));dirty=true;return;
    }
    machine.hw.aciaEnabled=false;
    machine.hw.neoMode=false;
    machine.hw.legacyIOEnabled=false;
    machine.hw.dualMatrix=false;
    machine.hw.watch.enabled=false;
    machine.hw.science.enabled=0;
    machine.hw.advanced.uninstallAll();
    if(!machine.hw.legacyIOEnabled)machine.hw.watch.enabled=false;
    memcpy(machine.hw.rom,flashMonitors[index],8192);
    lastClassicROM=selectedROM=index; romVersion=knownMonitors[index].version; romOrigin="FLASH";
    resetMachine();
    romMapped = memcmp(machine.hw.rom,flashMonitors[index],8192)==0;
    giveCPU();
    resetSerialSession();
    snprintf(romStatus,sizeof(romStatus),"SD facultative : non testee");
    saveChoice("rom",uint8_t(index));saveChoice("neo",0);
    page=ROMS;dirty=true;
}

bool rawTouch(int16_t &x, int16_t &y) {
    if (!touchOK) return false;
    Wire.beginTransmission(0x38); Wire.write((uint8_t)2);
    if (Wire.endTransmission(false)) return false;
    if (Wire.requestFrom((uint8_t)0x38,(uint8_t)5) != 5) return false;
    uint8_t n=Wire.read(), xh=Wire.read(), xl=Wire.read(), yh=Wire.read(), yl=Wire.read();
    if (!(n&15) || (n&15)>5 || (xh>>6)==1) return false;
    x=((xh&15)<<8)|xl; y=((yh&15)<<8)|yl;
    return x<=2047 && y<=2047;
}
static bool validCalibration(const float *a) {
    for (unsigned i=0;i<6;++i) if (!isfinite(a[i])) return false;
    const float det=a[0]*a[4]-a[1]*a[3];
    return isfinite(det) && fabsf(det)>0.00001f && fabsf(det)<100.0f;
}
bool loadCalibration() {
    Preferences p;
    float saved[6];
    bool ok=false;
    if (p.begin("sc-touch",true)) {
        ok=p.getBytesLength("affine")==sizeof(saved) &&
           p.getBytes("affine",saved,sizeof(saved))==sizeof(saved) && validCalibration(saved);
        p.end();
    }
    if (ok) memcpy(affine,saved,sizeof(saved));
    return ok;
}
void calibrate() {
    if (!touchOK) return;
    // Do not sample the finger that opened this screen.
    int16_t oldX,oldY; uint32_t released=millis();
    while(rawTouch(oldX,oldY)){if(millis()-released>4000)return;delay(10);}
    lcd.fillScreen(TFT_BLACK); lcd.setTextSize(2); lcd.setTextColor(TFT_WHITE);
    lcd.setCursor(12,96); lcd.print(tr("Etalonnage tactile","Touch calibration"));
    lcd.setTextSize(1); lcd.setCursor(12,120); lcd.print(tr("3 croix. Delai 8 s par point.","3 crosses. 8 s per point."));
    const int tx[3]={25,295,25}, ty[3]={25,25,215};
    float rx[3], ry[3];
    for (int i=0;i<3;i++) {
        lcd.fillRect(0,0,320,78,TFT_BLACK);lcd.fillRect(0,162,320,78,TFT_BLACK);
        lcd.drawLine(tx[i]-8,ty[i],tx[i]+8,ty[i],TFT_YELLOW);
        lcd.drawLine(tx[i],ty[i]-8,tx[i],ty[i]+8,TFT_YELLOW);
        int16_t x,y; uint32_t start=millis();
        while (!rawTouch(x,y)) { if(millis()-start>8000) return; delay(10); }
        rx[i]=x; ry[i]=y;
        start=millis();
        while(rawTouch(x,y)) { if(millis()-start>4000) return; delay(10); }
        delay(100);
    }
    float det=(rx[1]-rx[0])*(ry[2]-ry[0])-(rx[2]-rx[0])*(ry[1]-ry[0]);
    if (fabsf(det)<1000) return;
    for(int j=0;j<2;j++) {
        const int *t=j?ty:tx; float *a=affine+j*3;
        a[0]=((t[1]-t[0])*(ry[2]-ry[0])-(t[2]-t[0])*(ry[1]-ry[0]))/det;
        a[1]=((rx[1]-rx[0])*(t[2]-t[0])-(rx[2]-rx[0])*(t[1]-t[0]))/det;
        a[2]=t[0]-a[0]*rx[0]-a[1]*ry[0];
    }
    Preferences p; if(p.begin("sc-touch",false)){p.putBytes("affine",affine,sizeof(affine));p.end();}
}

static uint16_t labDisAddress = 0x2100;
struct View {
    char context[64]; uint16_t contextEntry,contextSize; bool contextChanged,contextOutside,contextZero;
    bool dualMatrix;
    uint8_t matrix2[8];
    uint8_t digits[6], matrix[8], relays, inputs, inputSwitches, inputPulses, pongScore, a,b,c,d,e,h,l,f,i,r;
    uint16_t pc,sp,ix,iy,af2,bc2,de2,hl2;
    uint8_t im, iff1, iff2, halted;
    uint8_t dump[128], memory[memoryWindow], dis[64];
    uint16_t regs[mpf26::Count];
    int bpList[8];
    uint16_t memAddr,memFirst,memLast;
    uint8_t memoryRecent[memoryWindow], memoryWritable[memoryWindow];
    int bp;
    uint8_t expected;
    uint32_t writes;
    uint32_t hz, edges;
    uint64_t cycles;
    uint8_t result;
    bool run, acia, neo, rtc, rtcWall, legacyIO, pongActive, breakoutActive;
    uint8_t breakoutLives, breakoutState;
    uint8_t aciaControl, aciaStatus, rtcRegs[8];
    uint32_t aciaRx, aciaTx;
    uint8_t scMemProtect,scEnabled,scCommand,scStatus,scDepth,scStack[16],scResult[2],scMem[2];
    uint8_t scRGB[8][3],scLedCount,scLedError,scChars[80],scCursor;
    bool scLcdOn, apuTimed;
    uint32_t apuBusy, apuWaitTotal, cfAborts, cartBankErrors;
    uint8_t advEnabled, slots[6], slotsUsed, cfStatus, cfError, cfCommand, cfTransfer, cfRemaining, cartBank, cartBanks;
    uint16_t cfOffset;
    uint32_t cfLba, cfReads, cfWrites, cartReads, targetHz;
    uint32_t lastHz,lastTargetHz,sliceLimit,sliceMaxUs,windowBusyUs,windowWallUs,windowSlices;
    bool cfMounted, cfDirty, cartMounted, busIO;
    uint8_t cartFirst, cfFirst, busCount;
    AdvancedExtensions::BusEvent busEvents[6];
    AdvancedExtensions::BusEvent ioEvents[8];
    unsigned ioCount;
    uint32_t scCount,scMemReads,scMemWrites,scFrames,scLcdWrites;
    bool irqActive,irqAutomatic,irqAutoNmi,irqStackWarning;
    uint8_t irqVector,irqPending,irqStack[12],irqCount,irqResult;
    uint16_t irqFrequency,irqInitialSP,irqMinSP;
    uint32_t irqRequested[2],irqAccepted[2],irqCoalesced[2];
    IrqEvent irqEvents[8];
};
// The TFT uses 56 bytes; the browser's larger window lives in separate scratch storage.
struct WebMemory {
    uint8_t memory[webMemoryWindow], memoryRecent[webMemoryWindow], memoryWritable[webMemoryWindow];
};
static_assert(std::is_trivially_copyable<View>::value, "View must be POD-like");
void captureView(View &v, WebMemory *extended=nullptr);
void render(const View &v);
static void snapshotBytes(const Hardware &h,uint16_t address,uint8_t *out,size_t count){
    const uint32_t end=uint32_t(address)+count;
    if(end<=0x2000u)memcpy(out,h.rom+address,count);
    else if(address>=0x2000u&&end<=0x4000u)memcpy(out,h.ram+address-0x2000u,count);
    else for(size_t i=0;i<count;++i)out[i]=h.read(uint16_t(address+i));
}
void captureView(View &v, WebMemory *extended) {
    memset(&v,0,sizeof(v));
    if (extended) memset(extended,0,sizeof(*extended));
    takeCPU();
    for(int i=0;i<6;i++) v.digits[i]=machine.hw.visible(i);
    v.dualMatrix=machine.hw.dualMatrix;
    for(int i=0;i<8;i++) { v.matrix[i]=machine.hw.visibleRow(i); v.matrix2[i]=machine.hw.visibleRow2(i); }
    auto &c=machine.cpu;
    v.acia=machine.hw.aciaEnabled;v.neo=machine.hw.neoMode;v.rtc=machine.hw.watch.enabled;v.rtcWall=machine.hw.watch.wallClock;v.legacyIO=machine.hw.legacyIOEnabled;
    v.aciaControl=machine.hw.acia.control;v.aciaStatus=machine.hw.acia.status();
    v.aciaRx=machine.hw.acia.rxCount;v.aciaTx=machine.hw.acia.txCount;
    memcpy(v.rtcRegs,machine.hw.watch.regs,8);
    const auto &sc=machine.hw.science;
    v.scMemProtect=sc.memoryProtect;v.scEnabled=sc.enabled;v.scCommand=sc.command;v.scStatus=sc.visibleStatus();v.scDepth=sc.depth;v.apuTimed=sc.timed;v.apuBusy=sc.busyCycles;v.apuWaitTotal=sc.totalWaitCycles;
    memcpy(v.scStack,sc.stack,16);v.scCount=sc.apuOps;
    v.scResult[0]=machine.hw.read(0x2180);v.scResult[1]=machine.hw.read(0x2181);
    v.scMem[0]=sc.read(0x4000);v.scMem[1]=sc.read(0x8000);
    v.scMemReads=sc.memReads;v.scMemWrites=sc.memWrites;
    memcpy(v.scRGB,sc.rgb,sizeof(v.scRGB));v.scFrames=sc.ledFrames;v.scLedCount=sc.ledCount;v.scLedError=sc.ledError;
    memcpy(v.scChars,sc.chars,80);
    v.scCursor=sc.cursor<40?sc.cursor:sc.cursor+24;v.scLcdOn=sc.lcdOn;v.scLcdWrites=sc.lcdWrites;
    const auto &adv=machine.hw.advanced;
    v.advEnabled=adv.enabled; v.slotsUsed=machine.hw.slotsUsed();
    for(unsigned i=0;i<6;++i)v.slots[i]=machine.hw.slot(i);
    v.cfStatus=adv.cfStatus;v.cfError=adv.cfError;v.cfCommand=adv.cfCommand;v.cfTransfer=adv.transfer;v.cfRemaining=adv.remaining;v.cfAborts=adv.cfAborts;v.cartBankErrors=adv.invalidCartBanks;
    v.cfOffset=adv.offset;v.cfLba=adv.lba();v.cfReads=adv.diskReads;v.cfWrites=adv.diskWrites;
    v.cfMounted=adv.diskMounted;v.cfDirty=adv.diskDirty;v.cfFirst=adv.lba()<adv.Sectors&&adv.diskMounted?adv.disk[adv.lba()*adv.SectorSize]:0xff;
    v.cartMounted=adv.cartMounted;v.cartBank=adv.bank;v.cartBanks=adv.cartMounted?adv.cartBanks:0;v.cartReads=adv.cartReads;v.cartFirst=adv.read(0x6000);
    v.ioCount=machine.hw.ioCount;
    for(unsigned i=0;i<v.ioCount;++i) v.ioEvents[i]=machine.hw.ioRecent[(machine.hw.ioHead+7-i)%8];
    v.busCount=adv.eventCount;v.busIO=adv.ioOnly;v.targetHz=rate;
    v.lastHz=cpuLastHz;v.lastTargetHz=cpuLastTarget;v.sliceLimit=cpuSliceLimit;v.sliceMaxUs=cpuSliceMaxUs;
    v.windowBusyUs=cpuWindowBusyUs;v.windowWallUs=cpuWindowWallUs;v.windowSlices=cpuWindowSlices;
    for(unsigned i=0;i<6;++i)v.busEvents[i]=adv.latest(i);
    v.relays=machine.hw.relays; v.edges=machine.hw.speakerEdges;
    v.inputSwitches=machine.hw.inputSwitches;
    v.inputPulses=machine.hw.inputPulses;
    v.inputs=machine.hw.inputSwitches | machine.hw.inputPulses;
    v.pongScore=machine.hw.read(0x3005);
    v.pongActive=pongGame;
    v.breakoutActive=breakoutGame;
    v.breakoutLives=machine.hw.read(0x3007);
    v.breakoutState=machine.hw.read(0x3008);
    v.a=c.a;v.b=c.b;v.c=c.c;v.d=c.d;v.e=c.e;v.h=c.h;v.l=c.l;v.f=machine.flags();v.i=c.i;v.r=c.r;
    v.af2=(c.a_<<8)|c.f_;v.bc2=(c.b_<<8)|c.c_;v.de2=(c.d_<<8)|c.e_;v.hl2=(c.h_<<8)|c.l_;
    v.im=c.interrupt_mode;v.iff1=c.iff1;v.iff2=c.iff2;v.halted=c.halted;
    snapshotBytes(machine.hw,c.pc,v.dump,sizeof(v.dump));
    const unsigned visibleMemory=extended?webMemoryWindow:memoryWindow;
    uint8_t *mem=extended?extended->memory:v.memory;
    uint8_t *recent=extended?extended->memoryRecent:v.memoryRecent;
    uint8_t *writable=extended?extended->memoryWritable:v.memoryWritable;
    snapshotBytes(machine.hw,memoryAddress,mem,std::min<unsigned>(visibleMemory,65536u-memoryAddress));
    v.memFirst=memoryFirst;v.memLast=memoryLast;
    for(unsigned i=0;i<visibleMemory;++i){
        const uint32_t a=uint32_t(memoryAddress)+i;
        if(a>65535 || (page==LAB_DUMP && a>memoryLast)){mem[i]=0;continue;}
        writable[i]=(a>=0x2000 && a<0x4000) ||
            (a>=0x4000 && !machine.hw.advanced.mapped(uint16_t(a)) && machine.hw.science.writable(uint16_t(a)));
        if(memoryKeypadFocus)for(unsigned j=0;j<machine.hw.keypadRecentCount;++j)
            if(a==machine.hw.keypadRecent[j])recent[i]=1;
    }
    if (extended) {
        memcpy(v.memory,mem,sizeof(v.memory));
        memcpy(v.memoryRecent,recent,sizeof(v.memoryRecent));
        memcpy(v.memoryWritable,writable,sizeof(v.memoryWritable));
    }
    snapshotBytes(machine.hw,labDisAddress,v.dis,sizeof(v.dis));
    mpf26::capture(c,v.regs);
    v.bpList[0]=breakpoint;
    for (int i=0;i<7;++i) v.bpList[i+1]=extraBreaks[i];
    v.memAddr=memoryAddress; v.bp=breakpoint; v.expected=programs[loadedProgram>=0?loadedProgram:programIndex].expected;v.writes=machine.hw.writes;
    v.cycles=machine.hw.cycles;v.result=machine.hw.read(programs[loadedProgram>=0?loadedProgram:programIndex].result);
    v.contextEntry=debugStart;v.contextSize=debugSize;
    if(debugSize && (workshopLoaded || guideActive)){
        snprintf(v.context,sizeof(v.context),"%s",debugName);
        v.contextChanged=codeHash(debugStart,debugSize)!=debugHash;v.contextZero=debugAllZero&&!v.contextChanged;
        v.contextOutside=c.pc<debugStart || uint32_t(c.pc)>=uint32_t(debugStart)+debugSize;
    }else if(guideActive){snprintf(v.context,sizeof(v.context),"%s",lessons[lessonIndex].title);v.contextEntry=c.pc;v.contextSize=0;}
    else if(c.pc<0x2000){snprintf(v.context,sizeof(v.context),tr("Moniteur ROM %s","Monitor ROM %s"),romVersion);v.contextEntry=0;v.contextSize=0;}
    else {snprintf(v.context,sizeof(v.context),"%s",tr("Code non identifie","Unidentified code"));v.contextSize=0;v.contextEntry=c.pc;}
    v.pc=c.pc;v.sp=c.sp;v.ix=c.ix;v.iy=c.iy;v.hz=measured;v.run=running;
    const auto &q=machine.irq;v.irqActive=q.active;v.irqAutomatic=q.automatic;v.irqAutoNmi=q.autoNmi;
    v.irqStackWarning=q.stackWarning;v.irqVector=q.vector;v.irqFrequency=q.frequency;
    v.irqPending=(c.int_pending?1:0)|(c.nmi_pending?2:0);v.irqInitialSP=q.initialSP;v.irqMinSP=q.minSP;
    memcpy(v.irqRequested,q.requested,sizeof(q.requested));memcpy(v.irqAccepted,q.accepted,sizeof(q.accepted));memcpy(v.irqCoalesced,q.coalesced,sizeof(q.coalesced));
    v.irqCount=std::min<unsigned>(q.count,8);for(unsigned j=0;j<v.irqCount;++j)v.irqEvents[j]=q.latest(j);
    if(q.active||page==IRQ_LAB){snapshotBytes(machine.hw,c.sp,v.irqStack,sizeof(v.irqStack));v.irqResult=machine.hw.read(0x3000);}
    giveCPU();
}
// Immediate TFT paints are serialized on the UI task, never on the CPU worker.
// Shared scratch for synchronous UI actions on loopTask only.
// The reference must not survive the next capture; never use from the CPU task.
static const View &captureUiView() {
    static View current;
    captureView(current);
    return current;
}
static void renderCurrentView() {
    render(captureUiView());
}
// Simple presence checks do not need a full CPU or memory snapshot.
static uint8_t scienceEnabledNow() {
    takeCPU();
    const uint8_t enabled = machine.hw.science.enabled;
    giveCPU();
    return enabled;
}
static uint8_t advancedEnabledNow() {
    takeCPU();
    const uint8_t enabled = machine.hw.advanced.enabled;
    giveCPU();
    return enabled;
}
#if !defined(ARDUINO_ARCH_ESP32) && !defined(SC_TEST_NO_LEGACY_SNAPSHOT)
// Compatibility for the existing PC test suites only; never used on the ESP32.
View snapshot() { View v; captureView(v); return v; }
#endif
static void stackReport(const char *phase) {
#if defined(ARDUINO_ARCH_ESP32)
    Serial.printf("[SC] %s | loopStackMin=%lu B | heap=%lu B | largestInternal=%lu B | PSRAM=%lu B\n",
        phase,(unsigned long)uxTaskGetStackHighWaterMark(nullptr),
        (unsigned long)ESP.getFreeHeap(),
        (unsigned long)heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT),
        (unsigned long)ESP.getFreePsram());
#else
    (void)phase;
#endif
}
// Direct LovyanGFX rendering: no raw buffer, byte swap, or gradient.
// One muted RGB565 palette and one 6x8 bitmap font for all controls.
// RGB565 palette: neutral studio, distinct historical keypad (2005 v2 reference).
constexpr uint16_t rgb(uint8_t r,uint8_t g,uint8_t b) {
    return uint16_t((r>>3)<<11 | (g>>2)<<5 | (b>>3));
}
const uint16_t bg=rgb(20,27,36), panelColor=rgb(34,47,62), blue=rgb(43,60,78);
const uint16_t green=rgb(36,92,72), red=rgb(151,57,51), muted=rgb(171,189,205);
const uint16_t yellow=rgb(232,193,118), white=rgb(235,241,247);
const uint16_t gridColor=rgb(49,72,91), altRow=rgb(29,40,52);
const uint16_t keyGreen=rgb(235,219,168), keyShadow=rgb(92,97,88), boardGreen=rgb(18,68,49);
const uint16_t keyFunction=rgb(135,174,205);
void label(int x,int y,const char *s,int size=1,uint16_t color=white) {
    if (size<=0 || x<0 || x>=320 || y<4*size || y>240-4*size) return;
    s=interfaceCaption(s,english);
    // One explicit bitmap font; 2x only for hexadecimal entry/key legends.
    lcd.setFont(&fonts::Font0);
    lcd.setTextSize(size);
    lcd.setTextColor(color);
    lcd.setTextDatum(lgfx::textdatum_t::middle_center);
    const int width=2*std::min(x,320-x);
    if (width<6*size) return;
    char fitted[108];
    fitCaption(s,unsigned(width/(6*size)),fitted,sizeof(fitted));
    lcd.drawString(fitted,x,y);
}
void leftText(int x,int y,const char *s,uint16_t ink=white) {
    s=interfaceCaption(s,english);
    lcd.setFont(&fonts::Font0);
    lcd.setTextSize(1);
    lcd.setTextColor(ink);
    lcd.setTextDatum(lgfx::textdatum_t::top_left);
    char fitted[54];
    if (x<0 || y<0 || y>232) return;
    const int limit=(320-x)/6;
    if(limit<=0)return;
    fitCaption(s,unsigned(limit),fitted,sizeof(fitted));
    lcd.drawString(fitted,x,y);
}
// Shared drawer captures existing action coordinates, preserving their handlers.
struct DrawerAction { int x,y; char text[54]; uint16_t color; };
static DrawerAction drawerActions[32];
static int drawerCount=0, drawerScroll=0;
static bool drawerOpen=false, drawerCapture=false, drawerHideFooter=true;
static bool quickBar=true;
static uint32_t drawerStart=0;
static int drawerWidth=0;
static uint16_t drawerSaved[2][IRQ_LAB+1]={};
static bool drawerLeft=false;
static int drawerVelocity=0;
static uint32_t drawerCoastAt=0;
static bool drawerClosing=false;
static int drawerCloseWidth=0;
static uint32_t drawerFrameAt=0;
static constexpr int drawerMaxWidth=184, drawerTile=44;
static bool drawerFooter(int y) {
    return drawerHideFooter && (page==HOME ? y>=194 && y<225 : y>=207);
}
// Only move commands whose original hit regions are known and disjoint.
static bool bpManager=false,bpClearPending=false;
static bool extensionWorkbench(Page p);
static bool drawerContext(int x,int y) {
    if(extensionWorkbench(page))return false;
    if(page==LISTING && bpManager)return false;
    // The ASM browser owns its visible footer, even before the next paint.
    if(page==LAB_ASM || page==LAB_DUMP || page==FILES || page==FILE_OPTIONS) return false;
    if(page==HOME && y>=194 && y<224)return false;
    if(drawerFooter(y)) return true;
    if(!drawerHideFooter) return false;
    if(page==DEBUG || page==REGISTERS) return y>=160 && y<196;
    if(page==SETTINGS) return y>=28 && y<174;
    if(page==PROGRAMS) return y>=164 && y<199;
    return false;
}
// Two distinct controls: local actions (left) and global destinations (right).
static void drawerHeader() {
    lcd.fillRoundRect(276,1,43,21,3,blue);
    lcd.fillRoundRect(1,1,43,21,3,0xA344);
    if(drawerOpen && drawerLeft) {
        lcd.drawLine(16,5,28,17,white);
        lcd.drawLine(28,5,16,17,white);
    } else label(22,11,"ACT.",1,white);
    if(drawerOpen && !drawerLeft) {
        lcd.drawLine(292,5,304,17,white);
        lcd.drawLine(304,5,292,17,white);
    } else label(297,11,"MENU",1,white);
}
// Do not copy already visible global navigation into the local drawer.
// Hidden legacy commands are handled separately: some have special semantics.
static bool drawerVisibleGlobalCaption(const char *caption) {
    static const char *const names[]={
        "ACCUEIL","HOME","STUDIO","DEBUG","DEBOGUEUR","Debugger",
        "TERMINAL","Terminal","ASSEMBLEUR","ASSEMBLER","REGLAGES","SETTINGS",
        "CARTE SD","SD FILES","Fichiers SD","SD files","EXTENSIONS"
    };
    for(const char *name:names)if(!strcmp(caption,name))return true;
    return false;
}
static bool drawerHiddenGlobalHome(const char *caption) {
    // These three handlers perform precisely go(HOME), already in the right menu.
    return (page==LISTING||page==LAB_DIS||page==LAB_REG) &&
        (!strcmp(caption,"ACCUEIL")||!strcmp(caption,"HOME"));
}
static void drawerRecord(int x,int y,const char *s,uint16_t color) {
    for(int i=0;i<drawerCount;++i)if(drawerActions[i].x==x&&drawerActions[i].y==y){
        snprintf(drawerActions[i].text,sizeof(drawerActions[i].text),"%s",s);drawerActions[i].color=color;return;
    }
    if(drawerCount>=32)return;
    auto &a=drawerActions[drawerCount++];a.x=x;a.y=y;a.color=color;
    snprintf(a.text,sizeof(a.text),"%s",s);
}
void button(int x,int y,int w,int h,const char *s,uint16_t color=blue,int size=1,uint16_t ink=white) {
    s=interfaceCaption(s,english);
    if(drawerContext(x,y)) {
        if(drawerCapture && s[0] && !drawerHiddenGlobalHome(s))drawerRecord(x+w/2,y+h/2,s,color);
        return;
    }
    // Keep useful local shortcuts, but not a second copy of global navigation.
    if(drawerCapture && !drawerHideFooter && page!=HOME && page!=LAB_ASM && page!=LAB_DUMP && page!=FILES && page!=FILE_OPTIONS && page!=IRQ_LAB && s[0] && y>=207 && !drawerVisibleGlobalCaption(s))
        drawerRecord(x+w/2,y+h/2,s,color);
    lcd.fillRoundRect(x,y,w,h,2,color);
    // Never enlarge navigation labels; key digits use explicit size separately.
    (void)size;
    char fitted[54], second[54];
    const int limit=(w-4)/6;
    if (limit<=0) return;
    if(h>=24 && splitCaption(s,limit,fitted,second,sizeof(fitted))) {
        label(x+w/2,y+h/2-5,fitted,1,ink);
        label(x+w/2,y+h/2+5,second,1,ink);
    } else {
        fitCaption(s,limit,fitted,sizeof(fitted));
        label(x+w/2,y+h/2,fitted,1,ink);
    }
}
// Only the status badge changes during normal execution.
static void headerStatus(const View &v) {
    char line[36];
    snprintf(line,sizeof(line),"%s %s %s",version,v.neo?"NEO":v.acia?"EXT":v.legacyIO?"C+":"C",v.run?"RUN":v.halted?"HALT":"STOP");
    lcd.fillRoundRect(185,3,90,16,2,v.run?green:panelColor);
    label(230,11,line,1,v.run?white:yellow);
}
void header(const char *title,const View &v) {
    lcd.fillRect(0,0,320,22,panelColor);
    char heading[36];
    // Keep program identity at the top even when a tool has no dedicated row.
    const bool identityTool=page==LAB_DUMP||page==LAB_DIS||page==LAB_REG||page==ADV_DEBUG||page==REGISTERS||page==FILES||page==EXT_IO_LIVE||page==KEYBOARD||page==LAB_ASM||page==LISTING||page==EXT_WORKSHOP||page==PROGRAMS;
    fitCaption(identityTool?v.context:interfaceCaption(title,english),21,heading,sizeof(heading));
    leftText(46,7,heading);
    headerStatus(v);drawerHeader();
}
// Dedicated extension workspaces share a stable action strip.
static bool extensionWorkbench(Page p) {
    return (p>=EXT_MATRIX && p<=EXT_ACIA) || (p>=EXT_APU && p<=EXT_BP) || p==EXT_EPROM;
}
static bool returnWorkspace(Page p){return p==IRQ_LAB||extensionWorkbench(p);}
static bool extensionRunCurrent(Page target, bool returning=false);
static bool extensionHasDemo(Page p) {
    return p==EXT_MATRIX || p==EXT_RELAYS || p==EXT_RTC || (p>=EXT_APU && p<=EXT_CPU);
}
static Page extensionDebugReturn=HOME;
static Page extensionLoadArmed=HOME;
static uint32_t extensionLoadRevision=0;
static char extensionActionNotice[64]="";
static bool extensionInputOpen=false;
static bool extensionDebugChain(Page p) {
    return p==LISTING || p==LAB_ASM || p==LAB_DUMP || p==LAB_DIS || p==LAB_REG || p==ADV_DEBUG || p==FILE_OPTIONS || p==DEBUG || p==REGISTERS;
}
void homeBar(const char *a="",const char *b="",const char *c="") {
    if(extensionWorkbench(page))return;
    button(3,210,76,26,tr("ACCUEIL","HOME"),panelColor);
    if(*a)button(83,210,76,26,a);
    if(*b)button(163,210,76,26,b);
    if(*c)button(243,210,74,26,c);
}
// Direct representation of the seven individual LEDs and decimal point.
static void historicalDigit(int x,int y,int w,int h,uint8_t bits){
    lcd.fillRoundRect(x,y,w,h,2,0x4208);
    lcd.fillRoundRect(x+1,y+1,w-2,h-2,2,0x1802);
    const int t=w>=36?4:2;
    const int left=x+3,right=x+w-4-t,top=y+3,mid=y+h/2-t/2,bottom=y+h-4-t;
    const uint16_t on=0xFA49,off=0x4004;
    auto horizontal=[&](int yy,int bit){
        const int xx=left+t,ww=right-left-t;
        if(ww<1)return;
        for(int k=0;k<t;++k){const int inset=(k==0||k==t-1)?1:0;lcd.fillRect(xx+inset,yy+k,ww-2*inset,1,(bits&(1u<<bit))?on:off);}
    };
    auto vertical=[&](int xx,int yy,int end,int bit){
        const int hh=end-yy;
        if(hh<3)return;
        uint16_t c=(bits&(1u<<bit))?on:off;
        lcd.fillRect(xx,yy+1,t,hh-2,c);
        lcd.fillRect(xx+1,yy,t-2>0?t-2:1,1,c);
        lcd.fillRect(xx+1,end-1,t-2>0?t-2:1,1,c);
    };
    horizontal(top,0);horizontal(mid,6);horizontal(bottom,3);
    vertical(right,top+t+1,mid-1,1);vertical(right,mid+t+1,bottom-1,2);
    vertical(left,mid+t+1,bottom-1,4);vertical(left,top+t+1,mid-1,5);
    lcd.fillCircle(x+w-3,y+h-3,1,(bits&128)?on:off);
}
void drawDigit(int i,uint8_t bits) {
    historicalDigit(5+i*51+(i>=4?8:0),29,45,43,bits);
}
const char *keyName(int code) {
    static const char *names[]={"0","1","2","3","4","5","6","7","8","9","A","B","C","D","E","F","Fn","AD","+","-"};
    return code>=0 && code<20 ? names[code] : "?";
}
// Shared historical keypad palette, used by all TFT keypad sizes.
static uint8_t boardSkin=1;
// Palettes derived from the four photographs bundled in PHOTOS_HISTORIQUES.
// Function keys are individual (Fn, AD, +, -), not one generic color.
struct KeyTheme {
    uint16_t face, functions[4], edge, pcb, reset, resetText;
    int radius, border, resetRadius;
};
static constexpr KeyTheme keyThemes[]={
    {rgb(67,156,98),{rgb(193,76,58),rgb(193,76,58),rgb(193,76,58),rgb(224,195,61)},rgb(33,76,49),rgb(55,66,59),rgb(224,195,61),TFT_BLACK,10,1,7},
    {rgb(233,220,174),{rgb(230,225,209),rgb(230,225,209),rgb(230,225,209),rgb(230,225,209)},rgb(101,107,94),rgb(28,92,68),rgb(43,114,181),white,2,2,2},
    {rgb(231,231,211),{rgb(232,199,70),rgb(191,85,72),rgb(191,85,72),rgb(191,85,72)},rgb(48,87,64),rgb(32,95,65),rgb(232,199,70),TFT_BLACK,2,1,2},
    {rgb(235,222,193),{rgb(99,145,85),rgb(230,194,81),rgb(185,68,46),rgb(185,68,46)},rgb(194,59,39),rgb(32,92,70),rgb(180,69,57),white,2,3,7}
};
static const KeyTheme &keyTheme(){return keyThemes[boardSkin<4?boardSkin:1];}
static void historicalKey(int x,int y,int w,int h,int r,int c,bool highlight){
    const auto &t=keyTheme();
    const uint16_t face=c==0?t.functions[r]:t.face;
    const uint16_t edge=boardSkin==1&&c==0?rgb(53,91,149):t.edge;
    const int radius=std::min(t.radius,h/2);
    // Highlight the rim, not the historical cap color.
    lcd.fillRoundRect(x,y,w,h,radius,highlight?yellow:edge);
    lcd.fillRoundRect(x+t.border,y+t.border,w-2*t.border,h-2*t.border,std::max(1,radius-t.border),face);
    if(highlight)lcd.fillRect(x+2,y+2,w-4,2,yellow);
    label(x+w/2,y+h/2,keys[r][c],2,TFT_BLACK);
}
static void redrawKeyChange(int oldCode,int newCode,bool home){
    lcd.startWrite();
    for(int r=0;r<4;++r)for(int c=0;c<5;++c){
        const int code=codes[r][c];
        if(code!=oldCode&&code!=newCode)continue;
        bool target=page==GUIDE&&guidePhase==1&&guideStep<lessons[lessonIndex].count&&code==lessons[lessonIndex].keys[guideStep];
        if(home)historicalKey(165+c*30,72+r*24,28,22,r,c,code==newCode);
        else historicalKey(3+63*c,96+26*r,60,22,r,c,code==newCode||target);
    }
    lcd.endWrite();
}
void drawKeys() {
    lcd.fillRoundRect(1,94,318,106,2,boardSkin==3?keyTheme().edge:keyTheme().pcb);
    for(int r=0;r<4;r++)for(int c=0;c<5;c++) {
        int code=codes[r][c];
        bool target=page==GUIDE && guidePhase==1 && guideStep<lessons[lessonIndex].count && code==lessons[lessonIndex].keys[guideStep];
        historicalKey(3+63*c,96+26*r,60,22,r,c,activeKey==code||target);
    }
}
void drawGuideBanner() {
    lcd.fillRect(0,74,320,21,bg);
    char line[64];
    if(guideHint && guidePhase==1) snprintf(line,sizeof(line),"%s",lessons[lessonIndex].goal);
    else if(wrongKey && guidePhase==1) snprintf(line,sizeof(line),tr("Erreur : appuyer sur %s","Wrong key: press %s"),keyName(lessons[lessonIndex].keys[guideStep]));
    else if(guidePhase==0) snprintf(line,sizeof(line),tr("Initialisation du moniteur...","Starting monitor..."));
    else if(guidePhase==1) snprintf(line,sizeof(line),tr("%d/%d : touche %s%s","%d/%d : key %s%s"),guideStep+1,lessons[lessonIndex].count,keyName(lessons[lessonIndex].keys[guideStep]),autoGuide?" (AUTO)":"");
    else if(guidePhase==2||guidePhase==3) snprintf(line,sizeof(line),tr("%d/%d : traitement ROM...","%d/%d : ROM processing..."),guideStep+1,lessons[lessonIndex].count);
    else if(guidePhase==4) snprintf(line,sizeof(line),tr("Verification du resultat...","Checking result..."));
    else snprintf(line,sizeof(line),"%s - %s",guidePass?tr("REUSSI","PASS"):tr("ECHEC","FAIL"),guidePass?tr("resultat verifie","result verified"):tr("reessayer","try again"));
    label(160,84,line,1,guidePhase==5?(guidePass?0x9FEA:0xFBEF):yellow);
}
// Small contextual decoder for the bundled example and common instructions.
// Unknown opcodes are labelled as bytes, not presented as decoded instructions.
void currentInstruction(const View &v,char *out,size_t size) {
    auto decoded=studioDecode(v.pc,v.dump);
    snprintf(out,size,"%s",decoded.text);
}
// Debugger actions share the same interrupt/HALT semantics. CPU mutex held.
static bool debugInterruptReadyLocked() {
    const bool aciaIRQ = machine.hw.neoMode && machine.hw.aciaEnabled &&
        (machine.hw.acia.status() & 0x80);
    return machine.cpu.nmi_pending || ((machine.cpu.int_pending || aciaIRQ) &&
        machine.cpu.iff1 && !machine.cpu.iff_delay);
}
static bool debugStepLocked() {
    if(running) toggleRun();
    if(machine.cpu.halted && !debugInterruptReadyLocked() && !machine.irq.automatic) return false;
    machine.step();
    return true;
}
void stepOver() {
    takeCPU();
    if(running) toggleRun();
    temporaryBreak=-1;
    // An interrupt acknowledge is not execution of the opcode at PC.
    if(machine.cpu.halted || debugInterruptReadyLocked()) {
        debugStepLocked();giveCPU();dirty=true;return;
    }
    uint8_t op=machine.hw.read(machine.cpu.pc);
    if(op==0xCD||(op&0xC7)==0xC4||(op&0xC7)==0xC7){
        temporaryBreak=(uint16_t)(machine.cpu.pc+((op&0xC7)==0xC7?1:3));
        breakSkip=true;running=true;overDeadline=machine.hw.cycles+20000000ULL;++clockEpoch;
    }else debugStepLocked();
    giveCPU();dirty=true;
}

// The two legacy CPU screens share a row cache. Full renders invalidate it;
// live updates clear only the affected row, not the entire body.
static char legacyRows[12][80]{};
static uint16_t legacyRowInk[12]{};
static void legacyRow(unsigned i,int y,const char *line,int size,uint16_t ink,bool force,bool left=false) {
    if (!force && !strcmp(legacyRows[i],line) && legacyRowInk[i]==ink) return;
    if (!force) lcd.fillRect(0,y-(left?0:4*size),320,8*size,bg);
    if (left) leftText(5,y,line,ink); else label(160,y,line,size,ink);
    snprintf(legacyRows[i],sizeof(legacyRows[i]),"%s",line);
    legacyRowInk[i]=ink;
}
void debugBody(const View &v, const View *before=nullptr) {
    const bool force=!before;
    if(force)lcd.fillRect(0,23,320,181,bg);
    char line[80];
    snprintf(line,sizeof(line),"%.44s%s%s",v.context,v.contextChanged?" *":"",v.contextOutside?" !":"");legacyRow(0,27,line,1,yellow,force,true);
    snprintf(line,sizeof(line),"PC %04X  SP %04X",v.pc,v.sp);legacyRow(1,47,line,2,yellow,force);
    snprintf(line,sizeof(line),"AF %02X%02X BC %02X%02X",v.a,v.f,v.b,v.c);legacyRow(2,68,line,2,before&&(v.a!=before->a||v.f!=before->f||v.b!=before->b||v.c!=before->c)?yellow:white,force);
    snprintf(line,sizeof(line),"DE %02X%02X HL %02X%02X",v.d,v.e,v.h,v.l);legacyRow(3,88,line,2,before&&(v.d!=before->d||v.e!=before->e||v.h!=before->h||v.l!=before->l)?yellow:white,force);
    snprintf(line,sizeof(line),"IX %04X  IY %04X",v.ix,v.iy);legacyRow(4,108,line,2,before&&(v.ix!=before->ix||v.iy!=before->iy)?yellow:white,force);
    snprintf(line,sizeof(line),"S%d Z%d Y%d H%d X%d PV%d N%d C%d %s",!!(v.f&128),!!(v.f&64),!!(v.f&32),!!(v.f&16),!!(v.f&8),!!(v.f&4),!!(v.f&2),!!(v.f&1),v.halted?"HALT":"");legacyRow(5,127,line,1,white,force);
    char instruction[32];currentInstruction(v,instruction,sizeof(instruction));
    snprintf(line,sizeof(line),"%02X %02X | %.20s | R=%02X",v.dump[0],v.dump[1],instruction,v.result);legacyRow(6,153,line,1,muted,force);
    snprintf(line,sizeof(line),"I %02X  R %02X  IM %u  IFF %u/%u",v.i,v.r,v.im,v.iff1,v.iff2);legacyRow(7,176,line,2,white,force);
    snprintf(line,sizeof(line),"AF' %04X  BC' %04X",v.af2,v.bc2);legacyRow(8,196,line,1,white,force);
}
void registersBody(const View &v,const View *before=nullptr) {
    const bool force=!before;
    if(force)lcd.fillRect(0,23,320,181,bg);
    char line[80];
    snprintf(line,sizeof(line),"AF' %04X BC' %04X",v.af2,v.bc2);legacyRow(0,38,line,2,white,force);
    snprintf(line,sizeof(line),"DE' %04X HL' %04X",v.de2,v.hl2);legacyRow(1,65,line,2,white,force);
    snprintf(line,sizeof(line),"I %02X R %02X IM %u",v.i,v.r,v.im);legacyRow(2,91,line,2,white,force);
    snprintf(line,sizeof(line),"IFF1 %u IFF2 %u HALT %u",v.iff1,v.iff2,v.halted);legacyRow(3,115,line,1,white,force);
    snprintf(line,sizeof(line),"%02X %02X %02X %02X %02X %02X %02X %02X",v.dump[0],v.dump[1],v.dump[2],v.dump[3],v.dump[4],v.dump[5],v.dump[6],v.dump[7]);legacyRow(4,139,line,2,white,force);
    snprintf(line,sizeof(line),"PC %04X  SP %04X",v.pc,v.sp);legacyRow(5,168,line,2,yellow,force);
    snprintf(line,sizeof(line),"IX %04X  IY %04X",v.ix,v.iy);legacyRow(6,192,line,2,white,force);
}
// Compare only values actually drawn by the legacy CPU views.
static bool legacyCPUViewChanged(const View &v, const View &old, bool debug) {
    if (v.pc != old.pc || v.sp != old.sp || v.ix != old.ix || v.iy != old.iy ||
        v.af2 != old.af2 || v.bc2 != old.bc2 || v.i != old.i || v.r != old.r ||
        v.im != old.im || v.iff1 != old.iff1 || v.iff2 != old.iff2 || v.halted != old.halted) return true;
    if (!debug) return v.de2 != old.de2 || v.hl2 != old.hl2 || memcmp(v.dump, old.dump, 8);
    return v.a != old.a || v.f != old.f || v.b != old.b || v.c != old.c ||
        v.d != old.d || v.e != old.e || v.h != old.h || v.l != old.l ||
        v.result != old.result || memcmp(v.dump, old.dump, 6) || strcmp(v.context, old.context) ||
        v.contextChanged != old.contextChanged || v.contextOutside != old.contextOutside;
}
void extensionsBody(const View &v) {
    for(int r=0;r<8;r++)for(int c=0;c<8;c++)lcd.fillCircle(19+c*15,51+r*15,5,(v.matrix[r]&(128>>c))?0xFA49:0x4822);
    char line[12];
    for(int i=0;i<8;i++){snprintf(line,sizeof(line),"%d",i+1);button(153+(i%4)*40,47+(i/4)*51,35,39,line,(v.relays&(1<<i))?green:0x39E7,2);}
}
static void chooseFileFormat(unsigned kind);
static bool fileNeedsNeo();
static bool returnToExtension(bool run);
#include "StudioLabUI.h"
#include "HomeUI.h"
static void openHardwareSetup();
#include "SerialUI.h"
#include "SerialAcademyUI.h"
#include "AdvancedDebugUI.h"
#include "HistoricalCatalog.h"
void loadAddition();
#include "ExtensionUI.h"
#include "ScienceUI.h"
#include "AdvancedExtensionUI.h"
#include "UnifiedExtensionUI.h"
#include "ExtensionLiveUI.h"
#include "DiagnosticUI.h"
#include "SystemDiagnosticUI.h"
#include "HardwareWorkshopUI.h"
#include "ExtensionAbout.h"
#include "SmartExtensionUI.h"
#include "UnifiedExtensionActions.h"
#include "IrqLaboratoryUI.h"
// Reuse the existing profile transaction, returning to the exact file or ASM
// preview. No built-in demo is substituted for a user-selected file.
static Page catalogTarget(const LibraryEntry *entry){
    if(!entry)return HOME;
    switch(entry->category){
        case 1:case 2:return EXT_MATRIX;case 3:return EXT_RELAYS;
        case 4:return EXT_MEM;case 5:return EXT_APU;case 6:return EXT_LCD;
        case 7:return EXT_ALED;case 8:return EXT_RTC;case 10:return EXT_CF;
        case 11:return EXT_CART;case 12:return EXT_BUS;default:return HOME;
    }
}
static bool prepareCatalogProgram(const LibraryEntry *entry,int x,int y){
    if(!entry)return true;
    takeCPU();const auto check=libraryCheck(entry);giveCPU();
    if(!check.message)return true;
    if(check.target==ROMS || check.target==SERIAL_MONITOR){
        snprintf(notice,sizeof(notice),"%s",check.message);labStatus(check.message);dirty=true;return false;
    }
    if(!smartEnsure(check.target,entry->category==2,x,y,entry->category==9,entry->category==8))return false;
    // Media loading is distinct from loading the program which uses it.
    if(check.target==EXT_CF && !machine.hw.advanced.diskMounted)mountAdvancedMedia(true);
    if(check.target==EXT_CART && !machine.hw.advanced.cartMounted)mountAdvancedMedia(false);
    takeCPU();const auto after=libraryCheck(entry);giveCPU();
    if(after.message){const char *msg=(check.target==EXT_CF||check.target==EXT_CART)?advNotice:after.message;snprintf(notice,sizeof(notice),"%s",msg);labStatus(msg);dirty=true;return false;}
    return true;
}
static void finishCatalogRun(const LibraryEntry *entry){
    const Page target=catalogTarget(entry);
    if(target!=HOME){
        if(target==EXT_MATRIX){
            static const char *names[]={"SC_MATRIX_KEYS","SC_LED_PONG","SC_LED_CHASE","SC_LED_HEART","SC_LED_SCROLL","SC_LED_BREAKOUT","SC_LED_TEST64","SC_LED_MAZE","SC_LED_LIFE"};
            for(unsigned i=0;i<9;++i)if(libraryStem(entry,names[i]))matrixDemo=i;
        }
        if(target==EXT_RELAYS){static const char *names[]={"SC_RELAY_KEYS","SC_IO_DIRECT","SC_IO_INVERT","SC_IO_SHIFT","SC_RELAY_WALK"};for(unsigned i=0;i<5;++i)if(libraryStem(entry,names[i]))relayDemo=i;}
        takeCPU();demoPage=target;demoAddress=debugStart;demoLength=debugSize;demoGeneration=machineResetGeneration;
        if(target==EXT_MATRIX||target==EXT_RELAYS){legacyLoadedCode=nullptr;legacyLoadedGeneration=machineResetGeneration;}
        demoSource[0]=0;
        if(debugSize && debugStart>=0x2000 && uint32_t(debugStart)+debugSize<=0x4000){
            if(!reconstructSource(machine.hw.ram+debugStart-0x2000,debugSize,debugStart,demoSource,sizeof(demoSource)))demoSource[0]=0;
        }
        giveCPU();go(target);
    }
    takeCPU();if(!running)toggleRun();giveCPU();dirty=true;
}


static bool drawerQuickPage() { return page==LISTING && !labEdit && !bpManager; }
static void drawQuickBar(const View &v) {
    if(!drawerQuickPage())return;
    if(!quickBar){
        char info[64];lcd.fillRect(0,207,320,33,bg);
        snprintf(info,sizeof(info),"SP %04X  IX %04X  IY %04X",v.sp,v.ix,v.iy);leftText(6,212,info,yellow);
        snprintf(info,sizeof(info),"AF' %04X BC' %04X DE' %04X HL' %04X",v.af2,v.bc2,v.de2,v.hl2);leftText(6,226,info);
        return;
    }
    const bool saved=drawerHideFooter;drawerHideFooter=false;
    button(3,207,101,30,tr("Pas a pas","Step"),blue);
    button(109,207,101,30,tr("Passer appel","Step over"),blue);
    button(215,207,102,30,v.run?tr("Arreter","Stop"):returnWorkspace(extensionDebugReturn)?tr("RUN + RETOUR","RUN + BACK"):tr("Executer","Run"),v.run?red:green);
    drawerHideFooter=saved;
}
static const Page drawerDest[]={HOME,PROFILE_SELECT,STUDIO_MENU,LISTING,SERIAL_MONITOR,LAB_ASM,EXT_HUB,FILES,SETTINGS};
static const char *drawerNamesEN[]={"HOME","HARDWARE SETUP","STUDIO / WORKSPACES","DEBUGGER","SERIAL TERMINAL","ASM EDITOR","EXTENSIONS","SD FILES","SETTINGS"};
static const char *drawerNames[]={"ACCUEIL","CONFIG. MATERIEL","STUDIO / ATELIERS","DEBOGUEUR","TERMINAL SERIE","EDITEUR ASM","EXTENSIONS","CARTE SD","REGLAGES"};
static constexpr int drawerGlobalCount=sizeof(drawerDest)/sizeof(drawerDest[0]);
// The expanded historical keypad has one additional direct destination.
// Other screens retain the stable eight-entry global navigation.
static bool drawerKeypadMemory() {return page==KEYBOARD;}
static Page drawerGlobalDestination(int i) {
    if(drawerKeypadMemory()) {if(i==0)return LAB_DUMP;--i;}
    return drawerDest[i];
}
static const char *drawerGlobalCaption(int i) {
    if(drawerKeypadMemory()) {if(i==0)return tr("MEMOIRE","MEMORY");--i;}
    return english?drawerNamesEN[i]:drawerNames[i];
}
static int drawerTotal() {return drawerLeft ? drawerCount+(drawerQuickPage()?1:0) : drawerGlobalCount+(drawerKeypadMemory()?1:0);}
static int drawerLimit() {int n=drawerTotal()*drawerTile-212;return n>0?n:0;}
static void drawDrawer() {
    if(!drawerOpen && !drawerClosing)return;
    if(drawerWidth<=0)return;
    int x=drawerLeft ? 0 : 320-drawerWidth;
    int tileX=drawerLeft ? drawerWidth-drawerMaxWidth : x;
    lcd.startWrite();
    lcd.setClipRect(x,22,drawerWidth,218);
    lcd.fillRect(x,22,drawerWidth,218,panelColor);
    if(drawerLeft && drawerTotal()==0) {
        label(tileX+drawerMaxWidth/2,50,tr("Aucune action locale","No local actions"),1,muted);
    }
    for(int i=0;i<drawerTotal();++i){
        int y=25+i*drawerTile-drawerScroll;
        if(y+40<=22||y>=240)continue;
        const char *name=!drawerLeft ? drawerGlobalCaption(i) : i<drawerCount ? drawerActions[i].text : quickBar?tr("MASQUER BARRE","HIDE TOOLBAR"):tr("AFFICHER BARRE","SHOW TOOLBAR");
        const bool current=!drawerLeft && drawerGlobalDestination(i)==page;
        uint16_t color=current?green:blue;
        const uint16_t accent=drawerLeft ? yellow : current?white:muted;
        lcd.fillRoundRect(tileX+4,y,drawerMaxWidth-10,40,4,color);
        if(current) {
            lcd.drawLine(tileX+10,y+20,tileX+14,y+24,white);
            lcd.drawLine(tileX+14,y+24,tileX+23,y+14,white);
        } else if(!strcmp(name,"STOP")) lcd.fillRect(tileX+11,y+15,10,10,red);
        else if(!strcmp(name,"RUN") || !strcmp(name,"STEP") || !strcmp(name,"OVER")) {
            lcd.drawLine(tileX+11,y+14,tileX+21,y+20,accent);
            lcd.drawLine(tileX+21,y+20,tileX+11,y+26,accent);
            lcd.drawLine(tileX+11,y+26,tileX+11,y+14,accent);
        } else if((!strcmp(name,"ACCUEIL") || !strcmp(name,"HOME"))) {
            lcd.drawLine(tileX+9,y+19,tileX+16,y+12,accent);
            lcd.drawLine(tileX+16,y+12,tileX+23,y+19,accent);
            lcd.fillRect(tileX+12,y+19,8,8,accent);
        } else {
            lcd.drawLine(tileX+12,y+15,tileX+17,y+20,accent);
            lcd.drawLine(tileX+17,y+20,tileX+12,y+25,accent);
        }
        char fitted[27], second[27];
        if(splitCaption(name,24,fitted,second,sizeof(fitted))) {
            label(tileX+98,y+15,fitted,1,white);label(tileX+98,y+25,second,1,white);
        }else label(tileX+98,y+20,fitted,1,white);
    }
    lcd.clearClipRect();
    if(drawerLimit()>0 && drawerWidth==drawerMaxWidth){int h=212*212/(drawerTotal()*drawerTile);lcd.fillRect(drawerLeft?drawerWidth-3:317,25+drawerScroll*(212-h)/drawerLimit(),2,h,muted);}
    drawerHeader();lcd.endWrite();
}
static void drawerSet(bool open) {
    drawerVelocity=0;
    if(open) {
        if(!drawerOpen) renderCurrentView();
        drawerClosing=false;
        drawerOpen=true;
        drawerScroll=(!drawerLeft && drawerKeypadMemory())?0:drawerSaved[drawerLeft][page];
        if(drawerScroll>drawerLimit()) drawerScroll=drawerLimit();
        drawerWidth=0;
        drawerStart=millis();
        drawerFrameAt=drawerStart;
        drawerHeader();
    } else {
        drawerSaved[drawerLeft][page]=drawerScroll;
        drawerCloseWidth=drawerWidth;
        drawerClosing=drawerWidth>0;
        drawerOpen=false;
        drawerStart=millis();
        dirty=true;
    }
}
static void drawerAnimate() {
    if(drawerClosing) {
        const uint32_t elapsed=millis()-drawerStart;
        if(elapsed>=120) { drawerClosing=false;drawerWidth=0;dirty=true;return; }
        const int w=drawerCloseWidth-int(elapsed*drawerCloseWidth/120);
        // Repaint only at coarse animation steps to bound TFT traffic.
        // Keep the last frame until the final repaint; avoids multiple full-screen clears.
        (void)w;
        return;
    }
    if(!drawerOpen)return;
    int w=int((millis()-drawerStart)*drawerMaxWidth/160);
    if(w>drawerMaxWidth)w=drawerMaxWidth;
    if(w<1)w=1;
    if(w!=drawerWidth && (w==drawerMaxWidth || millis()-drawerFrameAt>=24)) {
        drawerFrameAt=millis();
        drawerWidth=w;
        drawDrawer();
    }
    if(drawerVelocity && millis()-drawerCoastAt>=24) {
        drawerCoastAt=millis();
        drawerScroll+=drawerVelocity;
        if(drawerScroll<0){drawerScroll=0;drawerVelocity=0;}
        if(drawerScroll>drawerLimit()){drawerScroll=drawerLimit();drawerVelocity=0;}
        drawerVelocity=drawerVelocity*3/4;
        drawDrawer();
    }
}
void render(const View &v) {
    drawerCount=0;drawerCapture=true;
    if(page==KEYBOARD)drawerRecord(-58,0,tr("MEMOIRE","MEMORY"),green);
    if(extensionDebugChain(page) && returnWorkspace(extensionDebugReturn) && !bpManager && !labEdit){
        if(page!=LAB_ASM && v.contextSize)drawerRecord(-71,0,sourceOpenArmedPage==page?tr("Confirmer source ASM","Confirm ASM source"):tr("Source ASM chargee","Loaded ASM source"),green);
        drawerRecord(-68,0,extensionDebugReturn==IRQ_LAB?tr("Retour laboratoire","Back to laboratory"):tr("Retour extension","Back to extension"),blue);
        drawerRecord(-69,0,tr("Executer et revenir","Run and return"),green);
    }
    if(page==LISTING && v.contextSize && workshopLoaded && !bpManager){
        drawerRecord(-59,0,tr("Executer : 8 relais","Run: 8 relays"),green);
        drawerRecord(-60,0,tr("Executer : matrice LED","Run: LED matrix"),green);
    }
    // Keep text-entry controls and the historical keypad directly accessible.
    drawerHideFooter=isLabPage(page) && page!=LAB_ASM && page!=LAB_DUMP && !labEdit && !(page==LAB_DIS&&disDetail);
    lcd.startWrite();lcd.fillScreen(bg);
    if(extensionInputOpen && (page==EXT_ALED||page==EXT_LCD)){
        drawExtensionInput();drawerCapture=false;lcd.endWrite();return;
    }
    char line[80];
    if (labEdit && page==FILE_OPTIONS) {
        header("PARAMETRES FICHIER",v);
        drawLabEdit();
        drawerCapture=false; lcd.endWrite();
        return;
    }
    if(page==IRQ_LAB) {
        drawIrqLab(v);drawIrqGuide(v);
    } else if(page==EXT_ABOUT) {
        drawExtensionAbout(v);
    } else if(page==SYSTEM_DIAGNOSTIC) {
        drawSystemDiagnostics(v);
    } else if(page==EXT_IO_LIVE) {
        drawLiveIO(v);
    } else if(page==EXT_WORKSHOP) {
        drawHardwareWorkshop(v);
    } else if(page==HOME) {
        header("SOUTHERN CROSS Z80",v);
        drawHome(v);
    } else if(page==CARD_DIAGNOSTIC) {
        drawCardDiagnostic(v);
    } else if(page==DIAGNOSTIC_BUS) {
        drawBusLab(v);
    } else if(page==EXT_EPROM) {
        drawEpromLab(v);
    } else if(page==PHOTO_VIEW) {
        drawPhotoView(v);
    } else if(page==SOURCES) {
        drawSources(v);
    } else if(page==STUDIO_MENU) {
        drawStudioMenu(v);
    } else if(page==SERIAL_MONITOR) {
        drawSerialMonitor(v);
    } else if(page==SERIAL_ACADEMY) {
        drawAcademy(v);
    } else if(page==SERIAL_REFERENCE) {
        drawSerialReference(v);
    } else if(page>=EXT_CF && page<=EXT_BP) {
        drawAdvancedExtension(v);
    } else if(page>=EXT_APU && page<=EXT_LCD) {
        drawScience(v);
    } else if(page>=PROFILE_SELECT && page<=EXT_CATALOG) {
        drawExtensionDetail(v);
    } else if(page==EXT_HUB) {
        drawExtensionHub(v);
    } else if(page==ADV_DEBUG) {
        drawAdvanced(v);
    } else if(page==KEYBOARD || page==GUIDE) {
        header(page==GUIDE?lessons[lessonIndex].title:tr("CLAVIER ORIGINAL","ORIGINAL KEYPAD"),v);
        label(98,25,tr("ADRESSE","ADDRESS"),1,muted);label(263,25,tr("DONNEE","DATA"),1,muted);
        for(int i=0;i<6;i++)drawDigit(i,v.digits[i]);
        if(page==GUIDE)drawGuideBanner();
        else label(160,84,v.run?tr("AD : adresse/donnee | Fn : fonctions","AD : address/data | Fn : functions"):tr("CPU arrete : RESET pour le moniteur","CPU stopped : RESET for monitor"),1,muted);
        drawKeys();
        if(page==GUIDE)homeBar(guidePhase==5?"REFAIRE":v.run?"PAUSE":"REPRISE",autoGuide?"MANUEL":"DEMO",guidePhase==5?(guidePass && (lessonIndex==12||lessonIndex==13)?"VOIR":"SUIVANT"):"AIDE");
        else {homeBar("RESET",v.run?"STOP":"RUN",tr("AIDE","HELP"));button(83,210,76,26,"RESET",keyTheme().reset,1,keyTheme().resetText);}
    } else if(page==LEARN) {
        header(selectedROM==5&&!machine.hw.aciaEnabled?tr("CHOISIR UN EXERCICE","SELECT LESSON"):tr("ROM 1.8 REQUISE","ROM 1.8 REQUIRED"),v);
        for(int i=0;i<5;i++) {
            int n=lessonList*5+i;
            static const char *const titlesEN[] = {
                "1. First contact", "2. Read an address", "3. Write A5", "4. Write 3C", "5. Next address",
                "6. Previous address", "7. Two bytes", "8. Change a byte", "9. Choose RAM", "10. Write at address",
                "11. Set all bits", "12. Clear all bits", "13. Relays", "14. LED matrix", "15. Execute Z80"
            };
            button(5,27+i*34,310,30,english?titlesEN[n]:lessons[n].title,panelColor,2);
        }
        homeBar("PREC.","SUIV.","AIDE");
    } else if(page==EXTENSIONS) {
        header(guideActive?"DEMO : RESULTAT":"EXTENSIONS ACTIVES",v);
        label(65,32,"MATRICE LED");label(233,32,"RELAIS IO1");extensionsBody(v);
        if(guideActive){snprintf(line,sizeof(line),"OUT 81h=%02X | matrice 80h/82h",v.relays);label(160,174,line,1,yellow);snprintf(line,sizeof(line),tr("Ecritures I/O : %lu","I/O writes: %lu"),(unsigned long)v.writes);label(160,190,line,1,muted);}else{button(5,166,153,33,"DEMO MATRICE",green);button(163,166,152,33,"DEMO RELAIS",green);}
        homeBar("RESET","CLAVIER","AIDE");
    } else if(page==DEBUG || page==REGISTERS) {
        header(page==DEBUG?"STUDIO : CPU":"STUDIO : CPU BIS",v);
        if(page==DEBUG)debugBody(v);else registersBody(v);
        button(5,160,100,36,"STEP",v.run?panelColor:green,2);
        button(110,160,100,36,v.run?"STOP":"RUN",blue,2);
        button(215,160,100,36,page==DEBUG?"NMI":"INT FF",panelColor,1);
        homeBar("RESET",page==DEBUG?"CPU BIS":"CPU","LISTING");
    } else if(isLabPage(page)) {
        drawLab(v);
    } else if(page==ROM_COMPARE) {
        header(tr("COMPARATIF ROM","ROM COMPARISON"),v);
        const char *names[][2]={{"Clavier / LED","Keyboard / LED"},{"Intel HEX","Intel HEX"},{"Appel HEX","HEX system call"},{"Moniteur serie","Serial monitor"},{"Serie logicielle","Software serial"},{"MC6850","MC6850"},{"Buffers / IRQ","Buffers / IRQ"}};
        const char *versions[]={"1.21","1.4","1.5","1.6","1.7","1.8","ACIA","NEO"};
        const char *features[]={"11111111","11111111","01111111","00111111","11111100","00000011","00000001"};
        int start=romCompareGroup*3;
        for(int j=0;j<3 && start+j<8;++j)label(190+j*48,40,versions[start+j],1,yellow);
        for(int i=0;i<7;++i){
            lcd.fillRect(4,51+i*19,312,18,i%2?panelColor:bg);
            leftText(8,55+i*19,tr(names[i][0],names[i][1]),white);
            for(int j=0;j<3 && start+j<8;++j){bool yes=features[i][start+j]=='1';label(190+j*48,60+i*19,yes?"OK":"--",1,yes?0x9FEA:muted);}
        }
        label(160,190,tr("NEO : MC6850 + IRQ IM1","NEO: MC6850 + IM1 IRQ"),1,muted);
        homeBar(tr("ROM","ROM"),"<",">");
    } else if(page==ROMS) {
        header(tr("MONITEUR HISTORIQUE","HISTORICAL MONITOR"),v);
        for(int i=0;i<6;i++){snprintf(line,sizeof(line),"ROM %s",knownMonitors[i].version);button(5+(i%2)*157,28+(i/2)*37,153,33,line,i==selectedROM&&!machine.hw.aciaEnabled?green:panelColor,2);}
        button(5,139,153,29,"1.8-ACIA",machine.hw.aciaEnabled&&!machine.hw.neoMode?green:panelColor);
        button(162,139,153,29,"SCNEO 1.0",machine.hw.neoMode?green:panelColor);
        button(5,171,310,19,tr("VERIFIER ROM SD","CHECK SD ROM"),blue,1);
        if(strstr(romStatus,"Copie SD") || strstr(romStatus,"SD facultative :") && !strstr(romStatus,"non testee"))
            snprintf(line,sizeof(line),"%.52s",romStatus);
        else snprintf(line,sizeof(line),tr("ROM ACTIVE %s : %s","ACTIVE ROM %s : %s"),romVersion,romMapped?"FLASH OK":tr("ERREUR","ERROR"));
        if(pendingROM>=0)label(160,198,tr("Retoucher pour confirmer RESET","Tap again to confirm RESET"),1,yellow);
        else label(160,198,line,1,romMapped?0x9FEA:yellow);
        homeBar(tr("COMPARATIF","COMPARE"),tr("CLAVIER","KEYPAD"),"FR / EN");
    } else if(page==PROGRAMS) {
        header(tr("EXEMPLES Z80","Z80 EXAMPLES"),v);
        if(programView==0){
            leftText(7,27,tr("30 exemples : choisir une famille","30 examples: choose a category"),yellow);
            for(int i=0;i<6;++i){
                const int x=4+(i%2)*158, y=40+(i/2)*54;
                lcd.fillRoundRect(x,y,154,50,3,i==programCategory()?green:panelColor);
                char first[54],second[54];
                if(splitCaption(programCategoryTitle(i),12,first,second,sizeof(first))){
                    label(x+77,y+10,first,2);label(x+77,y+26,second,2);
                }else if(strlen(programCategoryTitle(i))<=12){
                    label(x+77,y+20,programCategoryTitle(i),2);
                }else label(x+77,y+20,programCategoryTitle(i),1);
                snprintf(line,sizeof(line),"%d %s",categoryStart[i+1]-categoryStart[i],tr("exemples","examples"));
                label(x+77,y+42,line,1,muted);
            }
            homeBar(tr("Dernier","Last"),tr("Fichiers SD","SD files"),tr("Guide 5+7","5+7 guide"));
        }else if(programView==1){
            snprintf(line,sizeof(line),"%s : %d",programCategoryTitle(programGroup),categoryStart[programGroup+1]-categoryStart[programGroup]);
            leftText(7,26,line,yellow);
            for(int i=categoryStart[programGroup];i<categoryStart[programGroup+1];++i){
                int y=38+(i-categoryStart[programGroup])*24;
                lcd.fillRoundRect(4,y,312,23,2,i==programIndex?green:panelColor);
                snprintf(line,sizeof(line),"%02d %s",i+1,programTitle(i));
                // A 2x bitmap label fits up to 25 characters on the 312px row.
                if(strlen(line)<=25)label(160,y+11,line,2);else leftText(10,y+8,line);
            }
            homeBar(tr("Categories","Categories"),tr("Dernier","Last"),tr("Fichiers SD","SD files"));
        }else{
            const auto &p=programs[programIndex];
            snprintf(line,sizeof(line),"%02d/%02d  %s  >",programIndex+1,programCount,programTitle(programIndex));
            button(4,26,312,32,line,panelColor);
            leftText(7,61,tr("ADR   OCTETS    INSTRUCTION","ADDR  BYTES     INSTRUCTION"),muted);
            unsigned offset=0, rows=0;
            while(offset<p.size){uint8_t raw[6]={};for(unsigned j=0;j<6&&offset+j<p.size;++j)raw[j]=p.code[offset+j];auto d=studioDecode(0x2100+offset,raw);offset+=d.length?d.length:1;++rows;}
            const int pitch=std::min(16u,74u/std::max(1u,rows));
            offset=0;
            for(unsigned i=0;i<rows && offset<p.size;i++){
                uint8_t preview[6]={};
                for(unsigned j=0;j<6 && offset+j<p.size;j++)preview[j]=p.code[offset+j];
                auto d=studioDecode(0x2100+offset,preview);
                char bytes[13]="";for(int j=0;j<d.length && j<6 && offset+j<p.size;j++)snprintf(bytes+2*j,3,"%02X",p.code[offset+j]);
                lcd.fillRect(4,73+i*pitch,312,pitch,i%2?panelColor:bg);
                snprintf(line,sizeof(line),"%04X %-9s %s",0x2100+offset,bytes,d.text);leftText(8,74+i*pitch,line);offset+=d.length?d.length:1;
            }
            snprintf(line,sizeof(line),tr("Attendu : %02Xh en RAM %04Xh","Expected: %02Xh at RAM %04Xh"),p.expected,p.result);leftText(7,148,line,yellow);
            snprintf(line,sizeof(line),"2100h | %u B | ROM %s | %s",p.size,romVersion,p.relay?tr("Relais","Relay"):tr("Autonome","Standalone"));leftText(7,160,line,muted);
            button(4,176,154,28,p.relay&&(!v.legacyIO||v.acia||v.dualMatrix)?tr("Configurer IO","Configure I/O"):tr("Charger + DEBUG","Load + DEBUG"),green);
            button(162,176,154,28,tr("Fichiers SD","SD files"));
            homeBar(tr("Prec.","Prev."),tr("Suiv.","Next"),tr("Liste","List"));
        }
    } else if(page==FILES) {
        header(tr("FICHIERS SD","SD FILES"),v);
        if(fileFilterEdit){
            leftText(8,31,tr("Recherche fichier","Find file"),yellow);
            button(219,25,96,26,tr("Annuler","Cancel"),panelColor);
            leftText(8,49,fileQueryDraft);
            const char *keys="ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_-";
            for(int i=0;i<38;++i){char k[2]={keys[i],0};button(5+(i%10)*31,65+(i/10)*30,29,28,k);}
            button(5,187,150,18,fileSortDraft?tr("Tri : nom","Sort: name"):tr("Tri : dossier","Sort: folder"));
            button(5,208,99,28,tr("Effacer","Delete"));button(109,208,100,28,tr("Tout","All"));button(215,208,100,28,tr("Appliquer","Apply"),green);return;
        }
        if(fileDetails){
            leftText(8,33,fileName,yellow);
            if(!fileTechnical){
                const char *parts[]={libraryPurpose(english),libraryHow(english),libraryExpected(english)};
                const char *titles[]={tr("OBJECTIF","PURPOSE"),tr("UTILISATION","HOW TO USE"),tr("RESULTAT","EXPECTED")};
                for(unsigned j=0;j<3;++j){leftText(8,48+j*44,titles[j],muted);const char *p=parts[j];for(unsigned k=0;k<2&&*p;++k){size_t n=std::min<size_t>(strlen(p),48);if(p[n]&&p[n]!=' '){size_t cut=n;while(cut&&p[cut]!=' ')--cut;if(cut)n=cut;}snprintf(line,sizeof(line),"%.*s",int(n),p);leftText(8,62+j*44+k*12,line);p+=n;while(*p==' ')++p;}}
                if(relatedAsmEntry()){
                    button(5,182,150,23,tr("Details techniques","Technical details"),blue);
                    button(160,182,155,23,tr("Source ASM >","ASM source >"),blue);
                }else button(5,182,310,23,tr("Details techniques","Technical details"),blue);
                button(5,207,150,30,tr("Retour liste","Back to list"));
                button(160,207,155,30,asmFiles?tr("Ouvrir ASM","Open ASM"):tr("Preparer / charger","Prepare / load"),green);return;
            }
            leftText(8,55,libraryPurpose(english));
            leftText(8,75,libraryRequirement(english),muted);
            const auto check=selectedFileCheck();
            if(selectedLibraryEntry&&selectedLibraryEntry->address){snprintf(line,sizeof(line),tr("Adresse catalogue : %04Xh","Catalog address: %04Xh"),selectedLibraryEntry->address);leftText(8,96,line);}
            else leftText(8,96,tr("Adresse non verifiee","Address not verified"),yellow);
            snprintf(line,sizeof(line),tr("Taille fichier : %lu octets","File size: %lu bytes"),(unsigned long)selectedFileBytes);leftText(8,116,line);
            const char *rel=filePath+sizeof("/SouthernCross/PROGRAMS/")-1;
            for(unsigned offset=0;offset<strlen(rel)&&offset<120;offset+=40){snprintf(line,sizeof(line),"%.40s",rel+offset);leftText(8,135+(offset/40)*14,line,muted);}
            leftText(8,174,check.message?check.message:selectedLibraryEntry?tr("Configuration compatible","Configuration compatible"):tr("Prerequis non verifies","Requirements not verified"),check.message?yellow:muted);
            button(5,187,310,17,tr("Notice utilisation","Usage notes"),blue);
            button(5,207,150,30,tr("Retour liste","Back to list"));
            if(!asmFiles&&!hexFiles&&selectedLibraryEntry&&selectedLibraryEntry->address>=0x2000&&fileAddress!=selectedLibraryEntry->address)button(160,207,155,30,tr("Utiliser adresse","Use address"),green);
            else if(check.message&&!asmFiles)button(160,207,155,30,check.target==ROMS?tr("Voir les ROM","View ROMs"):check.target==SERIAL_MONITOR?tr("Transfert terminal","Terminal transfer"):tr("Configurer","Configure"),blue);
            else if(fileSelection>=0)button(160,207,155,30,asmFiles?tr("Ouvrir ASM","Open ASM"):tr("Charger","Load"),green);
            return;
        }
        button(5,25,56,20,"ASM",asmFiles?green:panelColor);
        button(64,25,56,20,"BIN",!asmFiles&&!hexFiles?green:panelColor);
        button(123,25,56,20,"HEX",hexFiles?green:panelColor);
        snprintf(line,sizeof(line),"%s%s %d/%d",tr("Filtre","Filter"),fileQuery[0]?" *":"",fileSelection+1,fileCount);
        button(182,25,133,20,line,panelColor);
        const int first=fileSelection<0?0:(fileSelection/sdRowsPerPage)*sdRowsPerPage;
        for(int i=0;i<sdRowsPerPage;++i){
            const int k=first+i,y=sdRowY+i*sdRowPitch;
            if(k>=fileCount)break;
            lcd.fillRoundRect(4,y,312,25,2,k==fileSelection?green:(i%2?altRow:panelColor));
            const char *relative=asmPaths[k]+sizeof("/SouthernCross/PROGRAMS/")-1;
            const char *slash=strrchr(relative,'/');
            snprintf(line,sizeof(line),"%s %s",k==fileSelection?">":" ",slash?slash+1:relative);
            leftText(8,y+3,line);
            if(slash)snprintf(line,sizeof(line),"   /%.*s",int(slash-relative),relative);
            else snprintf(line,sizeof(line),"   /PROGRAMS");
            leftText(8,y+14,line,k==fileSelection?white:muted);
        }
        if(!fileCount)leftText(8,56,!sdOK?tr("Carte SD non montee","SD not mounted"):fileScanError?tr("Dossier absent / lecture SD","Missing folder / SD read"):fileQuery[0]?tr("Aucun resultat du filtre","No filter results"):tr("Aucun fichier de ce type","No files of this type"),muted);
        char status[54];
        if(notice[0]){
            fitCaption(notice,40,status,sizeof(status));leftText(6,187,status,yellow);
        }
        else if(fileSelection>=0){
            if(selectedLibraryEntry&&selectedLibraryEntry->category==14)snprintf(line,sizeof(line),"%s",tr("Image ROM (non executable en RAM)","ROM image (not a RAM program)"));
            else if(asmFiles)snprintf(line,sizeof(line),"%s",tr("Source ASM modifiable","Editable ASM source"));
            else if(hexFiles)snprintf(line,sizeof(line),"%s",tr("HEX : adresse integree","HEX: embedded address"));
            else snprintf(line,sizeof(line),tr("BIN vers %04Xh","BIN to %04Xh"),fileAddress);
            fitCaption(line,40,status,sizeof(status));leftText(6,187,status,muted);
            if(fileScanLimited)leftText(6,198,tr("Index partiel","Partial index"),yellow);
        }else if(fileScanLimited||fileScanError)leftText(6,187,tr("Index partiel / erreur SD","Partial index / SD error"),yellow);
        const bool valid=sdOK&&fileSelection>=0&&fileSelection<fileCount;
        const bool rom=valid&&selectedLibraryEntry&&selectedLibraryEntry->category==14;
        const bool confirm=valid&&fileConfirmPath[0]&&!strcmp(fileConfirmPath,filePath);
        if(valid)button(260,185,56,20,"INFO",panelColor);
        if(confirm)button(4,207,91,30,tr("Annuler","Cancel"),panelColor);
        else{
            button(4,207,44,30,"<",first>0?blue:panelColor);
            button(51,207,44,30,">",first+sdRowsPerPage<fileCount?blue:panelColor);
        }
        const auto check=valid?selectedFileCheck():LibraryCheck{nullptr,FILES};
        const char *action=!valid?tr("Choisir un fichier","Select a file"):rom?tr("Informations ROM","ROM information"):confirm?tr("Confirmer","Confirm"):asmFiles?tr("Ouvrir dans ASM","Open in ASM"):check.message?tr("Configurer / charger","Configure / load"):tr("Charger en RAM","Load into RAM");
        button(99,207,217,30,action,valid?green:panelColor);
        // Context commands are deliberately not drawn a second time on the list.
        drawerRecord(-40,0,tr("Informations fichier","File information"),blue);
        drawerRecord(-41,0,tr("Rechercher / trier","Search / sort"),blue);
        drawerRecord(-42,0,tr("Actualiser la liste","Refresh list"),blue);
        drawerRecord(-43,0,tr("Sauvegarder RAM en BIN","Save RAM as BIN"),blue);
        if(!asmFiles&&!hexFiles)drawerRecord(-44,0,tr("Adresse de chargement","Load address"),blue);
        drawerRecord(-45,0,tr("Exemples de programmes","Program examples"),blue);
        drawerRecord(-46,0,tr("Reprendre document ASM","Resume ASM document"),blue);
    } else if(page==FILE_OPTIONS) {
        header(fileSaveMode?tr("SAUVER RAM EN BIN","SAVE RAM AS BIN"):tr("ADRESSE FICHIER","FILE ADDRESS"),v);
        label(160,38,fileName,1,yellow);
        if(hexFiles&&!fileSaveMode){label(160,61,tr("Adresse fournie par le HEX","Address supplied by HEX"),1,yellow);}
        else{snprintf(line,sizeof(line),tr("Adresse RAM : %04Xh","RAM address: %04Xh"),fileAddress);label(160,61,line);
        button(5,71,310,27,tr("Adresse RAM (hex)","RAM address (hex)"),panelColor);}
        if(fileSaveMode){
            snprintf(line,sizeof(line),tr("Octets a copier : %u","Bytes to copy: %u"),fileLength);label(160,115,line);
            button(5,126,310,27,tr("Taille en octets (hex)","Length in bytes (hex)"),panelColor);
            button(5,160,310,24,tr("Autre nom BIN automatique","Another automatic BIN name"),blue);
        }else{
            label(160,115,tr("BIN : adresse choisie par toi","BIN: you choose the address"),1,muted);
            label(160,135,tr("HEX : adresse contenue dans le fichier","HEX: address stored in the file"),1,muted);
            label(160,155,tr("Charger place le PC et arrete le Z80","Load sets PC and stops the Z80"),1,muted);
        }
        leftText(7,191,notice,muted);
        button(4,207,fileSaveMode?150:312,30,fileSaveMode?tr("Annuler","Cancel"):tr("Retour fichiers","Back to files"));
        if(fileSaveMode)button(160,207,156,30,tr("Enregistrer BIN","Save BIN"),green);
    } else if(page==SETTINGS) {
        header(tr("REGLAGES","SETTINGS"),v);
        // Keep the 34-pixel hit areas, but reserve a separate status line
        // below each control row instead of drawing over button captions.
        button(5,28,151,22,tr("MATERIEL / PROFIL","HARDWARE PROFILE"),green);
        button(163,28,152,22,tr("CHOISIR ROM","SELECT ROM"),panelColor);
        snprintf(line,sizeof(line),"%s | ROM %s | SD %s",smartProfileName(currentExtensionProfile()),romVersion,sdOK?"OK":"--");
        leftText(7,51,line,muted);
        button(5,67,151,22,tr("ETALONNER","CALIBRATE"),panelColor);
        button(163,67,152,22,english?"EN > FR":"FR > EN",panelColor);
        leftText(7,91,networkStatus,muted);
        button(5,106,151,22,tr("TEST COULEURS","COLOR TEST"),panelColor);
        button(163,106,152,22,tr("TEST SON","SOUND TEST"),panelColor);
#ifdef ARDUINO_ARCH_ESP32
        snprintf(line,sizeof(line),"DRAM %lu Kio | PSRAM %lu Kio",(unsigned long)(heap_caps_get_free_size(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT)/1024),(unsigned long)(heap_caps_get_free_size(MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT)/1024));
        leftText(7,130,line,muted);
#else
        leftText(7,130,tr("Memoire : simulation PC","Memory: PC simulation"),muted);
#endif
        button(5,145,151,18,mpfAudioOn.load()?tr("SON : ON","SOUND: ON"):tr("SON : OFF","SOUND: OFF"),panelColor);
        button(163,145,152,18,tr("REDEM. ROM","RESTART ROM"),panelColor);
        leftText(7,165,sdOK?recoveryLabel():tr("SD indisponible","SD unavailable"),sdRecoveryState==3?yellow:muted);
        button(5,174,310,27,tr("DIAGNOSTIC GENERAL","SYSTEM DIAGNOSTICS"),green);
        homeBar("SOURCES","","");
    } else if(page==COLORS) {
        header("DIAGNOSTIC COULEURS",v);
        const uint16_t colors[]={TFT_RED,TFT_GREEN,TFT_BLUE,TFT_WHITE,TFT_BLACK,0x7BEF};
        const char *names[]={"ROUGE","VERT","BLEU","BLANC","NOIR","GRIS"};
        for(int i=0;i<6;i++)button(5+(i%3)*105,33+(i/3)*75,100,65,names[i],colors[i],1,i==3||i==1?TFT_BLACK:TFT_WHITE);
        label(160,190,"Chaque rectangle doit etre uni.",1,yellow);homeBar("REGLAGES","","");
    } else if(page==HELP) {
        header("AIDE RAPIDE",v);
        const char *help[]={"RESET : demarrage du moniteur", "AD : bascule adresse / donnee", "0-F : saisir en hexadecimal", "+ / - : adresse suivante / precedente", "Fn 0 : executer a l'adresse affichee", "Fn D : relais | Fn E : matrice", "RUN/STOP : horloge CPU virtuelle", "STEP : une instruction Z80", "APPRENDRE : exercices accompagnes"};
        for(int i=0;i<9;i++)label(160,33+i*18,help[i],1);
        homeBar("CLAVIER","GUIDES","");
    }
    if(page==LAB_DUMP && !labEdit){
        drawerRecord(-50,0,tr("Derniere saisie clavier","Last keypad entry"),green);
        drawerRecord(-51,0,tr("Programme charge","Loaded program"),blue);
        drawerRecord(-52,0,"PC",blue);drawerRecord(-53,0,"SP",blue);
        drawerRecord(-54,0,"ROM 0000-1FFF",blue);drawerRecord(-55,0,"RAM 2000-3FFF",blue);
        drawerRecord(-56,0,tr("Toute la memoire","All memory"),blue);
        drawerRecord(-57,0,tr("Retour clavier","Back to keypad"),blue);
    }
    if(page==HOME){drawerRecord(-30,0,tr("SELECTION ROM","SELECT ROM"),green);drawerRecord(-31,0,tr("COMPARATIF ROM","ROM COMPARISON"),blue);}
    if(page==HOME||page==SETTINGS)drawerRecord(-32,0,"FR / EN",blue);
    if(page==PROFILE_SELECT&&smartProfileOpen&&smartRequest.general){
        drawerRecord(-30,0,tr("ROM (expert)","ROM (expert)"),blue);
        drawerRecord(-61,0,tr("Rack cartes (expert)","Card rack (expert)"),blue);
    }
    if(extensionWorkbench(page) && !legacyPicker){
        drawExtensionProgram(v);drawExtensionActions(v);
        if(v.contextSize)drawerRecord(-71,0,sourceOpenArmedPage==page?tr("Confirmer source ASM","Confirm ASM source"):tr("Source ASM chargee","Loaded ASM source"),green);
        drawerRecord(-62,0,tr("Rack extensions","Extension rack"),blue);
        if(page==EXT_MATRIX){
            drawerRecord(-63,0,tr("Couleur LED","LED colour"),blue);
            drawerRecord(-64,0,v.dualMatrix?tr("Une matrice SC4","Single SC4"):tr("Deux matrices SC4","Dual SC4"),blue);
        }
        if(page==EXT_MATRIX||page==EXT_RELAYS)drawerRecord(-65,0,tr("Choisir une demo","Choose demo"),blue);
        if(page==EXT_ALED||page==EXT_LCD){
            drawerRecord(-66,0,tr("Installer / retirer","Install / remove"),blue);
            drawerRecord(-70,0,tr("Clavier 0-F","Keypad 0-F"),blue);
        }
        if(page==EXT_LCD)drawerRecord(-67,0,tr("Format LCD 16x2 / 20x4","LCD size 16x2 / 20x4"),blue);
    }
    if (aboutFor(page)) {
        // Keep configuration in the contextual menu on dedicated workspaces.
        if(!extensionWorkbench(page)){
        lcd.fillRect(143,2,41,18,panelColor);
        button(143,2,41,18,"INFO",blue);
        button(110,2,32,18,tr("PROF","CFG"),extensionConfigReady(page)?green:blue);
        }
        drawerRecord(-4,0,tr("PROFIL / CONFIGURATION","PROFILE / SETUP"),green);
        drawerRecord(-3,0,tr("A PROPOS","ABOUT"),green);
    }
    if (hasCardDiagnostic(page)) drawerRecord(-2, 0, "TRACE I/O", green);
    if (workshopCount(page)) drawerRecord(-1, 0, "EXEMPLES Z80", green);
    if(page==ADV_DEBUG || page==LISTING)drawerRecord(-82,0,tr("Laboratoire interruptions","Interrupt laboratory"),green);
    if(page==LAB_DUMP||page==LAB_DIS||page==LAB_REG||page==ADV_DEBUG||page==REGISTERS||page==FILES||page==EXT_IO_LIVE||page==KEYBOARD||page==LISTING||page==LAB_ASM||page==IRQ_LAB||page==EXT_WORKSHOP||page==PROGRAMS){
        // Split a long identity over menu tiles; these are read-only.
        char id[64];snprintf(id,sizeof(id),"%s%s",v.context,v.contextChanged?" *":"");
        for(unsigned offset=0;offset<strlen(id);offset+=24){char part[36];snprintf(part,sizeof(part),"%s%.24s",offset?"":"RAM: ",id+offset);drawerRecord(-90-int(offset/24),0,part,green);}
    }
    drawerCapture=false;drawQuickBar(v);lcd.endWrite();
}
// A short tap is stretched without blocking the UI. A second tap can wait
// for the encoder's data-available line to return low between keys.
void serviceKey() {
    uint32_t now = millis();
    if (activeKey >= 0 && !fingerOnKey && now-keyDown >= 100) {
        takeCPU(); machine.hw.release(); giveCPU();
        activeKey = -1;
        releaseAt = now;
        releasePending = true;
    }
    if (releasePending && now-releaseAt >= 80) releasePending = false;
    if (activeKey < 0 && !releasePending && pendingKey >= 0) {
        activeKey = pendingKey;
        pendingKey = -1;
        keyDown = now;
        takeCPU(); machine.hw.press(activeKey); giveCPU();
    }
}
void leaveGuide() {
    if(!guideActive)return;
    takeCPU();memcpy(machine.hw.ram,guideBackup,sizeof(guideBackup));rate=guideOldRate;resetMachine();giveCPU();
    guideActive=false;autoGuide=false;
}
void scanFiles();
void selectFile(const char *name);
static void selectIndexedFile(int index);
static void chooseFileFormat(unsigned kind);
void go(Page target) {
    if(returnWorkspace(page) && extensionDebugChain(target))extensionDebugReturn=page;
    else if(page==EXT_WORKSHOP && extensionDebugChain(target) && extensionWorkbench(workshopReturn))extensionDebugReturn=workshopReturn;
    else if(!extensionDebugChain(target))extensionDebugReturn=HOME;
    if(target!=page){extensionLoadArmed=HOME;sourceOpenArmedPage=HOME;extensionActionNotice[0]=0;extensionInputOpen=false;}
    if(page==FILE_OPTIONS&&target!=FILE_OPTIONS&&sdSaveContext){
        asmFiles=sdSavedASM;hexFiles=sdSavedHEX;
        fileAddress=sdSavedAddress;fileLength=sdSavedLength;
        snprintf(filePath,sizeof(filePath),"%s",sdSavedPath);
        snprintf(fileName,sizeof(fileName),"%s",sdSavedName);
        sdSaveContext=false;
        notice[0]=0;
    }
    if(target!=page){legacyPicker=false;academyCategoryView=false;examplePending=-1;}
    if(page==SYSTEM_DIAGNOSTIC && target!=page) {cancelSystemDiagnostics();touchTiming.pause();}
    if(page==PROFILE_SELECT && target!=PROFILE_SELECT){profileReturn=EXT_HUB;pendingDual=false;smartProfileOpen=false;}
    if(target!=page){fileTechnical=false;bpManager=bpClearPending=false;fileFilterEdit=fileDetails=false;fileConfirmPath[0]=0;pendingROM=-1;memConfirm=false;memEraseConfirm=false;flagHelp=-1;if(!((page==LISTING||page==LAB_REG)&&(target==LISTING||target==LAB_REG)))debugFlagsValid=false;}
    drawerOpen=false;drawerClosing=false;drawerVelocity=0;drawerWidth=0;
    if(target==PROGRAMS && page!=PROGRAMS)openProgramCategories();
    if(target==ADV_DEBUG && page!=ADV_DEBUG) {advancedTab=4;advancedFrozen=advancedHelp=advancedDemoPending=false;advancedDemoNotice[0]=0;traceOffset=0;}
    if(target!=SERIAL_MONITOR) serialOptions=false;
    if(target==ADV_DEBUG && page!=ADV_DEBUG) advancedFromSerial = page==SERIAL_MONITOR || page==SERIAL_REFERENCE;
    if(page==SERIAL_ACADEMY && target!=SERIAL_ACADEMY)academyLeave();
    if(page!=target)restoreArmed=false;
    if(target!=FILE_OPTIONS)fileSaveMode=false;
    if(guideActive && target!=GUIDE)leaveGuide();
    if (serialPage() && target != SERIAL_MONITOR && target != SERIAL_ACADEMY && serialBooting) {
        cancelSerialBoot();
    }
    takeCPU();
    if(page==KEYBOARD && target!=KEYBOARD){
        const bool changed=machine.hw.keypadWriteRevision!=memorySeenKeypadRevision;
        const bool displayChanged=machine.hw.keypadLastWrite<0 && machine.hw.keypadDisplayedAddress()!=memorySeenDisplay;
        if(changed || displayChanged || target==LAB_DUMP){
            // Direct navigation follows the currently displayed address, even
            // if the last confirmed write was in another block.
            if(!focusKeypadMemory(target==LAB_DUMP) && target==LAB_DUMP)
                snprintf(memoryNotice,sizeof(memoryNotice),"%s",tr("Adresse clavier inconnue","Unknown keypad address"));
        }
    }
    if(target==LAB_DUMP)memoryMove(0);
    machine.hw.keypadTracking=target==KEYBOARD;
    machine.hw.keypadTarget=-1;
    machine.hw.release();activeKey=pendingKey=-1;fingerOnKey=releasePending=false;
    // Assembly and the instruction debugger enter a stable stopped state.
    if ((target==LAB_ASM || target==LISTING) && running) toggleRun();
    giveCPU();
    labEdit=0;asmNewPending=false;asmHelp=false;quickOperand=false;disDetail=disFromDebugger=false;lastBPAddress=-1;labDataValid=false;page=target;if(target==FILES){scanFiles();if(fileSelection<0&&fileCount){selectIndexedFile(0);}}dirty=true;
}
void startGuide(int n,bool automatic=false) {
    if(n<0 || n>=lessonCount)return;
    if(selectedROM!=5 || machine.hw.aciaEnabled){go(ROMS);snprintf(romStatus,sizeof(romStatus),"%s",tr("Exercice : ROM 1.8 originale requise","Lesson requires original ROM 1.8"));return;}
    if((machine.hw.aciaEnabled || !machine.hw.legacyIOEnabled) && (n==12 || n==13)){go(EXT_HUB);snprintf(extensionNotice,sizeof(extensionNotice),"Choisir CLASSIC PLUS pour demo IO");return;}
    takeCPU();
    if(!guideActive){memcpy(guideBackup,machine.hw.ram,sizeof(guideBackup));guideOldRate=rate;}
    else memcpy(machine.hw.ram,guideBackup,sizeof(guideBackup));
    lessonIndex=n;
    prepareLesson(machine,n);
    resetMachine();
    if(lessons[n].check==Check::Program){
        identifyProgram(lessons[n].title,0x2100,sizeof(additionCode));
    }
    rate=4000000;guideAt=machine.hw.cycles;
    giveCPU();
    guideActive=true;autoGuide=automatic;guideStep=0;guidePhase=0;guidePass=false;wrongKey=false;guideHint=false;page=GUIDE;dirty=true;
}
void guideKey(int key) {
    if(guidePhase!=1)return;
    if(key!=lessons[lessonIndex].keys[guideStep]){wrongKey=true;guideHint=false;dirty=true;return;}
    takeCPU();if(!running){giveCPU();return;}machine.hw.press(key);guideAt=machine.hw.cycles;giveCPU();
    wrongKey=false;guideHint=false;
    activeKey=key;guidePhase=2;dirty=true;
}
void guideTick() {
    if(page!=GUIDE || !guideActive)return;
    takeCPU();
    const uint64_t elapsed=machine.hw.cycles-guideAt;
    const bool run=running;
    giveCPU();
    if(!run)return;

    switch(guidePhase) {
        case 0: // Wait for the real ROM to complete its initialization.
            if(elapsed>=8000000) {
                guidePhase=1;
                dirty=true;
            }
            break;
        case 1: // Wait for a user key, or inject the same key in demo mode.
            if(autoGuide)guideKey(lessons[lessonIndex].keys[guideStep]);
            break;
        case 2: // Keep the encoder asserted for 800,000 virtual T-states.
            if(elapsed>=800000) {
                takeCPU();
                machine.hw.release();
                guideAt=machine.hw.cycles;
                giveCPU();
                activeKey=-1;
                guidePhase=3;
                dirty=true;
            }
            break;
        case 3: // Allow time for key release, debounce and monitor update.
            if(elapsed>=1200000) {
                ++guideStep;
                guidePhase=guideStep==lessons[lessonIndex].count?4:1;
                takeCPU();
                guideAt=machine.hw.cycles;
                giveCPU();
                dirty=true;
            }
            break;
        case 4: // Validate the actual memory, display or peripheral output.
            if(elapsed>=6000000) {
                takeCPU();
                guidePass=checkLesson(machine,lessonIndex);
                giveCPU();
                guidePhase=5;
                dirty=true;
                if(guidePass && autoGuide && (lessonIndex==12||lessonIndex==13)) {
                    page=lessonIndex==12?EXT_RELAYS:EXT_MATRIX;
                }
            }
            break;
        default:
            break;
    }
}
void loadAddition() {
    if((machine.hw.aciaEnabled || !machine.hw.legacyIOEnabled || machine.hw.dualMatrix) && programs[programIndex].relay){
        profileReturn=PROGRAMS;pendingDual=false;go(PROFILE_SELECT);
        snprintf(extensionNotice,sizeof(extensionNotice),"%s",tr("Choisir CLASSIC PLUS pour relais","Choose CLASSIC PLUS for relays"));return;
    }
    takeCPU();resetMachine();running=false;++clockEpoch;
    const auto &p=programs[programIndex];
    labAsmPC=labEntry=0x2100;labDisAddress=0x2100;labAsmPreview=false;fileAddress=0x2100;fileLength=p.size;
    memcpy(machine.hw.ram+0x100,p.code,p.size);machine.hw.write(p.result,0);memoryAddress=p.result;workshopLoaded=true;loadedProgram=programIndex;identifyProgram(programTitle(programIndex),0x2100,p.size);machine.cpu.pc=0x2100;machine.cpu.sp=userStack();giveCPU();
    go(LISTING);
}
bool validProgramName(const char *name, bool hex) {
    size_t n=strlen(name);
    if(n<5 || n>32 || name[n-4]!='.' || (name[n-3]|32)!=(hex?'h':'b') || (name[n-2]|32)!=(hex?'e':'i') || (name[n-1]|32)!=(hex?'x':'n'))return false;
    for(size_t i=0;i<n-4;i++) {
        char c=name[i];
        if(!((c>='0'&&c<='9')||(c>='a'&&c<='z')||(c>='A'&&c<='Z')||c=='_'||c=='-'))return false;
    }
    return true;
}
bool validBinName(const char *name) { return validProgramName(name,false); }
void selectFile(const char *name) {
    if(!validProgramName(name,hexFiles))return;
    asmFiles=false;fileConfirmPath[0]=0;selectedLibraryEntry=nullptr;
    snprintf(fileName,sizeof(fileName),"%s",name);
    snprintf(filePath,sizeof(filePath),"%s/%s",hexFiles?hexDir:binDir,fileName);
    selectedFileBytes=0;
    if(sdOK && !SD_MMC.exists(filePath)){
        char legacy[112];snprintf(legacy,sizeof(legacy),"/SouthernCross/PROGRAMS/%s",fileName);
        if(SD_MMC.exists(legacy))strcpy(filePath,legacy);
    }
    if(sdOK){File f=SD_MMC.open(filePath,FILE_READ);if(f&&!f.isDirectory())selectedFileBytes=f.size();if(f)f.close();}
}
// The index stores exact paths. Equal basenames in different folders are distinct.
static void selectIndexedFile(int index){
    if(index<0 || index>=fileCount)return;
    fileSelection=index;
    fileConfirmPath[0]=0;
    snprintf(filePath,sizeof(filePath),"%s",asmPaths[index]);
    snprintf(fileName,sizeof(fileName),"%s",fileNames[index]);
    selectedFileBytes=0;
    File f=SD_MMC.open(filePath,FILE_READ);
    if(f && !f.isDirectory())selectedFileBytes=f.size();
    if(f)f.close();
    identifyLibraryFile();
}
void scanFiles() {
    ++fileIndexRevision;
    fileCount=0;fileSelection=-1;selectedFileBytes=0;fileConfirmPath[0]=0;selectedLibraryEntry=nullptr;
    fileScanLimited=fileScanError=false;
    if(!sdOK)return;
    if(!fileNameBuffer){
#if defined(ARDUINO_ARCH_ESP32)
        fileNameBuffer.reset(static_cast<char*>(heap_caps_malloc(160*64,MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT)));
#else
        fileNameBuffer=makeScratch<char>(160*64);
#endif
        if(fileNameBuffer){fileNames=reinterpret_cast<char (*)[64]>(fileNameBuffer.get());fileCapacity=160;}
    }
    scanProgramPaths(asmFiles?2:hexFiles?1:0,fileCapacity);
    fileScanLimited=asmScanLimited;fileScanError=asmScanError;
    unsigned kept=0;
    for(unsigned i=0;i<asmPathCount;++i)if(containsFileText(asmPaths[i]+sizeof("/SouthernCross/PROGRAMS/")-1,fileQuery)){
        if(kept!=i)strcpy(asmPaths[kept],asmPaths[i]);++kept;
    }
    asmPathCount=kept;
    if(fileSortName)for(unsigned i=1;i<kept;++i){
        char path[112];strcpy(path,asmPaths[i]);unsigned j=i;
        while(j && strcmp(strrchr(asmPaths[j-1],'/')+1,strrchr(path,'/')+1)>0){strcpy(asmPaths[j],asmPaths[j-1]);--j;}
        strcpy(asmPaths[j],path);
    }
    fileCount=int(asmPathCount);
    for(int i=0;i<fileCount;++i){
        const char *base=strrchr(asmPaths[i],'/');
        snprintf(fileNames[i],sizeof(fileNames[i]),"%s",base?base+1:asmPaths[i]);
        if(!strcmp(filePath,asmPaths[i]))fileSelection=i;
    }
    if(fileSelection>=0)selectIndexedFile(fileSelection);
}
static void chooseFileFormat(unsigned kind){
    if(asmFiles!=(kind==2) || hexFiles!=(kind==1))fileName[0]=filePath[0]=0;
    asmFiles=kind==2;hexFiles=kind==1;
    notice[0]=fileConfirmPath[0]=0;
    scanFiles();if(fileSelection<0&&fileCount)selectIndexedFile(0);dirty=true;
}
void browseFile(int dir) {
    if(fileCount)selectIndexedFile(fileSelection<0?(dir>0?0:fileCount-1):(fileSelection+fileCount+dir)%fileCount);
    notice[0]=0;dirty=true;
}
void newFileName() {
    if(!sdOK)return;
    asmFiles=hexFiles=false;
    for(int i=1;i<=999;i++){char name[20];snprintf(name,sizeof(name),"PROG%03d.bin",i);selectFile(name);if(newSDPathAvailable(programFile)){dirty=true;return;}}
    snprintf(notice,sizeof(notice),"%s",tr("Aucun nom automatique libre","No free automatic filename"));dirty=true;
}
static bool fileNeedsNeo();
bool fileOperation(bool save) {
    bool success=false;
    if(asmFiles)return false;
    if(!save && sdOK && !readableSDPath(programFile)){snprintf(notice,sizeof(notice),"%s",tr("Recuperation SD requise","SD recovery required"));dirty=true;return false;}
    if(!save){takeCPU();bool transfer=machine.hw.advanced.transfer!=0;giveCPU();if(transfer){snprintf(notice,sizeof(notice),"%s",tr("Terminer le transfert CF","Finish CF transfer"));dirty=true;return false;}}
    if(!save && selectedLibraryEntry && selectedLibraryEntry->category==14){snprintf(notice,sizeof(notice),"%s",tr("Image ROM : pas un programme RAM","ROM image: not a RAM program"));dirty=true;return false;}
    if(!save && !machine.hw.neoMode && fileNeedsNeo()){
        snprintf(notice,sizeof(notice),"%s",tr("ROM SCNEO 1.0 requise","SCNEO 1.0 ROM required"));dirty=true;return false;
    }
    if(!sdOK){snprintf(notice,sizeof(notice),"%s",tr("SD absente","SD unavailable"));dirty=true;return false;}
    auto dataBuffer = makeScratch<uint8_t>(Hardware::Size);
    if (!dataBuffer) { snprintf(notice,sizeof(notice),"%s",tr("RAM insuffisante (BIN/HEX)","Not enough RAM (BIN/HEX)")); dirty=true; return false; }
    uint8_t *data = dataBuffer.get();
    if(hexFiles) {
        if(save) { snprintf(notice,sizeof(notice),"%s",tr("Sauver en BIN via PARAM.","Save as BIN via options")); dirty=true; return false; }
        constexpr size_t textCapacity = 32769;
        auto textBuffer = makeScratch<char>(textCapacity);
        auto maskBuffer = makeScratch<uint8_t>(Hardware::Size);
        if (!textBuffer || !maskBuffer) { snprintf(notice,sizeof(notice),"%s",tr("RAM insuffisante (HEX)","Not enough RAM (HEX)")); dirty=true; return false; }
        char *text = textBuffer.get();
        uint8_t *mask = maskBuffer.get();
        File f=SD_MMC.open(programFile,FILE_READ);
        size_t n=f?f.size():0;
        bool ok=f&&!f.isDirectory()&&n&&n<textCapacity&&f.read(reinterpret_cast<uint8_t*>(text),n)==n&&f.size()==n;
        if(f)f.close();
        unsigned first=0,last=0;
        if(ok) { text[n]=0; ok=memchr(text,0,n)==nullptr && decodeSDHex(text,data,mask,first,last,userRAMEnd()); }
        if(ok && last>userRAMEnd())ok=false;
        if(ok) {
            takeCPU();
            if(machine.hw.advanced.transfer){giveCPU();snprintf(notice,sizeof(notice),"%s",tr("Terminer le transfert CF","Finish CF transfer"));dirty=true;return false;}
            resetMachine(); running=false; ++clockEpoch;
            for(unsigned i=0;i<8192;++i) if(mask[i]) machine.hw.ram[i]=data[i];
            fileAddress=first; fileLength=last-first;
            labEntry=labAsmPC=labDisAddress=first; labAsmPreview=false;
            machine.cpu.pc=first; machine.cpu.sp=userStack(); workshopLoaded=true; memoryAddress=first; identifyProgram(fileName,first,last-first);
            for(unsigned i=0;i<8192;++i)if(mask[i] && machine.hw.ram[i]!=data[i]){ok=false;break;}
            giveCPU();
        }
        snprintf(notice,sizeof(notice),ok?tr("HEX verifie - PC positionne","HEX verified - PC set"):tr("HEX invalide / hors RAM","Invalid HEX / outside RAM")); dirty=true; return ok;
    }
    if(fileAddress<0x2000||fileAddress>=0x4000){snprintf(notice,sizeof(notice),"%s",tr("Adresse hors RAM","Address outside RAM"));dirty=true;return false;}
    if(save){
        if(!newSDPathAvailable(programFile)){snprintf(notice,sizeof(notice),"%s",tr("Existe / recuperation : autre nom","Exists / recovery: choose another name"));dirty=true;return false;}
        if(!fileLength||fileLength>0x4000-fileAddress){snprintf(notice,sizeof(notice),"%s",tr("Taille hors RAM","Size outside RAM"));dirty=true;return false;}
        SD_MMC.mkdir("/SouthernCross");SD_MMC.mkdir("/SouthernCross/PROGRAMS");SD_MMC.mkdir(binDir);
        takeCPU();memcpy(data,machine.hw.ram+fileAddress-0x2000,fileLength);giveCPU();
        bool ok=saveNewVerifiedSD(programFile,data,fileLength);
        success=ok;
        snprintf(notice,sizeof(notice),ok?tr("Sauvegarde verifiee","Verified save"):tr("Echec : verifier SD / .tmp","Failed: check SD / .tmp"));
    }else{
        File f=SD_MMC.open(programFile,FILE_READ);size_t n=f?f.size():0;
        bool ok=f&&!f.isDirectory()&&n&&fileAddress<userRAMEnd()&&n<=userRAMEnd()-fileAddress&&f.read(data,n)==n&&f.size()==n;if(f)f.close();
        if(ok){takeCPU();if(machine.hw.advanced.transfer){giveCPU();snprintf(notice,sizeof(notice),"%s",tr("Terminer le transfert CF","Finish CF transfer"));dirty=true;return false;}resetMachine();running=false;++clockEpoch;labEntry=labAsmPC=labDisAddress=fileAddress;labAsmPreview=false;memcpy(machine.hw.ram+fileAddress-0x2000,data,n);machine.cpu.pc=fileAddress;machine.cpu.sp=userStack();workshopLoaded=true;memoryAddress=fileAddress;identifyProgram(fileName,fileAddress,n);
            ok=memcmp(machine.hw.ram+fileAddress-0x2000,data,n)==0;
            giveCPU();fileLength=n;}
        success=ok;
        bool allZero=ok;
        if(ok)for(size_t i=0;i<n;++i)if(data[i]){allZero=false;break;}
        snprintf(notice,sizeof(notice),"%s",ok?(allZero?tr("Charge : tous octets 00h (NOP)","Loaded: all bytes 00h (NOP)"):tr("RAM relue - PC positionne","RAM verified - PC set")):tr("Lecture / verification RAM echouee","Read / RAM verification failed"));
    }
    scanFiles();dirty=true;return success;
}
static bool fileNeedsNeo(){
    const char prefix[]="SCNEO_";
    for(unsigned i=0;i<sizeof(prefix)-1;++i)if(toupper((unsigned char)fileName[i])!=prefix[i])return false;
    return true;
}
// Monitor-return programs require a real monitor call frame. Transfer the
// selected file through the native serial loader, rather than running RET
// from an empty debugger stack. Never send partial records.
static bool transferCatalogSerialFile(){
    if(!sdOK||asmFiles||!selectedLibraryEntry||selectedLibraryEntry->address!=0x2100)return false;
    if(!serialReady||!terminal.prompt()){
        go(SERIAL_MONITOR);
        serialMessage(tr("DEMARRER, puis revenir aux fichiers SD","START, then return to SD files"));
        return false;
    }
    auto text=makeScratch<char>(4096);
    if(!text){snprintf(notice,sizeof(notice),"%s",tr("RAM insuffisante","Not enough RAM"));return false;}
    File f=SD_MMC.open(filePath,FILE_READ);
    const size_t n=f?f.size():0;
    bool ok=f&&!f.isDirectory()&&n&&n==selectedFileBytes;
    if(ok&&hexFiles){
        ok=n<4096&&f.read(reinterpret_cast<uint8_t*>(text.get()),n)==n;
        if(ok){text.get()[n]=0;ok=memchr(text.get(),0,n)==nullptr;}
    }else if(ok){
        size_t used=0;unsigned offset=0;
        while(ok&&offset<n){
            uint8_t bytes[16];const unsigned len=std::min<unsigned>(16,n-offset),addr=0x2100+offset;
            if(f.read(bytes,len)!=len||addr+len>0x3800||used+13+2*len>=4096){ok=false;break;}
            unsigned sum=len+(addr>>8)+(addr&255);
            used+=snprintf(text.get()+used,4096-used,":%02X%04X00",len,addr);
            for(unsigned i=0;i<len;++i){used+=snprintf(text.get()+used,4096-used,"%02X",bytes[i]);sum+=bytes[i];}
            used+=snprintf(text.get()+used,4096-used,"%02X\n",(-sum)&255);offset+=len;
        }
        if(ok&&used+12<4096)snprintf(text.get()+used,4096-used,":00000001FF\n");else ok=false;
    }
    if(f)f.close();
    if(!ok){snprintf(notice,sizeof(notice),"%s",tr("Fichier invalide / trop long pour terminal","Invalid file / too long for terminal"));dirty=true;return false;}
    go(SERIAL_MONITOR);
    if(!sendSerialHex(text.get()))return false;
    serialMessage(tr("HEX envoye : attendre > puis G2100","HEX sent: wait for > then G2100"));
    return true;
}
static void openSelectedProgram();
static bool selectRelatedAsm(){
    const auto *entry=relatedAsmEntry();if(!entry)return false;
    char target[112];snprintf(target,sizeof(target),"/SouthernCross/PROGRAMS/%s",entry->path);
    // Validate before changing the current selection or editor.
    File f=SD_MMC.open(target,FILE_READ);uint8_t buf[128];size_t remaining=entry->size;uint32_t hash=2166136261u;
    bool ok=f&&!f.isDirectory()&&f.size()==remaining;
    while(ok&&remaining){size_t n=std::min(remaining,sizeof(buf));if(f.read(buf,n)!=n){ok=false;break;}for(size_t j=0;j<n;++j)hash=(hash^buf[j])*16777619u;remaining-=n;}
    if(f)f.close();
    if(!ok||remaining||hash!=entry->hash){snprintf(notice,sizeof(notice),"%s",tr("Source absente ou modifiee","Source missing or modified"));dirty=true;return false;}
    fileDetails=fileTechnical=false;fileQuery[0]=0;chooseFileFormat(2);
    for(int i=0;i<fileCount;++i)if(!strcmp(asmPaths[i],target)){selectIndexedFile(i);snprintf(notice,sizeof(notice),"%s",tr("Source selectionnee : ouvrir ASM","Source selected: open ASM"));dirty=true;return true;}
    snprintf(notice,sizeof(notice),"%s",tr("Source hors index SD","Source outside SD index"));dirty=true;return false;
}
static void fileDetailAction(){
    fileDetails=false;dirty=true;identifyLibraryFile();
    if(!asmFiles&&!hexFiles&&selectedLibraryEntry&&selectedLibraryEntry->address>=0x2000&&fileAddress!=selectedLibraryEntry->address){fileAddress=selectedLibraryEntry->address;return;}
    const auto check=selectedFileCheck();
    if(check.target==SERIAL_MONITOR&&!asmFiles){transferCatalogSerialFile();return;}
    if(check.message&&!asmFiles&& (check.target==ROMS || check.target==SERIAL_MONITOR))go(check.target);else openSelectedProgram();
}
static void openSelectedProgram(){
    if(fileSelection<0 || fileSelection>=fileCount || !sdOK)return;
    identifyLibraryFile();
    if(!asmFiles){
        const auto check=selectedFileCheck();
        if(check.message){
            if(check.target==ROMS || check.target==SERIAL_MONITOR){snprintf(notice,sizeof(notice),"%s",check.message);fileDetails=true;dirty=true;return;}
            if(!prepareCatalogProgram(selectedLibraryEntry,200,222))return;
        }
        if(!hexFiles&&selectedLibraryEntry&&selectedLibraryEntry->address&&fileAddress!=selectedLibraryEntry->address){fileDetails=true;dirty=true;return;}
        if(running || libraryStem(selectedLibraryEntry,"SRAM_FULL")|| (selectedLibraryEntry&&selectedLibraryEntry->category==10)){
            if(strcmp(fileConfirmPath,filePath)){snprintf(fileConfirmPath,sizeof(fileConfirmPath),"%s",filePath);snprintf(notice,sizeof(notice),"%s",running?tr("RUN : confirmer arret et chargement","RUN: confirm stop and load"):tr("Confirmer : test ecrase donnees","Confirm: test overwrites data"));dirty=true;return;}
        }
        fileConfirmPath[0]=0;if(fileOperation(false))go(LISTING);return;
    }
    const bool needsNeo=fileNeedsNeo() && !machine.hw.neoMode;
    if(labAsmLine[0]){snprintf(notice,sizeof(notice),"%s",tr("Valider/annuler ligne ASM avant ouverture","Finish or cancel ASM line first"));dirty=true;return;}
    if(labSource[0] && strcmp(fileConfirmPath,filePath)){
        snprintf(fileConfirmPath,sizeof(fileConfirmPath),"%s",filePath);
        snprintf(notice,sizeof(notice),"%s",tr("Confirmer : remplacer source ASM","Confirm: replace ASM source"));dirty=true;return;
    }
    if(!openWorkshopSource(filePath)){
        snprintf(notice,sizeof(notice),"%s",sourceImportError);dirty=true;return;
    }
    sourceLibraryEntry=selectedLibraryEntry;sourceLibraryHash=sdHash(reinterpret_cast<const uint8_t*>(labSource),strlen(labSource));sourceLibraryAddress=labAsmPC;
    go(LAB_ASM);
    labSourceView=true;labSourceFiles=false;asmBrowse=false;exampleBrowse=false;
    labLineMenu=false;labSourcePreview=false;labSelected=-1;
    labStatus(needsNeo?tr("Source ouverte : ROM SCNEO requise","Source opened: SCNEO ROM required"):tr("Source ouverte. Assembler pour charger","Source opened. Assemble to load"));
}
static void sdBrowsePage(int direction){
    if(fileSelection<0||!fileCount)return;
    const int first=(fileSelection/sdRowsPerPage)*sdRowsPerPage;
    const int next=first+direction*sdRowsPerPage;
    if(next>=0&&next<fileCount){selectIndexedFile(next);notice[0]=0;dirty=true;}
}
static void sdMenuAction(int command){
    if(page!=FILES||fileFilterEdit||fileDetails)return;
    fileConfirmPath[0]=0;notice[0]=0;
    switch(command){
        case -40: if(fileSelection>=0){fileTechnical=false;fileDetails=true;}break;
        case -41: snprintf(fileQueryDraft,sizeof(fileQueryDraft),"%s",fileQuery);fileSortDraft=fileSortName;fileFilterEdit=true;break;
        case -42: scanFiles();if(fileSelection<0&&fileCount)selectIndexedFile(0);break;
        case -43:
            if(sdOK){
                sdSaveContext=true;sdSavedASM=asmFiles;sdSavedHEX=hexFiles;
                sdSavedAddress=fileAddress;sdSavedLength=fileLength;
                snprintf(sdSavedPath,sizeof(sdSavedPath),"%s",filePath);
                snprintf(sdSavedName,sizeof(sdSavedName),"%s",fileName);
                fileSaveMode=true;newFileName();
                snprintf(notice,sizeof(notice),"%s",tr("Verifier adresse et taille avant ecriture","Check address and length before writing"));
                go(FILE_OPTIONS);
            }break;
        case -44: if(!asmFiles&&!hexFiles){fileSaveMode=false;go(FILE_OPTIONS);}break;
        case -45: go(PROGRAMS);break;
        case -46: go(LAB_ASM);labSourceView=true;labSourceFiles=false;labLineMenu=false;labSourcePreview=false;break;
    }
    dirty=true;
}
void handleTap(int x,int y);
void touchPoll() {
    if(!guideActive)serviceKey();
    int16_t rx,ry;
    bool &held=physicalTouchHeld;
    static uint32_t lastContact=0, repeatAt=0;
    static bool repeatStep=false, serialDrag=false, dragged=false;
    static int dragY=0;
    static Page contactPage=HOME;
    static bool drawerGesture=false, drawerMoved=false, edgeGesture=false;
    static bool photoDrag=false;
    static bool sdDrag=false;static int sdDragX=0,sdDragY=0,sdLastY=0;static bool sdMoved=false;
    static bool memDrag=false,memMoved=false,memRail=false;
    static int memX=0,memY=0,memOriginY=0;
    static bool asmDrag=false, asmMoved=false; static int asmX=0,asmY=0,asmStartY=0;
    static int drawerX=0, drawerY=0, drawerInitialY=0, dragVelocity=0;
    static uint32_t dragAt=0;

    if(held && page!=contactPage){
        drawerGesture=edgeGesture=memDrag=asmDrag=sdDrag=photoDrag=serialDrag=repeatStep=false;
    }
    const uint32_t pollStarted=micros();
    stabilityTouchPoll(pollStarted);
    if(page==SYSTEM_DIAGNOSTIC && systemHardwareView)touchTiming.poll(pollStarted);
    else touchTiming.pause();
    if(!rawTouch(rx,ry)) {
        if(held && millis()-lastContact>=20){
            if(drawerGesture){
                if(!drawerMoved && drawerOpen){
                    if(drawerInitialY<24) {
                        bool left=drawerX<44;
                        if((left || drawerX>=276) && left!=drawerLeft) {drawerSet(false);drawerClosing=false;drawerWidth=0;drawerLeft=left;drawerSet(true);}
                        else drawerSet(false);
                    }
                    else if(drawerLeft ? drawerX>=drawerMaxWidth : drawerX<320-drawerMaxWidth)drawerSet(false);
                    else if(drawerInitialY>=25 && drawerWidth==drawerMaxWidth){
                        int index=(drawerInitialY-25+drawerScroll)/drawerTile;
                        if((drawerInitialY-25+drawerScroll)%drawerTile>=40) { /* tile gap */ }
                        else if(index>=drawerTotal()) { /* empty space */ }
                        else if(!drawerLeft){const Page dest=drawerGlobalDestination(index);drawerSet(false);if(dest!=page){if(dest==PROFILE_SELECT)openHardwareSetup();else go(dest);}}
                        else if(index<drawerCount){
                            auto a=drawerActions[index];drawerSet(false);
                            // A running program can halt while the drawer is open.
                            const bool runNow=running.load();
                            if(a.x==-30) go(ROMS);
                            else if(a.x==-31) go(ROM_COMPARE);
                            else if(a.x==-32) toggleLanguage();
                            else if(a.x==-58) go(LAB_DUMP);
                            else if(a.x==-59 || a.x==-60) runLoadedOutput(a.x==-59?EXT_RELAYS:EXT_MATRIX);
                            else if(a.x==-61 || a.x==-62) go(EXT_HUB);
                            else if(a.x==-63) cycleMatrixColor();
                            else if(a.x==-64) smartEnsure(EXT_MATRIX,!machine.hw.dualMatrix,-1,-1);
                            else if(a.x==-65) {legacyPicker=true;dirty=true;}
                            else if(a.x==-66) handleScienceTap(80,55);
                            else if(a.x==-67) {lcdWide=!lcdWide;dirty=true;}
                            else if(a.x==-68 || a.x==-69) returnToExtension(a.x==-69);
                            else if(a.x==-70) {extensionInputOpen=true;dirty=true;}
                            else if(a.x==-71) openLoadedSource();
                            else if(a.x==-72) editorSourceBreakpoint();
                            else if(a.x==-73) irqGuide();
                            else if(a.x==-74) go(LISTING);
                            else if(a.x==-75){go(ADV_DEBUG);advancedTab=1;}
                            else if(a.x==-76) go(LAB_DUMP);
                            else if(a.x==-77) go(LAB_DIS);
                            else if(a.x==-78) go(LAB_REG);
                            else if(a.x==-79){go(ADV_DEBUG);advancedTab=0;}
                            else if(a.x==-80){irqView=3;dirty=true;}
                            else if(a.x==-81){irqView=4;dirty=true;}
                            else if(a.x==-82) go(IRQ_LAB);
                            else if(a.x==-83){takeCPU();machine.serial.enqueue("A",1);giveCPU();dirty=true;}
                            else if(a.x==-84){takeCPU();machine.hw.inputSwitches^=1;giveCPU();dirty=true;}
                            else if(a.x==-85){irqView=6;dirty=true;}
                            else if(a.x==-86)openHardwareSetup();
                            else if(a.x==-87)asmDrawerAction(a.x);
                            else if(a.x<=-90 && a.x>=-92) {dirty=true;}
                            else if(a.x<=-50 && a.x>=-57) memoryShortcut(a.x);
                            else if(a.x==-1) openHardwareWorkshop();
                            else if(a.x==-2) openLiveIO();
                            else if(a.x==-3) openExtensionAbout(page);
                            else if(a.x==-4) openSmartProfile(page);
                            else if(a.x<=-10 && a.x>=-18) asmDrawerAction(a.x);
                            else if(a.x<=-40 && a.x>=-46) sdMenuAction(a.x);
                            else if((strcmp(a.text,"STOP")||runNow) && (strcmp(a.text,"RUN")||!runNow))handleTap(a.x,a.y);
                        } else if(index==drawerCount && drawerQuickPage()){quickBar=!quickBar;drawerSet(false);}
                    }
                }
                if(drawerMoved && drawerOpen && millis()-dragAt<100) {drawerVelocity=dragVelocity;drawerCoastAt=millis();}
                drawerGesture=false;edgeGesture=false;
            }
            if(serialDrag && !dragged && page==SERIAL_MONITOR) serialScroll(dragY < (serialTop()+serialStatusY())/2 ? serialVisible() : -serialVisible());
            if(memDrag && !memMoved && !memRail && page==LAB_DUMP && !labEdit)handleLabTap(memX,memOriginY);
            memDrag=false;
            if(asmDrag && !asmMoved && asmSourceScreen()) handleLabTap(asmX,asmStartY);
            if(sdDrag&&page==FILES&&!fileFilterEdit&&!fileDetails){
                const int delta=sdLastY-sdDragY;
                if(abs(delta)>=24)sdBrowsePage(delta<0?1:-1);
                else if(!sdMoved)handleTap(sdDragX,sdDragY);
            }
            sdDrag=false;asmDrag=false;photoDrag=false;
            held=false;fingerOnKey=false;repeatStep=false;serialDrag=false;
        }
        return;
    }
    lastContact=millis();
    int x=lroundf(affine[0]*rx+affine[1]*ry+affine[2]), y=lroundf(affine[3]*rx+affine[4]*ry+affine[5]);
    if (!held && (x<0 || x>=320 || y<0 || y>=240)) return;
    if (held) {
        if(memDrag){
            if(page!=LAB_DUMP || labEdit)return;
            if(memRail){memoryRail(y);memMoved=true;}
            else {
                if(abs(y-memOriginY)>=6 || abs(x-memX)>=8)memMoved=true;
                int rows=(memY-y)/14;
                if(rows){memoryMove(rows);memY-=rows*14;}
            }
            return;
        }
        if(sdDrag){sdLastY=y;if(abs(x-sdDragX)>=8 || abs(y-sdDragY)>=8)sdMoved=true;return;}
        if(photoDrag){if(page==HOME && x>=5 && x<158)handleHomeTap(x,42);return;}
        if(drawerGesture){
            if(edgeGesture && (drawerLeft ? x-drawerX : drawerX-x)>25){drawerSet(true);drawerMoved=true;edgeGesture=false;}
            else if(drawerOpen && (drawerLeft ? drawerX-x : x-drawerX)>55 && abs(y-drawerInitialY)<25){drawerSet(false);drawerMoved=true;}
            else if(drawerOpen && abs(y-drawerY)>=5){
                drawerMoved=true;
                const int delta=drawerY-y;
                dragVelocity=delta>24?24:delta< -24?-24:delta;dragAt=millis();
                drawerScroll+=delta;drawerY=y;
                if(drawerScroll<0)drawerScroll=0;if(drawerScroll>drawerLimit())drawerScroll=drawerLimit();drawDrawer();
            }
            return;
        }
        if(asmDrag){
            if(abs(x-asmX)>=8 || abs(y-asmStartY)>=8)asmMoved=true;
            if(asmSourceScreen() && abs(y-asmY)>=20){
                int steps=(y-asmY)/20;asmMoved=true;
                while(steps>0){if(labSourceScroll)--labSourceScroll;asmY+=20;--steps;}
                while(steps<0){if(labSourceScroll+5<asmLineCount())++labSourceScroll;asmY-=20;++steps;}
                dirty=true;
            } return;
        }
        if (serialDrag && page==SERIAL_MONITOR) {
            int delta=y-dragY;
            if (abs(delta)>=serialPitch()) { int steps=delta/serialPitch(); serialScroll(steps); dragY+=steps*serialPitch(); dragged=true; }
            return;
        }
        if (repeatStep && drawerQuickPage() && quickBar && x>=3 && x<104 && y>=207 && y<237 && int32_t(millis()-repeatAt)>=0) {
            takeCPU(); if (!running) debugStepLocked(); giveCPU();
            dirty=true;repeatAt=millis()+150;
        } else if (!drawerQuickPage() || !quickBar || x<3 || x>=104 || y<207 || y>=237) repeatStep=false;
        return;
    }
    held=true;contactPage=page;
    if(stability.status==1)++stability.contacts;
    const uint8_t priorTouchMask=systemTouchMask;
    if(systemPhysicalContact(x,y)) {
        if(priorTouchMask!=systemTouchMask)touchTiming.begin(pollStarted);
        return;
    }
    if(drawerClosing) {
        drawerClosing=false;
        drawerWidth=0;
        dirty=true;
    }
    if(extensionInputOpen && (page==EXT_ALED||page==EXT_LCD)){
        if(y>=207){extensionInputOpen=false;dirty=true;}
        else if(y>=31 && y<195 && x>=5 && x<315 && (x-5)%78<75 && (y-31)%41<38){
            if(pendingKey<0)pendingKey=(y-31)/41*4+(x-5)/78;
        }
        return;
    }
    if(drawerOpen || ((x>=276 || x<44) && y<24) || ((x>=315 || x<5) && y>=24 && y<200 && page!=LAB_ASM && !labEdit)){
        drawerVelocity=0;dragVelocity=0;dragAt=millis();
        drawerGesture=true;drawerMoved=false;drawerX=x;drawerY=drawerInitialY=y;
        edgeGesture=!drawerOpen && y>=24;
        if(!drawerOpen) drawerLeft=x<44;
        if(!drawerOpen && !edgeGesture){drawerSet(true);drawerMoved=true;}
        return;
    }
    if(drawerContext(x,y) && !(page==SERIAL_MONITOR && !serialKeyboard && !serialOptions && serialTextArea(x,y))){
        if(drawerQuickPage() && quickBar && y<237 &&
           ((x>=3 && x<104) || (x>=109 && x<210) || (x>=215 && x<317))) {
            int oldX=x<106?96:x<213?159:223;
            repeatStep=x<106;repeatAt=millis()+450;
            if(x>=215 && !running && returnWorkspace(extensionDebugReturn))returnToExtension(true);else handleTap(oldX,y);
        }
        return;
    }
    if(page==LAB_DUMP && !labEdit && y>=85 && y<183 && x>=5 && x<315){
        memDrag=true;memMoved=false;memRail=x>=301;memX=x;memY=memOriginY=y;
        if(memRail)memoryRail(y);
        return;
    }
    if(page==HOME && x>=5 && x<158 && y>=36 && y<49){photoDrag=true;handleHomeTap(x,y);return;}
    if(page==FILES&&!fileFilterEdit&&!fileDetails&&y>=sdRowY&&y<sdRowY+sdRowsPerPage*sdRowPitch){sdDrag=true;sdMoved=false;sdDragX=x;sdDragY=sdLastY=y;return;}
    if(asmSourceScreen() && y>=45 && y<165){asmDrag=true;asmMoved=false;asmX=x;asmY=asmStartY=y;return;}
    serialDrag=page==SERIAL_MONITOR && serialTextArea(x,y); dragged=false; dragY=y;
    if(serialDrag)return;
    repeatStep=drawerQuickPage() && quickBar && x>=3 && x<104 && y>=207 && y<237;
    repeatAt=millis()+450;
    if(extensionWorkbench(page) && !legacyPicker){
        if(y>=207){extensionFooterTap(x);return;}
        extensionLoadArmed=HOME;
        if(y<24)return;
        if(page==EXT_MATRIX || page==EXT_RELAYS){
            if(y>=175 && y<196 && !(page==EXT_MATRIX && machine.hw.dualMatrix)){legacyPicker=true;dirty=true;return;}
            if(x>=164 && y>=46 && y<170 && !(page==EXT_MATRIX && machine.hw.dualMatrix)){
                handleTap(x,y-16);return;
            }
            return;
        }
        if(page==EXT_MEM && y>=145 && y<163 && !memEraseConfirm)return;
        if(page==EXT_APU && y>=42 && y<69){handleScienceTap(80,55);return;}
        if(page>=EXT_CF&&page<=EXT_BUS&&y>=42&&y<69&&x>=160)return;
        if(page==EXT_CPU&&y>=42&&y<69&&x<160)return;
        if(page==EXT_RTC&&y>=140&&y<178)return;
        if(page==EXT_ALED || page==EXT_LCD){
            if(y>=175 && y<203 && x>=220 && page==EXT_LCD){lcdWide=!lcdWide;dirty=true;}
            return;
        }
    }
    handleTap(x,y);
}
void handleTap(int x,int y) {
    if(x<0||x>=320||y<0||y>=240)return;
    if(page==FILES && fileFilterEdit){
        if(y>=25&&y<51&&x>=219){fileFilterEdit=false;dirty=true;return;}
        if(y>=65&&y<185){const char *keys="ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_-";int i=(y-65)/30*10+std::min(9,x/31);size_t n=strlen(fileQueryDraft);if(i<38&&n<28){fileQueryDraft[n]=keys[i];fileQueryDraft[n+1]=0;}}
        else if(y>=187&&y<207&&x<160)fileSortDraft=!fileSortDraft;
        else if(y>=207){size_t n=strlen(fileQueryDraft);if(x<108){if(n)fileQueryDraft[n-1]=0;}else if(x<213)fileQueryDraft[0]=0;else{strcpy(fileQuery,fileQueryDraft);fileSortName=fileSortDraft;fileFilterEdit=false;scanFiles();if(fileSelection<0&&fileCount)selectIndexedFile(0);notice[0]=0;}}
        dirty=true;return;
    }
    if(page==FILES && fileDetails){
        if(y>=182&&y<205){if(!fileTechnical&&x>=160&&relatedAsmEntry()){selectRelatedAsm();return;}fileTechnical=!fileTechnical;dirty=true;return;}
        if(y>=207){
            fileDetails=false;fileTechnical=false;dirty=true;
            if(x>=160)fileDetailAction();
        }return;
    }
    if(page==FILES && y>=207){
        if(x<99){
            if(fileConfirmPath[0]){fileConfirmPath[0]=notice[0]=0;dirty=true;}
            else sdBrowsePage(x<50?-1:1);
        }
        else openSelectedProgram();
        return;
    }
    if(page==FILE_OPTIONS && !labEdit && y>=207){
        if(!fileSaveMode||x<160)go(FILES);
        else if(fileOperation(true)){sdSaveContext=false;fileSaveMode=false;go(FILES);}
        return;
    }
    if(page==PROGRAMS){
        if(y>=207){
            const int b=x/80;
            if(b==0)go(HOME);
            else if(programView==0){if(b==1)openProgramDetail(programIndex);else if(b==2)go(FILES);else startGuide(14);}
            else if(programView==1){if(b==1)openProgramCategories();else if(b==2)openProgramDetail(programIndex);else go(FILES);}
            else if(b==1||b==2)openProgramDetail((programIndex+programCount+(b==1?-1:1))%programCount);
            else openProgramGroup(programCategory());
        }else if(programView==0 && y>=40 && y<202){
            int row=(y-40)/54,col=x>=160?1:0;
            if((y-40)%54<50)openProgramGroup(row*2+col);
        }else if(programView==1 && y>=38 && y<206){
            int index=categoryStart[programGroup]+(y-38)/24;
            if(index<categoryStart[programGroup+1]&&(y-38)%24<23)openProgramDetail(index);
        }else if(programView==2){
            if(y>=26&&y<58)openProgramCategories();
            else if(y>=176&&y<204){if(x<160)loadAddition();else{notice[0]=0;go(FILES);}}
        }
        return;
    }
    if(page==EXT_ABOUT){handleExtensionAbout(x,y);return;}
    if(aboutFor(page) && y<22 && x>=110 && x<142){openSmartProfile(page);return;}
    if(aboutFor(page) && y<22 && x>=143 && x<184){openExtensionAbout(page);return;}
    if(page==SYSTEM_DIAGNOSTIC){handleSystemDiagnostics(x,y);return;}
    if(page==EXT_IO_LIVE){handleLiveIO(x,y);return;}
    if(page==EXT_WORKSHOP){handleHardwareWorkshop(x,y);return;}
    if(page==CARD_DIAGNOSTIC || page==DIAGNOSTIC_BUS){handleDiagnosticTap(x,y);return;}
    if(page==EXT_EPROM){if(y>=207){if(x<80)go(HOME);else if(x<160)go(EXT_CATALOG);else if(x<240)openCardDiagnostic(page);else go(SOURCES);}else if(y>=114&&y<152)openCardDiagnostic(page);return;}
    if(page==PHOTO_VIEW){if(y>=207){if(x>=160&&x<240)openCardDiagnostic(photoReturn);else go(x<80?HOME:photoReturn);}else if(y>=172&&y<201)openCardDiagnostic(photoReturn);return;}
    if(y<24 && x<220 && hasCardDiagnostic(page)){photoReturn=page;go(PHOTO_VIEW);return;}
    if(page==SOURCES){
        if(y>=207 && x>=240){facebookSource=!facebookSource;dirty=true;}
        else if(y>=207)go(x<80?HOME:x<160?EXT_HUB:SETTINGS);
        return;
    }
    if(page==IRQ_LAB){handleIrqTap(x,y);return;}
    if(page==STUDIO_MENU){handleStudioMenuTap(x,y);return;}
    if(page==SERIAL_ACADEMY){handleAcademyTap(x,y);return;}
    if(page==SERIAL_REFERENCE){handleSerialReferenceTap(x,y);return;}
    if(page>=EXT_CF && page<=EXT_BP){handleAdvancedExtensionTap(x,y);return;}
    if(page>=EXT_APU && page<=EXT_LCD){handleScienceTap(x,y);return;}
    if(page>=PROFILE_SELECT && page<=EXT_CATALOG){handleExtensionDetailTap(x,y);return;}
    if(page==EXT_HUB){handleExtensionTap(x,y);return;}
    if(page==SERIAL_MONITOR){handleSerialTap(x,y);return;}
    if(page==ADV_DEBUG){handleAdvancedTap(x,y);return;}
    if(isLabPage(page)||labEdit){handleLabTap(x,y);return;}
    if(page!=HOME && y>=207){
        int b=x/80;
        if(b==0){go(HOME);return;}
        switch(page){
            case KEYBOARD: if(b==3)go(HELP);else {takeCPU();if(b==1)resetMachine();else toggleRun();giveCPU();dirty=true;}break;
            case GUIDE:
                if(b==1){if(guidePhase==5)startGuide(lessonIndex);else {takeCPU();toggleRun();giveCPU();dirty=true;}}
                if(b==2){autoGuide=!autoGuide;dirty=true;}
                if(b==3){if(guidePhase==5){if(guidePass&&(lessonIndex==12||lessonIndex==13)){page=lessonIndex==12?EXT_RELAYS:EXT_MATRIX;dirty=true;}else startGuide((lessonIndex+1)%lessonCount);}else {guideHint=!guideHint;wrongKey=false;dirty=true;}}
                break;
            case LEARN: if(b==3)go(HELP);else{lessonList=(lessonList+(b==1?2:1))%3;dirty=true;}break;
            case EXTENSIONS: if(b==1){if(guideActive)leaveGuide();takeCPU();resetMachine();giveCPU();dirty=true;}else go(b==2?KEYBOARD:HELP);break;
            case DEBUG:case REGISTERS: if(b==1){takeCPU();resetMachine();giveCPU();dirty=true;}else go(b==2?(page==DEBUG?REGISTERS:DEBUG):LISTING);break;
            case ROMS: if(b==1)go(ROM_COMPARE);else if(b==2)go(KEYBOARD);else if(b==3)toggleLanguage();break;
            case ROM_COMPARE: if(b==1)go(ROMS);else {romCompareGroup=(romCompareGroup+(b==2?2:1))%3;dirty=true;}break;
            case SETTINGS: if(b==1)go(SOURCES);break;
            case COLORS: if(b==1)go(SETTINGS);break;
            case HELP: if(b==1)go(KEYBOARD);else if(b==2)go(LEARN);break;
            default:break;
        }
        return;
    }
    switch(page){
        case HOME: handleHomeTap(x,y);break;
        case KEYBOARD:case GUIDE:
            if(y>=96 && y<200 && x>=3 && x<318 && (y-96)%26<22 && (x-3)%63<60){
                int code=codes[(y-96)/26][(x-3)/63];
                if(page==GUIDE){guideKey(code);break;}
                if(activeKey<0&&!releasePending&&pendingKey<0){activeKey=code;keyDown=millis();fingerOnKey=true;takeCPU();machine.hw.press(code);giveCPU();}
                else if(pendingKey<0){pendingKey=code;fingerOnKey=false;}
            }break;
        case LEARN:if(y>=27&&y<197&&(y-27)%34<30)startGuide(lessonList*5+(y-27)/34);break;
        case EXTENSIONS:if(!guideActive&&y>=166&&y<199)startGuide(x<160?13:12,true);break;
        case DEBUG:case REGISTERS:if(y>=160&&y<196){takeCPU();if(x<108){debugStepLocked();}else if(x<213)toggleRun();else if(page==DEBUG)z80_gen_nmi(&machine.cpu);else z80_gen_int(&machine.cpu,255);giveCPU();dirty=true;}break;
        case ROMS:if(y>=28&&y<139&&(y-28)%37<33){int n=((y-28)/37)*2+(x>=162);if(pendingROM==n){pendingROM=-1;chooseROM(n);}else pendingROM=n;}else if(y>=139&&y<168){int n=x<160?8:7;if(pendingROM==n){pendingROM=-1;chooseROM(n);}else pendingROM=n;}else if(y>=171&&y<190)chooseROM(6);dirty=true;break;
        case FILES:
            if(y>=25&&y<45&&x<180)chooseFileFormat(x<64?2:x<123?0:1);
            else if(y>=25&&y<45)sdMenuAction(-41);
            else if(y>=sdRowY&&y<sdRowY+sdRowsPerPage*sdRowPitch){
                const int k=(fileSelection<0?0:(fileSelection/sdRowsPerPage)*sdRowsPerPage)+(y-sdRowY)/sdRowPitch;
                if(k<fileCount){selectIndexedFile(k);notice[0]=0;dirty=true;}
            }
            else if(y>=185&&y<205&&x>=260&&fileSelection>=0)sdMenuAction(-40);
            break;
        case FILE_OPTIONS:
            if(y>=71&&y<103&&(!hexFiles||fileSaveMode))beginLabEdit(6,fileAddress);
            else if(fileSaveMode&&y>=126&&y<158)beginLabEdit(7,fileLength);
            else if(fileSaveMode&&y>=160&&y<184)newFileName();dirty=true;break;
        case SETTINGS:
            if(y>=28&&y<62){if(x<160)openHardwareSetup();else go(ROMS);}
            else if(y>=67&&y<101){if(x<160)calibrate();else toggleLanguage();dirty=true;}
            else if(y>=106&&y<140){if(x<160)go(COLORS);else if(audioOK)mpfStartAudioTest(880);}
            else if(y>=174&&y<201)go(SYSTEM_DIAGNOSTIC);
            else if(y>=145&&y<174){
                if(x<160){takeCPU();setAudioEnabledLocked(!mpfAudioOn.load());giveCPU();}
                else {takeCPU();resetMachine();giveCPU();}
                dirty=true;
            }
            break;
        default:break;
    }
}
void serialCommand(char *s) {
    unsigned a,b;char filename[33];
    if(guideActive||academyActive){Serial.println("Quitter le guide avant une commande serie.");return;}
    if(sscanf(s,"file %32s",filename)==1 && !strncmp(s,"file ",5)){if(validBinName(filename)){hexFiles=false;selectFile(filename);scanFiles();Serial.println(fileName);}else Serial.println("Nom .bin invalide");dirty=true;return;}
    if(sscanf(s,"range %x %u",&a,&b)==2){if(a>=0x2000&&a<0x4000&&b&&b<=0x4000-a){fileAddress=a;fileLength=b;Serial.println("OK");}else Serial.println("RAM 2000-3FFF");dirty=true;return;}
    if(!strncmp(s,"asm ",4)) {
        // asm 2100 LD A,05h : preview and write while stopped.
        char *end=nullptr;
        unsigned long addr=strtoul(s+4,&end,16);
        if(end==s+4 || *end!=' ' || addr<0x2000 || addr>=0x4000) {Serial.println("asm HEX instruction");return;}
        labAsmPC=addr;snprintf(labAsmLine,sizeof(labAsmLine),"%s",end+1);
        checkAsm();if(labAsmPreview)commitAsm();Serial.println(labMessage);return;
    }
    unsigned year,month,day,hour,minute,second;
    if(sscanf(s,"rtc %u-%u-%u %u:%u:%u",&year,&month,&day,&hour,&minute,&second)==6) {
        Serial.println(setWallClock(year,month,day,hour,minute,second)?"RTC reglee (heure locale, sous tension)":"Date invalide ou transfert RTC en cours");return;
    }
    takeCPU();
    if(!strcmp(s,"run")){if(!running) toggleRun();}
    else if(!strcmp(s,"stop")){if(running) toggleRun();}
    else if(!strcmp(s,"reset"))resetMachine();
    else if(!strcmp(s,"step")){debugStepLocked();dirty=true;}
    else if(!strcmp(s,"nmi"))z80_gen_nmi(&machine.cpu);
    else if(!strcmp(s,"int"))z80_gen_int(&machine.cpu,255);
    else if(sscanf(s,"speed %u",&a)==1 && (a==0 || (a>=1000 && a<=8000000))){rate=a;++clockEpoch;dirty=true;}
    else if(sscanf(s,"dump %x",&a)==1 && a<=65535){memoryKeypadFocus=false;memoryRange(0,0xFFFF,uint16_t(a));dirty=true;}
    else if(sscanf(s,"peek %x",&a)==1 && a<=65535){uint8_t value=machine.hw.read(a);giveCPU();Serial.printf("%04X: %02X\n",a,value);return;}
    else if(sscanf(s,"poke %x %x",&a,&b)==2&&!running&&a>=0x2000&&a<0x4000&&b<256){machine.hw.write(a,b);dirty=true;}
    else if(!strcmp(s,"regs")) {
        auto c=machine.cpu;
        const uint8_t flags=machine.flags();
        const unsigned long edges=machine.hw.speakerEdges;
        giveCPU();
        Serial.printf("PC=%04X SP=%04X AF=%02X%02X BC=%02X%02X DE=%02X%02X HL=%02X%02X IX=%04X IY=%04X I=%02X R=%02X IM=%d IFF=%d/%d\n",c.pc,c.sp,c.a,flags,c.b,c.c,c.d,c.e,c.h,c.l,c.ix,c.iy,c.i,c.r,c.interrupt_mode,c.iff1,c.iff2);
        Serial.printf("AF'=%02X%02X BC'=%02X%02X DE'=%02X%02X HL'=%02X%02X edges=%lu\n",c.a_,c.f_,c.b_,c.c_,c.d_,c.e_,c.h_,c.l_,edges);
        return;
    } else if(!strcmp(s,"audio test")){if(audioOK)mpfStartAudioTest(880);}
    else if(sscanf(s,"volume %u",&a)==1&&a<=100)mpfAudioVolume.store(a);
    else if(!strcmp(s,"audio on"))setAudioEnabledLocked(true);
    else if(!strcmp(s,"audio off"))setAudioEnabledLocked(false);
    else {giveCPU();Serial.println("run stop reset step nmi int speed HZ (0=MAX) regs peek HEX poke HEX HEX audio test audio on audio off volume 0-100 | file NOM.bin | range HEX DEC | dump HEX");return;}
    giveCPU();
}
#include "LocalWeb.h"

void scSetup() {
    Serial.begin(115200);
#if defined(ARDUINO_ARCH_ESP32)
    Serial.printf("[SC] Reset reason=%d | configured loop stack=%lu B\n",
        int(esp_reset_reason()),(unsigned long)getArduinoLoopTaskStackSize());
#endif
    stackReport("boot");
    lcd.init();lcd.setRotation(1);lcd.setBrightness(180);lcd.setFont(&fonts::Font0);
    pinMode(18,OUTPUT);digitalWrite(18,LOW);delay(12);digitalWrite(18,HIGH);delay(75);
    Wire.begin(16,15,400000);Wire.setTimeOut(15);Wire.beginTransmission(0x38);touchOK=Wire.endTransmission()==0;
    if (!loadCalibration()) calibrate();
    Preferences options;
    uint8_t bootROM=5, bootNeo=0;
    if(options.begin("sc-options",true)){options.getBytes("rom",&bootROM,1);options.getBytes("neo",&bootNeo,1);options.getBytes("english",&english,1);options.getBytes("extprof",&smartPreferred,1);options.end();}
    if(bootROM>=6)bootROM=5;
    english=english?1:0;
    lastClassicROM=selectedROM=bootROM;romVersion=knownMonitors[bootROM].version;
    memcpy(machine.hw.rom,flashMonitors[bootROM],8192);
    romMapped = memcmp(machine.hw.rom,flashMonitors[bootROM],8192)==0;
    sdOK=mountMonitorSD();
    if(sdOK) {
        sdRecoveryState=recoverNamedSave();
        if(sdRecoveryState!=3) {
            uint8_t singles=recoverSingleSaves();
            if(singles) sdRecoveryState=singles;
        }
        if(sdRecoveryState)Serial.println(recoveryLabel());
    }
    loadHomePhoto();
    allocateSourceEditor();
    // Strict base-board profile on power-up; extensions are opt-in.
    machine.hw.legacyIOEnabled=false;
    if(bootNeo==1){
        machine.hw.neoMode=true;machine.hw.aciaEnabled=true;
        memcpy(machine.hw.rom,neoROM,8192);selectedROM=7;romVersion="SCNEO 1.0";
        romMapped=true;
    }
    // Always boot the known embedded ROM, independently of SD contents.
    audioOK=mpfAudioInit();mpfAudioReady.store(audioOK);mpfAudioOn.store(audioOK);mpfAudioSource.store(1);
    if(audioOK) {
        if(xTaskCreatePinnedToCore(mpfAudioWorker,"sc-audio",4096,nullptr,3,nullptr,SC_AUDIO_CORE)==pdPASS) machine.audio=audioAdvance;
        else {audioOK=false;mpfAudioReady.store(0);mpfAudioOn.store(0);mpfAudioDeinit();}
    }
    loadAutoBackup();
    resetMachine();lockCPU=xSemaphoreCreateMutex();
    if(!lockCPU || xTaskCreatePinnedToCore(cpuWorker,"sc-z80",4096,nullptr,2,nullptr,SC_Z80_CORE)!=pdPASS){lcd.fillScreen(TFT_RED);Serial.println("CPU task failed");while(true)delay(1000);}
    webBegin();
    loadMatrixColor();
    loadTerminalPrefs();
    loadPeripheralPrefs();
    Serial.printf("Southern Cross %s | help\n",version);renderCurrentView();dirty=false;
    stackReport("setup complete");
}
void scLoop() {
    serviceStabilityMonitor();
    // Bound I2C traffic to one poll every 4 ms. serviceKey remains part of
    // touchPoll, so the existing stretched key / repeat logic is preserved.
    static uint32_t lastTouchPoll=0;
    const uint32_t touchNow=micros();
    if(uint32_t(touchNow-lastTouchPoll)>=4000u){lastTouchPoll=touchNow;touchPoll();}
    serviceWallClock();serviceRelayClick();
    // Input pulses exist only on the legacy relay profile. Avoid one CPU
    // lock per loop on configurations without these inputs.
    serviceInputPulses();
    guideTick();serialService();academyTick();
    static uint32_t last=0;
    static View previous{};
    static int oldPage=-1, oldKey=-2;
    drawerAnimate();
    const bool livePage=page==HOME || page==KEYBOARD || page==GUIDE || page==EXTENSIONS ||
        isExtensionPage(page) || isLabPage(page) || page==DEBUG || page==REGISTERS ||
        page==ADV_DEBUG || page==IRQ_LAB || page==EXT_IO_LIVE || serialPage();
    const uint32_t refreshInterval=livePage?(running.load()||serialPage()?80u:160u):400u;
    const bool keyChanged=(page==HOME||page==KEYBOARD||page==GUIDE) && activeKey!=oldKey;
    if(!drawerOpen && !drawerClosing && (dirty || (page==LAB_DUMP&&memoryScrollPending) || keyChanged || running.load()!=previous.run || (serialPage() && serialRefreshPending) || millis()-last>=refreshInterval)) {
        last=millis();
        const uint32_t paintStarted=micros();
        static View v;
        captureView(v);
        if(dirty || page!=oldPage || (!isExtensionPage(page) && page!=SERIAL_MONITOR && page!=ADV_DEBUG && v.run!=previous.run)) {
            const bool extensionEntry=page!=oldPage&&(isExtensionPage(page)||page==PHOTO_VIEW||page==EXT_ABOUT);
            if(extensionEntry)stackReport("extension TFT render begin");
            render(v);
            if(extensionEntry)stackReport("extension TFT render complete");
            dirty=false;memoryScrollPending=false;
            if(page==SYSTEM_DIAGNOSTIC && systemHardwareView && touchTiming.finish(micros())) {
                lcd.startWrite();drawTouchTimingLine();lcd.endWrite();
            }
        } else if(page==IRQ_LAB) {
            // Fixed header, bounded central redraw; no full-screen clear.
            if(v.pc!=previous.pc||v.sp!=previous.sp||v.irqPending!=previous.irqPending||v.irqCount!=previous.irqCount||v.irqAccepted[0]!=previous.irqAccepted[0]||v.irqAccepted[1]!=previous.irqAccepted[1]||memcmp(v.irqEvents,previous.irqEvents,sizeof(v.irqEvents))||memcmp(v.digits,previous.digits,6)||memcmp(v.matrix,previous.matrix,8)||v.relays!=previous.relays){
                lcd.startWrite();drawIrqBody(v);drawIrqGuide(v);lcd.endWrite();
            }
        } else if(page==EXT_IO_LIVE) {
            if(v.pc!=previous.pc || v.ioCount!=previous.ioCount || memcmp(v.ioEvents,previous.ioEvents,sizeof(v.ioEvents))) { lcd.startWrite(); drawLiveIORows(v); lcd.endWrite(); }
        } else if(page==SERIAL_MONITOR) {
            updateSerialMonitor(v,previous);
        } else if(page==SERIAL_ACADEMY) {
            if(academyActive && serialRefreshPending) {
                lcd.startWrite();drawAcademyTerminal();lcd.endWrite();
            } else serialRefreshPending=false;
        } else if(isExtensionPage(page)) {
            // Compare against the previous displayed snapshot. No periodic full clear.
            updateExtensionLive(v,previous);
        }
        else if(page==KEYBOARD || page==GUIDE){
            lcd.startWrite();
            for(int i=0;i<6;i++)if(v.digits[i]!=previous.digits[i])drawDigit(i,v.digits[i]);
            if(activeKey!=oldKey)redrawKeyChange(oldKey,activeKey,false);
            lcd.endWrite();
        }else if(isLabPage(page)) {
            if(page==LAB_DUMP && !labEdit && memoryScrollPending){
                memoryScrollPending=false;
                lcd.startWrite();drawLabBody(v,true);lcd.endWrite();
            }
            if(page==LAB_ASM && !labEdit && !labSourceView && !quickOperand && !asmHelp){
                static uint32_t blinkAt=0;static bool blinkOn=true;
                if(millis()-blinkAt>=500){blinkAt=millis();blinkOn=!blinkOn;
                    if(editCursor>=editOffset&&editCursor<editOffset+25){int x=10+12*(editCursor-editOffset);char c[2]={editCursor<strlen(labAsmLine)?labAsmLine[editCursor]:'_',0};lcd.startWrite();lcd.fillRect(x-6,67,12,22,blinkOn?yellow:panelColor);label(x,78,c,2,blinkOn?bg:white);lcd.endWrite();}}
            }
            if (!labEdit && !bpManager && flagHelp<0 && page!=LAB_ASM && millis()-labRefresh>=250 && (!lastLiveValid || labViewChanged(v,lastLiveView) || (page==LAB_DUMP && memoryHighlightUntil && int32_t(millis()-memoryHighlightUntil)>=0))) {
                labRefresh=millis();
                lcd.startWrite();drawLabBody(v,true);lcd.endWrite();
            }
        }else if(page==DEBUG || page==REGISTERS){
            if(legacyCPUViewChanged(v,previous,page==DEBUG)){lcd.startWrite();if(page==DEBUG)debugBody(v,&previous);else registersBody(v,&previous);lcd.endWrite();}
        }else if(page==EXTENSIONS && (memcmp(v.matrix,previous.matrix,8)!=0 || v.relays!=previous.relays)){lcd.startWrite();extensionsBody(v);lcd.endWrite();}
        else if(page==ADV_DEBUG){updateAdvanced(v,previous);}
        else if(page==HOME){updateHome(v,previous);if(activeKey!=oldKey)redrawKeyChange(oldKey,activeKey,true);}
        if(drawerQuickPage() && ((!quickBar && (v.sp!=previous.sp || v.ix!=previous.ix || v.iy!=previous.iy || v.af2!=previous.af2 || v.bc2!=previous.bc2 || v.de2!=previous.de2 || v.hl2!=previous.hl2)) || v.run!=previous.run))drawQuickBar(v);
        if(stability.status==1) {
            ++stability.paintSamples;
            stability.maxPaintUs=std::max(stability.maxPaintUs,uint32_t(micros()-paintStarted));
        }
        previous=v;oldPage=page;oldKey=activeKey;
    }
    if(stabilityPaintPending && page==SYSTEM_DIAGNOSTIC && systemHardwareView && !drawerOpen && !drawerClosing && !physicalTouchHeld) {
        lcd.startWrite();drawStabilityStatus();lcd.endWrite();
    }
    // Service slower SD / HTTP operations after painting the current local input.
    // Do not change the page or its state in the middle of a physical gesture.
    // Defer background SD writes too; a long touch may delay an HTTP request.
    if(!physicalTouchHeld){webPoll();serviceSystemDiagnostics();serviceAutoBackup();}
    static char buf[96]; static size_t n=0; static bool overflow=false;
    // Bound the USB command input work per loop, and discard whole oversized lines.
    for (unsigned count=0; count<128 && Serial.available(); ++count) {
        char c=Serial.read();
        if (c=='\r' || c=='\n') {
            if (overflow) Serial.println(tr("Commande trop longue","Command too long"));
            else if (n) {buf[n]=0;serialCommand(buf);}
            n=0; overflow=false;
        } else if (!overflow) {
            if(n<sizeof(buf)-1)buf[n++]=c;else overflow=true;
        }
    }
    delay(1);
}
