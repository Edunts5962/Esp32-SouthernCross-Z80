#pragma once
// Southern Cross adapter for the MPF-I 1.9.30 laboratory.
// Included in Studio.cpp, after the display and CPU snapshot helpers.
void go(Page target);
static uint32_t labRefresh = 0;
static uint16_t labAsmPC = 0x2100, labEntry = 0x2100;
static uint16_t labDisNext = 0x2100;
static uint16_t labHistory[32];
static unsigned labHistoryCount = 0;
static char labAsmLine[96] = "", labMessage[64] = "Toucher une ligne ou ajouter";
static uint8_t labAsmMode = 0;
static unsigned editCursor=0, editOffset=0;
static bool editReplace=false, namingFile=false, exampleBrowse=false;
static unsigned exampleScroll=0,exampleSelected=0;
static int workshopGroup=-1;
static int examplePending=-1; // confirmation tied to a specific selection
static int exampleLoaded=-1; // last pristine catalog source, checked against actual text
static char saveName[33]="PROGRAMME";
static bool saveBin=true, saveHex=false, confirmSave=false;
static void editPut(const char *key) {
    size_t n=strlen(labAsmLine), k=strlen(key);
    editCursor=std::min(editCursor,unsigned(n));
    size_t remove=editReplace && editCursor<n ? 1 : 0;
    if(n-remove+k>=sizeof(labAsmLine)) return;
    memmove(labAsmLine+editCursor+k,labAsmLine+editCursor+remove,n-editCursor-remove+1);
    memcpy(labAsmLine+editCursor,key,k); editCursor+=k;
}
static void editErase(){
    size_t n=strlen(labAsmLine);
    if(editCursor<n) memmove(labAsmLine+editCursor,labAsmLine+editCursor+1,n-editCursor);
    else if(n){labAsmLine[n-1]=0;editCursor=n-1;}
}

static bool labAsmPreview = false;
// Bounded source editor; no large permanent DRAM allocation.
static char sourceName[64]="";
static char sourceSDPath[112]="";
static uint32_t sourceSDHash=0;
static uint16_t sourceSDOrigin=0;
// Raw SD revision, independent of the normalized TFT source and ORG.
static uint32_t sourceDiskLength=0, sourceDiskHash=0;
static bool sourceDiskKnown=false, linkedSaveMode=false;
static char linkedSavePath[112]="";
static void recordSourceDisk(size_t length,uint32_t hash){
    sourceDiskLength=uint32_t(length);sourceDiskHash=hash;sourceDiskKnown=true;
}
static bool linkedSourceProtected(const char *path){
    if(!managedProgramPath(path)||bundledProgram(path))return true;
    const char *relative=path+sizeof("/SouthernCross/PROGRAMS");
    for(const auto &entry:libraryCatalog)if(!strcasecmp(entry.path,relative))return true;
    return false;
}
static char labSourceFallback[4608] = "";
static char sourceScratchFallback[sizeof(labSourceFallback)+32];
static char *labSource = labSourceFallback;
static char *sourceScratch = sourceScratchFallback;
static size_t labSourceCapacity = sizeof(labSourceFallback);
static size_t sourceScratchCapacity = sizeof(sourceScratchFallback);
static ScratchBuffer<char> expandedSource;
static bool sourceAllocationTried = false;

// A single external allocation, with the original internal buffers as fallback.
static void allocateSourceEditor() {
    if (sourceAllocationTried) return;
    sourceAllocationTried = true;
    constexpr size_t capacity = 8192;
    constexpr size_t total = capacity * 2 + 32;
#if defined(ARDUINO_ARCH_ESP32)
    expandedSource.reset(static_cast<char *>(heap_caps_malloc(total, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT)));
#else
    expandedSource = makeScratch<char>(total);
#endif
    if (!expandedSource) return;
    memcpy(expandedSource.get(), labSource, strlen(labSource)+1);
    labSource = expandedSource.get();
    sourceScratch = labSource + capacity;
    sourceScratch[0] = 0;
    labSourceCapacity = capacity;
    sourceScratchCapacity = capacity + 32;
}
static bool labSourceView = true;
static unsigned labSourceScroll = 0;
static int labSourceEditing = -1;
static int labSourceInsert = -1;
static int labSourceDelete = -1;
static int labSelected = -1;
static bool labLineMenu = false;
static bool asmNewPending = false;
static unsigned labKeyPage = 0;
static bool quickOperand=false;
static unsigned operandStart=0,operandEnd=0;
static char operandDigits[5]="";
static bool labSourcePreview = false;
static bool labSourceFiles = false;
static unsigned labObjectScroll = 0;
static LabAsmResult labObject;

// Reconstruct an editable source from the actual loaded bytes. Never guess data.
static bool reconstructSource(const uint8_t *bytes, unsigned length, uint16_t address,
                              char *dest, size_t capacity) {
    size_t used = 0;
    dest[0] = 0;
    for (unsigned off = 0; off < length;) {
        uint8_t raw[6] = {};
        memcpy(raw, bytes + off, std::min(6u, length - off));
        char mnemonic[96], single[140];
        unsigned n = labDisasm(raw, address + off, mnemonic, sizeof(mnemonic));
        if (!n || n > 6 || n > length - off) n = 1;
        static LabAsmResult check;
        snprintf(single, sizeof(single), "ORG %04Xh\n%s", address + off, mnemonic);
        if (!labAssemble(single, check) || check.length != n || memcmp(check.bytes, raw, n)) {
            size_t pos = snprintf(mnemonic, sizeof(mnemonic), "DB ");
            for (unsigned j = 0; j < n; ++j)
                pos += snprintf(mnemonic + pos, sizeof(mnemonic) - pos, "%s0%02Xh", j ? "," : "", raw[j]);
        }
        size_t k = strlen(mnemonic);
        if (used + k + 2 > capacity) { dest[0] = 0; return false; }
        memcpy(dest + used, mnemonic, k); used += k;
        dest[used++] = '\n'; dest[used] = 0; off += n;
    }
    return length != 0;
}
// Only unchanged catalog examples can be replaced without confirmation.
static bool canReplaceExampleSource() {
    if (labAsmLine[0]) return false;
    if (!labSource[0]) return true;
    if (exampleLoaded<0 || exampleLoaded>=programCount || labAsmPC!=0x2100) return false;
    const auto &previous=programs[exampleLoaded];
    return reconstructSource(previous.code,previous.size,0x2100,sourceScratch,sourceScratchCapacity)
        && !strcmp(labSource,sourceScratch);
}
static bool openSelectedExample() {
    if (exampleSelected>=unsigned(programCount) || workshopGroup<0 || workshopGroup>=6 ||
        exampleSelected<unsigned(categoryStart[workshopGroup]) ||
        exampleSelected>=unsigned(categoryStart[workshopGroup+1])) return false;
    const auto &entry=programs[exampleSelected];
    if (!reconstructSource(entry.code,entry.size,0x2100,sourceScratch,sourceScratchCapacity) ||
        strlen(sourceScratch)>=labSourceCapacity) return false;
    strcpy(labSource,sourceScratch);
    sourceSDPath[0]=0;snprintf(sourceName,sizeof(sourceName),"%s",programTitle(exampleSelected));
    labAsmPC=0x2100;
    labSourceScroll=0;
    labSourceEditing=labSourceInsert=labSourceDelete=labSelected=-1;
    labAsmLine[0]=0;
    editCursor=editOffset=0;
    editReplace=labLineMenu=labSourcePreview=labAsmPreview=quickOperand=false;
    labSourceView=true;
    exampleLoaded=int(exampleSelected);
    examplePending=-1;
    exampleBrowse=labSourceFiles=false;
    return true;
}
static char demoSource[4608] = "";
static uint16_t demoAddress = 0x2100;
static unsigned demoLength = 0;
static Page demoPage = HOME;
static uint32_t demoGeneration=0;
// A loaded source is independent of the mutable editor and of the demo picker.
static ScratchBuffer<char> loadedSourceText;
static ScratchBuffer<uint16_t> loadedSourceMap;
static uint32_t loadedSourceRevision=0;
static bool loadedSourceOriginal=false;
static uint32_t sourceEditorRevision=0,sourceEditorHash=0;
static uint16_t sourceEditorOrigin=0;
static unsigned sourceImportRemovedLine=0;

static bool loadedSourceAvailable(){return workshopLoaded&&debugSize&&loadedSourceText&&loadedSourceRevision==debugRevision;}
static bool sourceEditorMapped(){return loadedSourceAvailable()&&sourceEditorRevision==debugRevision&&sourceEditorOrigin==labAsmPC&&sourceEditorHash==sdHash(reinterpret_cast<const uint8_t*>(labSource),strlen(labSource));}
static unsigned sourceEditorLine(unsigned original){
    if(!original||!sourceEditorMapped()||original==sourceImportRemovedLine)return 0;
    return original-(sourceImportRemovedLine&&original>sourceImportRemovedLine?1:0);
}
static bool recordLoadedSource(const char *text,bool original){
    loadedSourceText.reset();loadedSourceMap.reset();
    if(!text||strlen(text)>=sourceScratchCapacity)return false;
    auto copy=makeScratch<char>(strlen(text)+1);
    auto map=makeScratch<uint16_t>(2048);
    if(!copy||!map)return false;
    auto verified=makeScratch<LabAsmResult>(1);
    if(!verified||!labAssemble(text,verified[0],map.get())||verified[0].address!=debugStart||verified[0].length!=debugSize||sdHash(verified[0].bytes,verified[0].length)!=debugHash)return false;
    strcpy(copy.get(),text);loadedSourceText=std::move(copy);loadedSourceMap=std::move(map);
    loadedSourceRevision=debugRevision;loadedSourceOriginal=original;return true;
}
static bool ensureLoadedSource(){
    if(loadedSourceAvailable())return true;
    if(!workshopLoaded||!debugSize||debugSize>2048)return false;
    auto text=makeScratch<char>(sourceScratchCapacity);
    auto raw=makeScratch<uint8_t>(debugSize);
    if(!text||!raw)return false;
    takeCPU();bool unchanged=codeHash(debugStart,debugSize)==debugHash;
    if(unchanged)for(unsigned i=0;i<debugSize;++i)raw[i]=machine.hw.read(debugStart+i);
    giveCPU();
    if(!unchanged)return false;
    int n=snprintf(text.get(),sourceScratchCapacity,"ORG %04Xh\n",debugStart);
    return reconstructSource(raw.get(),debugSize,debugStart,text.get()+n,sourceScratchCapacity-n)&&recordLoadedSource(text.get(),false);
}
static unsigned loadedPCLine(uint16_t pc,bool changed){
    if(changed||!loadedSourceAvailable()||!loadedSourceMap||pc<debugStart||uint32_t(pc)>=uint32_t(debugStart)+debugSize)return 0;
    return loadedSourceMap[pc-debugStart];
}
static void captureDemo(const uint8_t *bytes, unsigned length) {
    demoGeneration=machineResetGeneration; demoPage = page; demoAddress = 0x2100; demoLength = length;
    bool reconstructed=reconstructSource(bytes, length, demoAddress, demoSource, sizeof(demoSource));
    if(reconstructed){
        auto text=makeScratch<char>(strlen(demoSource)+32);
        if(text){snprintf(text.get(),strlen(demoSource)+32,"ORG %04Xh\n%s",demoAddress,demoSource);recordLoadedSource(text.get(),false);}
    }
    if(reconstructed && !labSource[0] && !labAsmLine[0]) {
        strcpy(labSource,demoSource);sourceName[0]=sourceSDPath[0]=0;labSourceScroll=0;labAsmPC=demoAddress;
        labSourceView=true;labSourcePreview=false;labLineMenu=false;
    }
}
static char *sourceLine(unsigned index) {
    char *p = labSource;
    while (index-- && *p) {
        char *end = strchr(p, '\n');
        if (!end) return nullptr;
        p = end + 1;
    }
    return *p ? p : nullptr;
}
static bool selectSourceLine(unsigned index) {
    char *p = sourceLine(index);
    if (!p || labAsmLine[0]) return false;
    const size_t n = strcspn(p, "\n");
    if (n >= sizeof(labAsmLine)) return false;
    memcpy(labAsmLine, p, n);
    labAsmLine[n] = 0;
    editCursor=0;editOffset=0;editReplace=true;
    labSourceEditing = int(index);
    labAsmMode = 2;
    labKeyPage = 0;
    labSourceView = false;
    labAsmPreview = false;
    return true;
}
// Number of actual lines; a final newline does not create an extra source line.
static unsigned asmLineCount() {
    unsigned count=0;
    for (const char *p=labSource; *p; ++p)
        if (*p=='\n' || !p[1]) ++count;
    return count;
}
static void beginAsmAppend() {
    labAsmLine[0]=0;
    editCursor=editOffset=0;
    editReplace=false;
    labSourceEditing=labSourceInsert=-1;
    labSourceView=false;
    labAsmMode=0;
    labKeyPage=0;
    labAsmPreview=false;
    labLineMenu=false;
}
static void revealAsmLine(unsigned index) {
    if(index<labSourceScroll) labSourceScroll=index;
    if(index>=labSourceScroll+6) labSourceScroll=index-5;
}
static void newAsmDocument() {
    exampleLoaded=examplePending=-1;
    labSource[0]=sourceName[0]=sourceSDPath[0]=labAsmLine[0]=0;
    sourceLibraryEntry=nullptr;
    sourceLibraryHash=0;
    sourceLibraryAddress=0;
    labSourceScroll=0;
    labSelected=labSourceEditing=labSourceInsert=labSourceDelete=-1;
    labSourceFiles=labSourcePreview=labLineMenu=labAsmPreview=quickOperand=false;
    asmNewPending=false;
    labSourceView=true;
    editCursor=editOffset=0;
    editReplace=false;
    // Retain a valid user-selected ORG, otherwise use the normal workshop origin.
    if(labAsmPC<0x2000 || labAsmPC>=userRAMEnd()) labAsmPC=0x2100;
    snprintf(labMessage,sizeof(labMessage),"%s",tr("Toucher la ligne vide pour saisir","Tap the blank line to type"));
    dirty=true;
}
static bool appendAsmLine() {
    const size_t n = strlen(labSource), k = strlen(labAsmLine);
    if (labSourceInsert >= 0) {
        char *p = sourceLine(unsigned(labSourceInsert));
        if (!p || !k || n + k + 2 > labSourceCapacity) return false;
        memmove(p + k + 1, p, strlen(p) + 1);
        memcpy(p, labAsmLine, k);
        p[k] = '\n';
        labSourceInsert = -1;
        labAsmLine[0] = 0;
        labSourceView = true;
        labAsmPreview = false;
        return true;
    }
    if (labSourceEditing >= 0) {
        char *p = sourceLine(unsigned(labSourceEditing));
        if (!p || !k) return false;
        const size_t old = strcspn(p, "\n");
        if (n - old + k >= labSourceCapacity) return false;
        memmove(p + k, p + old, strlen(p + old) + 1);
        memcpy(p, labAsmLine, k);
        labSourceEditing = -1;
        labAsmLine[0] = 0;
        labAsmPreview = false;
        labSourceView = true;
        return true;
    }
    const size_t separator = n && labSource[n-1]!='\n' ? 1 : 0;
    if (!k || n + separator + k + 2 > labSourceCapacity) return false;
    if (separator) labSource[n]='\n';
    memcpy(labSource + n + separator, labAsmLine, k);
    labSource[n+separator+k] = '\n';
    labSource[n+separator+k+1] = 0;
    revealAsmLine(asmLineCount());
    labAsmLine[0] = 0;
    labAsmPreview = false;
    labSourceView = true;
    return true;
}
static bool deleteSourceLine(unsigned index) {
    char *p = sourceLine(index);
    if (!p) return false;
    char *end = strchr(p, '\n');
    if (end) memmove(p, end + 1, strlen(end + 1) + 1);
    else *p = 0;
    return true;
}
static LabAsmResult labAssembly;
static uint8_t labBefore[8];
static uint8_t labEdit = 0; // 1 dump address, 2 byte, 3 disasm, 4 asm address, 5 register, 6 SD address, 7 length
static uint16_t labValue = 0, labOriginal = 0, labEditAddress = 0;
static uint8_t labDigits = 0, labRegister = 0;
static const char *const labKeys[6][24] = {
    {"LD","ADD","ADC","SUB","SBC","INC","DEC","AND","OR","XOR","CP","JP","JR","DJNZ","CALL","RET","PUSH","POP","IN","OUT","BIT","SET","RES","NOP"},
    {"A","B","C","D","E","H","L","AF","BC","DE","HL","IX","IY","SP","I","R","NZ","Z","NC","PO","PE","P","M","(HL)"},
    {"0","1","2","3","4","5","6","7","8","9","A","B","C","D","E","F","h","$","+","-","(",")",",","'"},
    {"A","B","C","D","E","F","G","H","I","J","K","L","M","N","O","P","Q","R","S","T","U","V","W","X"},
    {"Y","Z","HALT","EI","DI","IM","RETI","RETN","EX","EXX","RST","LDIR","LDDR","RLC","RRC","RL","RR","SLA","SRA","SRL","NEG","CPL","SCF","CCF"},
    {"ORG","DB","DW","EQU","LDI","LDD","CPI","CPIR","CPD","CPDR","INI","INIR","IND","INDR","OUTI","OTIR","OUTD","OTDR","DAA","RLA","RRA","RLCA","RRCA",":"}
};
static const char *const labRegNames[] = {"AF","BC","DE","HL","AF'","BC'","DE'","HL'","PC","SP","IX","IY","I","R"};
static const Page labPages[] = {LAB_DUMP, LAB_DIS, LAB_ASM, LISTING, LAB_REG, FILES};
static const char *const labTabs[] = {"MEM","DESASM","ASM","DEBUG","REG","SD"};
static uint16_t debugRows[6];
static uint32_t lastBPTime=0;
static int lastBPAddress=-1;

static uint16_t labLastRegs[14];
static uint8_t labLastMemory[56];
static bool labDataValid=false;
static View lastLiveView{};
static bool lastLiveValid=false;
static bool labMemoryMarked[7]={};
static bool labRegisterMarked[14]={};
static bool debugSplit=true;
static int flagHelp=-1;
static bool debugFlagsValid=false;
static uint8_t debugPreviousF=0,debugChangedF=0;
static uint32_t debugPreviousGeneration=0;
static uint64_t debugPreviousCycles=0;
static uint16_t debugPreviousRegs[mpf26::Count]{};
static unsigned debugChangedRegs=0;
static void recordDebugChanges(const View &v){
    if(!debugFlagsValid||debugPreviousGeneration!=machineResetGeneration){
        debugChangedF=0;debugChangedRegs=0;
    }else if(v.cycles!=debugPreviousCycles||v.f!=debugPreviousF||memcmp(v.regs,debugPreviousRegs,sizeof(debugPreviousRegs))){
        debugChangedF=v.f^debugPreviousF;debugChangedRegs=0;
        for(unsigned i=0;i<mpf26::Count;++i)if(v.regs[i]!=debugPreviousRegs[i])debugChangedRegs|=1u<<i;
    }
    debugPreviousF=v.f;debugPreviousCycles=v.cycles;debugPreviousGeneration=machineResetGeneration;
    memcpy(debugPreviousRegs,v.regs,sizeof(debugPreviousRegs));debugFlagsValid=true;
}
static constexpr const char *flagLabels[]={"S","Z","Y","H","X","P/V","N","C"};
static constexpr const char *flagFR[][3]={
    {"Signe : bit 7 du resultat.","1 si le bit de signe est actif.","Ex. 80h apres une operation."},
    {"Zero : resultat egal a zero.","1 si le resultat est nul.","Ex. XOR A : A=00h, Z=1."},
    {"Bit 5 non documente (Y).","Depend de l'instruction.","Ne pas l'utiliser comme test general."},
    {"Demi-retenue : entre bits 3 et 4.","Utile pour l'arithmetique BCD.","Ex. 0Fh + 01h : H=1."},
    {"Bit 3 non documente (X).","Depend de l'instruction.","Ne pas l'utiliser comme test general."},
    {"Parite ou debordement signe.","Arithmetique : overflow signe.","Ex. 7Fh + 01h : P/V=1."},
    {"Soustraction : bit N.","Indique une operation subtractive.","Ex. SUB 01h : N=1."},
    {"Retenue ou emprunt.","Ex. FFh + 01h : C=1.","Apres SUB, C indique un emprunt."}
};
static constexpr const char *flagEN[][3]={
    {"Sign: result bit 7.","1 when the sign bit is set.","E.g. 80h after an operation."},
    {"Zero: result is zero.","1 when the result is zero.","E.g. XOR A: A=00h, Z=1."},
    {"Undocumented bit 5 (Y).","Depends on the instruction.","Not a general condition test."},
    {"Half carry: between bits 3 and 4.","Used for BCD arithmetic.","E.g. 0Fh + 01h: H=1."},
    {"Undocumented bit 3 (X).","Depends on the instruction.","Not a general condition test."},
    {"Parity or signed overflow.","Arithmetic: signed overflow.","E.g. 7Fh + 01h: P/V=1."},
    {"Subtract: N flag.","Indicates a subtract operation.","E.g. SUB 01h: N=1."},
    {"Carry or borrow.","E.g. FFh + 01h: C=1.","After SUB, C indicates borrow."}
};
static bool disDetail=false, disFromDebugger=false;
static uint16_t disSelected=0;
static uint16_t disRows[9];
static bool asmHelp=false;
static int asmHelpPage=0;
static char asmHelpMnemonic[16]="LD";
static const char *asmHelpItems[6];
static const LabOpInfo *asmHelpInfo[6];
static uint16_t labLastAddress=0;
static bool isLabPage(Page p) {
    return p == LISTING || p == LAB_DUMP || p == LAB_DIS || p == LAB_ASM || p == LAB_REG;
}
static void labStatus(const char *msg) {
    snprintf(labMessage, sizeof(labMessage), "%s", msg);
    dirty = true;
}
// Eight independent source slots; slot zero is the default.
static unsigned asmSourceSlot = 0;
static const char *workshopPath() {
    static char path[64];
    if (!asmSourceSlot) return "/SouthernCross/PROGRAMS/WORKSHOP.ASM";
    snprintf(path, sizeof(path), "/SouthernCross/PROGRAMS/WORK%02u.ASM", asmSourceSlot);
    return path;
}
// Bounded recursive browser. No dynamic allocation for the file index.
static char asmPathFallback[64][112];
static char (*asmPaths)[112]=asmPathFallback;
static ScratchBuffer<char> asmPathBuffer;
static unsigned asmPathCapacity=64;
static void allocateAsmIndex(){
    if(asmPathBuffer)return;
    constexpr unsigned capacity=160;
#if defined(ARDUINO_ARCH_ESP32)
    asmPathBuffer.reset(static_cast<char*>(heap_caps_malloc(capacity*112,MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT)));
#else
    asmPathBuffer=makeScratch<char>(capacity*112);
#endif
    if(asmPathBuffer){asmPaths=reinterpret_cast<char (*)[112]>(asmPathBuffer.get());asmPathCapacity=capacity;}
}
static unsigned asmPathCount=0,asmPathScroll=0,asmPathSelected=0;
static bool asmScanLimited=false;
static bool asmScanError=false;
static void scanAsmDirectory(const char *dir, unsigned depth, unsigned kind=2, unsigned limit=160) {
    File root=SD_MMC.open(dir,FILE_READ);
    if(!root || !root.isDirectory()){asmScanError=true;return;}
    for(File item=root.openNextFile();item;item=root.openNextFile()) {
        char path[112];
        const char *name=item.name();
        int len=snprintf(path,sizeof(path),"%s%s%s",name[0]=='/'?"":dir,name[0]=='/'?"":"/",name);
        bool directory=item.isDirectory();
        item.close();
        if(len<=0 || size_t(len)>=sizeof(path)){asmScanLimited=true;continue;}
        if(strncmp(path,"/SouthernCross/PROGRAMS/",sizeof("/SouthernCross/PROGRAMS/")-1)!=0)continue;
        if(directory){
            if(depth<4)scanAsmDirectory(path,depth+1,kind,limit);
            else asmScanLimited=true;
        }else{
            const char *ext=strrchr(path,'.');
            const char *wanted=kind==2?"ASM":kind==1?"HEX":"BIN";
            if(!ext || strlen(ext)!=4 || toupper((unsigned char)ext[1])!=wanted[0] ||
               toupper((unsigned char)ext[2])!=wanted[1] || toupper((unsigned char)ext[3])!=wanted[2])continue;
            if(asmPathCount>=asmPathCapacity || asmPathCount>=limit){asmScanLimited=true;break;}
            strcpy(asmPaths[asmPathCount++],path);
        }
        if(asmPathCount>=asmPathCapacity || asmPathCount>=limit){asmScanLimited=true;break;}
    }
    root.close();
}
static void scanProgramPaths(unsigned kind, unsigned limit=160){
    asmPathCount=asmPathScroll=asmPathSelected=0;
    asmScanLimited=asmScanError=false;
    if(!sdOK)return;
    allocateAsmIndex();
    scanAsmDirectory("/SouthernCross/PROGRAMS",0,kind,limit);
    // Insertion sort avoids an extra index array and makes page order repeatable.
    for(unsigned i=1;i<asmPathCount;++i){
        char path[112];strcpy(path,asmPaths[i]);unsigned j=i;
        while(j && strcmp(asmPaths[j-1],path)>0){strcpy(asmPaths[j],asmPaths[j-1]);--j;}
        strcpy(asmPaths[j],path);
    }
}
static void scanAsmPaths(){
    scanProgramPaths(2);
    if(!sdOK){labStatus(tr("Carte SD indisponible","SD card unavailable"));return;}
    labStatus(asmScanError?tr("Dossier absent ou erreur lecture","Folder missing or read error"):
              asmScanLimited?tr("Liste limitee (taille / profondeur)","List limited (size / depth)"):
              asmPathCount?tr("Choisir un fichier ASM","Select an ASM file"):
              tr("Aucun fichier ASM","No ASM files"));
}
static bool asmBrowse=false;
static bool validSaveName(const char *name) {
    const size_t n = strlen(name);
    if (!n || n>28) return false;
    for (size_t i=0;i<n;++i) {
        const char c=name[i];
        if (!((c>='A'&&c<='Z')||(c>='0'&&c<='9')||c=='_'||c=='-')) return false;
    }
    return true;
}
static bool writeProgramFile(const char *path,const uint8_t *data,size_t n){
    return writeVerifiedSD(path,data,n);
}
// Keep original files until every selected format has been staged and verified.
// A residual .bak/.tmp after power loss is intentionally never overwritten.
struct ProgramSaveItem {
    char target[112]{}, temp[120]{}, backup[120]{};
    bool backed=false, committed=false;
};
static bool prepareSaveItem(ProgramSaveItem &item,const char *path) {
    snprintf(item.target,sizeof(item.target),"%s",path);
    snprintf(item.temp,sizeof(item.temp),"%s.tmp",path);
    snprintf(item.backup,sizeof(item.backup),"%s.bak",path);
    char ready[128];
    snprintf(ready,sizeof(ready),"%s.ready",path);
    return !SD_MMC.exists(item.temp) && !SD_MMC.exists(item.backup) && !SD_MMC.exists(ready);
}
#include "SaveJournal.h"
static bool commitSave(ProgramSaveItem *items,unsigned count) {
    if(!count || count>3)return false;
    uint32_t lengths[3]{}, hashes[3]{};
    for(unsigned i=0;i<count;++i)
        if(!digestSDFile(items[i].temp,lengths[i],hashes[i]))return false;
    for(unsigned i=0;i<count;++i) {
        auto &item=items[i];
        if(SD_MMC.exists(item.target)) {
            if(!SD_MMC.rename(item.target,item.backup))return false;
            item.backed=true;
        }
    }
    for(unsigned i=0;i<count;++i) {
        auto &item=items[i];
        if(!SD_MMC.rename(item.temp,item.target))return false;
        item.committed=true;
        if(!verifySingleFile(item.target,lengths[i],hashes[i]))return false;
    }
    return true;
}
static void saveNamedProgram(){
    takeCPU();const bool transfer=machine.hw.advanced.transfer;giveCPU();
    if(transfer){labStatus(tr("Terminer transfert CF","Finish CF transfer"));return;}
    if(!sdOK){labStatus(tr("Carte SD indisponible","SD card unavailable"));return;}
    if(!labSource[0]||!saveName[0]){labStatus(tr("Nom ou programme vide","Empty name or program"));return;}
    if(SD_MMC.exists(saveIntentPath)||SD_MMC.exists(saveDonePath)){
        sdRecoveryState=recoverNamedSave();
        if(sdRecoveryState==3){labStatus(recoveryLabel());return;}
    }
    if(!validSaveName(saveName)){labStatus(tr("Nom : A-Z 0-9 _ - (28 max)","Name: A-Z 0-9 _ - (28 max)"));return;}
    char base[96],a[112],b[112],h[112];
    snprintf(base,sizeof(base),"/SouthernCross/PROGRAMS/%s",saveName);
    snprintf(a,sizeof(a),"%s.ASM",base);snprintf(b,sizeof(b),"%s/%s.BIN",binDir,saveName);snprintf(h,sizeof(h),"%s/%s.HEX",hexDir,saveName);
    for(const auto &entry:libraryCatalog){char leaf[40];snprintf(leaf,sizeof(leaf),"%s.ASM",saveName);if(!strcasecmp(entry.path,leaf)&&SD_MMC.exists(a)){labStatus(tr("Exemple protege : autre nom","Protected example: new name"));return;}}
    if(bundledProgram(a)||(saveBin&&bundledProgram(b))||(saveHex&&bundledProgram(h))){labStatus(tr("Exemple protege : autre nom","Protected example: new name"));return;}
    if(!confirmSave&&(SD_MMC.exists(a)||(saveBin&&SD_MMC.exists(b))||(saveHex&&SD_MMC.exists(h)))){confirmSave=true;labStatus(tr("Existe : confirmer Enregistrer","Exists: confirm Save"));return;}
    confirmSave=false;
    int n=snprintf(sourceScratch,sourceScratchCapacity,"ORG %04Xh\n%s",labAsmPC,labSource);
    if(n<=0||size_t(n)>=sourceScratchCapacity){labStatus(tr("Source trop longue","Source too long"));return;}
    if((saveBin||saveHex)&&(!labAssemble(sourceScratch,labObject)||!labObject.length)){labStatus(tr("Erreur ASM : corriger ou ASM seul","ASM error: fix or save ASM only"));return;}
    SD_MMC.mkdir("/SouthernCross");SD_MMC.mkdir("/SouthernCross/PROGRAMS");
    if(saveBin)SD_MMC.mkdir(binDir);if(saveHex)SD_MMC.mkdir(hexDir);
    ProgramSaveItem items[3];unsigned count=0;
    bool clear=prepareSaveItem(items[count++],a);
    if(saveBin)clear=prepareSaveItem(items[count++],b)&&clear;
    if(saveHex)clear=prepareSaveItem(items[count++],h)&&clear;
    if(!clear){labStatus(tr("Recuperer .bak/.tmp sur PC","Recover .bak/.tmp on PC"));return;}
    SaveIntent intent{};
    memcpy(intent.magic,"SC25",4);
    snprintf(intent.name,sizeof(intent.name),"%s",saveName);
    intent.formats=1|(saveBin?2:0)|(saveHex?4:0);
    if(SD_MMC.exists(a))intent.existed|=1;
    if(saveBin&&SD_MMC.exists(b))intent.existed|=2;
    if(saveHex&&SD_MMC.exists(h))intent.existed|=4;
    sealIntent(intent);
    if(!writeVerifiedSD(saveIntentPath,reinterpret_cast<const uint8_t*>(&intent),sizeof(intent))) {
        if(!removeIfPresent(saveIntentPath))sdRecoveryState=3;
        labStatus(tr("Echec journal SD","SD journal failed"));return;
    }
    auto failed=[&](){
        sdRecoveryState=recoverNamedSave();
        labStatus(sdRecoveryState==1?tr("Echec : anciens fichiers preserves","Failed: old files preserved"):recoveryLabel());
    };
    if(!writeProgramFile(items[0].temp,(const uint8_t*)sourceScratch,n)){failed();return;}
    if(saveBin&&!writeProgramFile(items[1].temp,labObject.bytes,labObject.length)){failed();return;}
    if (saveHex) {
        auto hexRecord = [&](unsigned i, char *record, size_t capacity) -> size_t {
            if (i>=labObject.length) return snprintf(record,capacity,":00000001FF\n");
            unsigned count=std::min(16u,unsigned(labObject.length-i));
            unsigned addr=labObject.address+i, sum=count+(addr>>8)+(addr&255);
            int pos=snprintf(record,capacity,":%02X%04X00",count,addr);
            for (unsigned j=0;j<count;++j) {
                unsigned v=labObject.bytes[i+j]; sum+=v;
                pos+=snprintf(record+pos,capacity-pos,"%02X",v);
            }
            pos+=snprintf(record+pos,capacity-pos,"%02X\n",(-sum)&255);
            return pos;
        };
        File f=SD_MMC.open(items[count-1].temp,FILE_WRITE);
        if (!f) { failed(); return; }
        bool ok=true; size_t written=0;
        for (unsigned i=0;;i+=16) {
            char record[48]; size_t count=hexRecord(i,record,sizeof(record));
            if (f.write(reinterpret_cast<const uint8_t*>(record),count)!=count) {ok=false;break;}
            written+=count;
            if (i>=labObject.length) break;
        }
        f.close();
        File check=SD_MMC.open(items[count-1].temp,FILE_READ);
        ok=ok && check && check.size()==written;
        for (unsigned i=0;ok;i+=16) {
            char expected[48]; uint8_t actual[48];
            size_t count=hexRecord(i,expected,sizeof(expected));
            ok=check.read(actual,count)==count && memcmp(actual,expected,count)==0;
            if (i>=labObject.length) break;
        }
        if (check) check.close();
        if (!ok) { failed(); return; }
    }
    if(!commitSave(items,count) || !SD_MMC.rename(saveIntentPath,saveDonePath)) {failed();return;}
    uint8_t result=recoverNamedSave();
    sdRecoveryState=result==2?0:3;
    snprintf(sourceSDPath,sizeof(sourceSDPath),"%s",a);
    sourceSDHash=sdHash(reinterpret_cast<const uint8_t*>(labSource),strlen(labSource));sourceSDOrigin=labAsmPC;
    snprintf(sourceName,sizeof(sourceName),"%s.ASM",saveName);
    recordSourceDisk(size_t(n),sdHash(reinterpret_cast<const uint8_t*>(sourceScratch),size_t(n)));
    labStatus(result==2?tr("Programme enregistre sur SD","Program saved to SD"):
                       tr("Sauve : journal a recuperer","Saved: journal needs recovery"));
}

// Save the opened document to its exact path, never to an inferred basename.
// A stale or missing original must be reopened or saved under a new name.
static bool saveLinkedWorkshopSource(){
    if(!sdOK||!sourceSDPath[0]||!sourceDiskKnown||!labSource[0]||labAsmLine[0]){
        labStatus(tr("Ouvrir une source SD ou Enregistrer sous","Open SD source or Save as"));return false;
    }
    takeCPU();const bool transfer=machine.hw.advanced.transfer;giveCPU();
    if(transfer||sdTransactionPending()){
        labStatus(tr("SD occupee : transfert ou journal","SD busy: transfer or journal"));return false;
    }
    if(linkedSourceProtected(sourceSDPath)){
        labStatus(tr("Exemple protege : Enregistrer sous","Protected example: Save as"));return false;
    }
    if(!readableSDPath(sourceSDPath)||!verifySingleFile(sourceSDPath,sourceDiskLength,sourceDiskHash)){
        labStatus(tr("SD modifiee : rouvrir ou sauver sous","SD changed: reopen or save as"));return false;
    }
    const uint32_t current=sdHash(reinterpret_cast<const uint8_t*>(labSource),strlen(labSource));
    if(current==sourceSDHash&&sourceSDOrigin==labAsmPC){labStatus(tr("Deja enregistre - RAM intacte","Already saved - RAM unchanged"));return true;}
    const int n=snprintf(sourceScratch,sourceScratchCapacity,"ORG %04Xh\n%s",labAsmPC,labSource);
    if(n<=0||size_t(n)>=sourceScratchCapacity){labStatus(tr("Source trop longue","Source too long"));return false;}
    const auto *bytes=reinterpret_cast<const uint8_t*>(sourceScratch);
    if(!replaceVerifiedAsm(sourceSDPath,bytes,size_t(n),sourceDiskLength,sourceDiskHash)){
        labStatus(tr("Echec SD : original / journal a verifier","SD failed: check original / journal"));return false;
    }
    recordSourceDisk(size_t(n),sdHash(bytes,size_t(n)));
    sourceSDHash=current;sourceSDOrigin=labAsmPC;
    labStatus(tr("Source SD enregistree - RAM intacte","SD source saved - RAM unchanged"));
    return true;
}

static bool saveWorkshopSource() {
    if (!sdOK || !labSource[0] || SD_MMC.exists(workshopPath())) return false;
    SD_MMC.mkdir("/SouthernCross");
    SD_MMC.mkdir("/SouthernCross/PROGRAMS");
    auto &text=sourceScratch;
    int n = snprintf(text, sourceScratchCapacity, "ORG %04Xh\n%s", labAsmPC, labSource);
    if (n <= 0 || size_t(n) >= sourceScratchCapacity) return false;
    return saveNewVerifiedSD(workshopPath(),reinterpret_cast<const uint8_t *>(text),size_t(n));
}
static char sourceImportError[140]="";
static bool importEditableSource(char *text,size_t n,const char *name){
    snprintf(sourceImportError,sizeof(sourceImportError),"%s",tr("Source trop longue / NUL","Source too long / NUL"));
    if(n>=sourceScratchCapacity||memchr(text,0,n))return false;
    text[n]=0;
    auto parsed=makeScratch<LabAsmResult>(1);
    if(!parsed){snprintf(sourceImportError,sizeof(sourceImportError),"%s",tr("RAM insuffisante","Not enough RAM"));return false;}
    auto &preamble=parsed[0];
    size_t orgStart=0,orgEnd=0;
    if(!labAssemble(text,preamble,nullptr,&orgStart,&orgEnd)){
        snprintf(sourceImportError,sizeof(sourceImportError),tr("Ligne %u : %s","Line %u: %s"),preamble.errorLine,preamble.error);
        return false;
    }
    unsigned removed=0;
    if(orgEnd>orgStart){
        removed=1;for(size_t i=0;i<orgStart;++i)if(text[i]=='\n'||(text[i]=='\r'&&text[i+1]!='\n'))++removed;
        memmove(text+orgStart,text+orgEnd,strlen(text+orgEnd)+1);
    }
    if((uint8_t)text[0]==0xEF&&(uint8_t)text[1]==0xBB&&(uint8_t)text[2]==0xBF)
        memmove(text,text+3,strlen(text+3)+1);
    size_t dst=0;
    for(size_t src=0;text[src];++src){
        char c=text[src];
        if(c=='\r'){if(text[src+1]=='\n')continue;c='\n';}
        text[dst++]=c;
    }
    if(dst>=labSourceCapacity-1 && dst && text[dst-1]!='\n')return false;
    if(dst>=labSourceCapacity)return false;
    if(dst && text[dst-1]!='\n')text[dst++]='\n';
    text[dst]=0;
    strcpy(labSource,text);
    exampleLoaded=examplePending=-1;
    sourceSDPath[0]=0;snprintf(sourceName,sizeof(sourceName),"%s",name?name:"");
    labAsmPC=preamble.address;
    labSourceScroll=0;labSourcePreview=false;
    labSourceEditing=labSourceInsert=labSourceDelete=-1;labSelected=-1;
    labLineMenu=false;labAsmPreview=false;
    sourceLibraryEntry=nullptr;
    sourceImportRemovedLine=removed;sourceEditorRevision=0;
    sourceImportError[0]=0;
    return true;
}
static bool openWorkshopSource(const char *explicitPath=nullptr) {
    allocateSourceEditor();
    snprintf(sourceImportError,sizeof(sourceImportError),"%s",tr("Lecture SD impossible / taille","SD read failed / size"));
    if (!sdOK || labAsmLine[0]) return false;
    const char *path=explicitPath?explicitPath:(asmBrowse && asmPathCount ? asmPaths[asmPathSelected] : workshopPath());
    if(!readableSDPath(path))return false;
    File f = SD_MMC.open(path, FILE_READ);
    if (!f || f.isDirectory()) {if(f)f.close();return false;}
    auto &text=sourceScratch;
    size_t n = f.size();
    bool ok = n && n < sourceScratchCapacity && f.read(reinterpret_cast<uint8_t *>(text), n) == n && f.size()==n;
    f.close();
    if (!ok) return false;
    text[n] = 0;
    if(memchr(text,0,n)!=nullptr)return false;
    const char *base=strrchr(path,'/');
    const LibraryEntry *matched=nullptr;
    const char prefix[]="/SouthernCross/PROGRAMS/";
    if(!strncmp(path,prefix,sizeof(prefix)-1)){
        const uint32_t hash=sdHash(reinterpret_cast<const uint8_t*>(text),n);
        for(const auto &entry:libraryCatalog){
            if(!strcmp(path+sizeof(prefix)-1,entry.path)&&n==entry.size&&hash==entry.hash){matched=&entry;break;}
        }
    }
    const uint32_t diskHash=sdHash(reinterpret_cast<const uint8_t*>(text),n);
    if(!importEditableSource(text,n,base?base+1:path))return false;
    recordSourceDisk(n,diskHash);
    snprintf(sourceSDPath,sizeof(sourceSDPath),"%s",path);
    sourceSDHash=sdHash(reinterpret_cast<const uint8_t*>(labSource),strlen(labSource));sourceSDOrigin=labAsmPC;
    sourceLibraryEntry=matched;sourceLibraryHash=sdHash(reinterpret_cast<const uint8_t*>(labSource),strlen(labSource));sourceLibraryAddress=labAsmPC;
    return true;
}
static void checkAsm() {
    char source[128];
    snprintf(source, sizeof(source), "ORG %04Xh\n%s", labAsmPC, labAsmLine);
    labAsmPreview = false;
    if (!labAssemble(source, labAssembly)) {
        snprintf(labMessage, sizeof(labMessage), "Erreur : %.48s", labAssembly.error);
    } else if (labAssembly.address != labAsmPC || labAssembly.length > sizeof(labBefore)) {
        labStatus("Une instruction (8 octets max)");
    } else {
        takeCPU();
        bool stopped = !running;
        for (unsigned i=0; i<labAssembly.length; ++i) labBefore[i] = machine.hw.read(labAsmPC+i);
        giveCPU();
        if (!stopped) { labStatus("STOP avant verification"); return; }
        char bytes[25] = "";
        for (unsigned i=0; i<labAssembly.length; ++i) snprintf(bytes+i*3, 4, "%02X ", labAssembly.bytes[i]);
        snprintf(labMessage, sizeof(labMessage), "Code : %s | ECRIRE", bytes);
        labAsmPreview = true;
    }
    dirty = true;
}
static void commitAsm() {
    if (!labAsmPreview) { labStatus("Verifier avec TEST avant ECRIRE"); return; }
    takeCPU();
    bool ok = !running && labAssembly.address == labAsmPC && labAsmPC >= 0x2000 &&
              uint32_t(labAsmPC)+labAssembly.length <= userRAMEnd();
    for (unsigned i=0; ok && i<labAssembly.length; ++i) ok = machine.hw.read(labAsmPC+i) == labBefore[i];
    if (ok) {
        for (unsigned i=0; i<labAssembly.length; ++i) machine.hw.write(labAsmPC+i, labAssembly.bytes[i]);
        loadedProgram = -1;
        labAsmPC += labAssembly.length;
        if(labAsmPC>labEntry){fileAddress=labEntry;fileLength=labAsmPC-labEntry;}
        labAsmLine[0] = 0;
    }
    giveCPU();
    labAsmPreview = false;
    labStatus(ok ? "RAM modifiee - instruction suivante" : "Refus : CPU actif / RAM modifiee");
}
static const LibraryEntry *trustedAsmEntry(const char *source){
    if(!sourceLibraryEntry || !source || sourceLibraryAddress!=labAsmPC || sourceLibraryHash!=sdHash(reinterpret_cast<const uint8_t*>(labSource),strlen(labSource)))return nullptr;
    const char *name=strrchr(sourceLibraryEntry->path,'/');name=name?name+1:sourceLibraryEntry->path;
    const char *newline=strchr(source,'\n');
    return !strcmp(name,sourceName)&&newline&&!strcmp(newline+1,labSource)?sourceLibraryEntry:nullptr;
}
// Full source assembly for the browser. No RAM write until assembly succeeds.
static bool loadAsmSource(const char *source, char *message, size_t capacity, const char *explicitName=nullptr) {
    static LabAsmResult result;
    if (!machine.hw.neoMode && (strstr(source,"REQUIRES_ROM=SCNEO") ||
            (explicitName && !strncmp(explicitName,"SCNEO_",6)))) {
        snprintf(message,capacity,"%s",tr("ROM SCNEO 1.0 requise","SCNEO 1.0 ROM required"));return false;
    }
    if (!labAssemble(source, result)) {
        snprintf(message, capacity, tr("Ligne %u : %s","Line %u: %s"), result.errorLine, result.error);
        return false;
    }
    if (result.address < 0x2000 || uint32_t(result.address)+result.length > userRAMEnd() || !result.length) {
        snprintf(message,capacity,"%s",tr("Programme hors RAM","Program outside RAM")); return false;
    }
    takeCPU();
    // Only trust metadata for the exact, still-unmodified source opened
    // from SD. User edits or unrelated Web drafts do not inherit it.
    if(sourceLibraryEntry && (source==sourceScratch || explicitName) && sourceLibraryAddress==result.address &&
       sourceLibraryHash==sdHash(reinterpret_cast<const uint8_t*>(labSource),strlen(labSource))) {
        const char *name=strrchr(sourceLibraryEntry->path,'/');name=name?name+1:sourceLibraryEntry->path;
        // For Web requests with an explicit name, compare the actual submitted text too.
        const char *newline=strchr(source,'\n');
        if(!strcmp(name,sourceName)&&newline&&!strcmp(newline+1,labSource)) {
            const auto check=libraryCheck(sourceLibraryEntry);
            if(check.message){snprintf(message,capacity,"%s",check.message);giveCPU();return false;}
        }
    }
    if(machine.hw.advanced.transfer){snprintf(message,capacity,"%s",tr("Terminer le transfert CF","Finish CF transfer"));giveCPU();return false;}
    if (running) toggleRun();
    for (unsigned i=0;i<result.length;++i) machine.hw.write(result.address+i,result.bytes[i]);
    for(unsigned i=0;i<result.length;++i)if(machine.hw.read(uint16_t(result.address+i))!=result.bytes[i]){snprintf(message,capacity,"%s",tr("Verification RAM echouee","RAM verification failed"));giveCPU();return false;}
    machine.cpu.pc=result.address;machine.cpu.sp=userStack();machine.cpu.halted=false;
    machine.cpu.iff1=machine.cpu.iff2=false;machine.cpu.iff_delay=0;
    machine.cpu.int_pending=machine.cpu.nmi_pending=false;
    workshopLoaded=true;loadedProgram=-1;clearBreakpoints();temporaryBreak=-1;
    labEntry=labAsmPC=labDisAddress=result.address;memoryAddress=result.address;
    fileAddress=result.address;fileLength=result.length;labAsmPreview=false;
    demoPage=HOME;demoLength=0;
    identifyProgram(explicitName && *explicitName ? explicitName : source==sourceScratch && sourceName[0]?sourceName:tr("Atelier ASM","ASM workshop"),result.address,result.length);
    giveCPU();
    recordLoadedSource(source,true);
    snprintf(message,capacity,tr("%u octets charges a %04Xh. PC positionne.","%u bytes loaded at %04Xh. PC set."),result.length,result.address);
    go(LISTING);return true;
}
static void beginLabEdit(uint8_t kind, uint16_t value) {
    labEdit = kind;
    labValue = labOriginal = value;
    labDigits = 0;
    dirty = true;
}
static void finishLabEdit() {
    if (labEdit == 1) {memoryKeypadFocus=false;memoryRange(0,0xFFFF,labValue);}
    else if(labEdit==9){
        if(labValue<=memoryLast){memoryKeypadFocus=false;memoryRange(labValue,memoryLast,labValue);}
        else snprintf(memoryNotice,sizeof(memoryNotice),"%s",tr("Debut > fin : modifier FIN","Start > end: change END"));
    } else if(labEdit==10){
        if(labValue>=memoryFirst){memoryKeypadFocus=false;memoryRange(memoryFirst,labValue,memoryAddress);}
        else snprintf(memoryNotice,sizeof(memoryNotice),"%s",tr("Fin < debut : modifier DEBUT","End < start: change START"));
    }
    else if(labEdit==8){takeCPU();bool ok=!running&&(hasBreakpoint(labValue)||toggleBreakpoint(labValue));giveCPU();labStatus(ok?tr("Point ajoute","Breakpoint added"):tr("STOP / limite 8","STOP / limit 8"));}
    else if (labEdit == 3) { labDisAddress = labValue; labHistoryCount = 0; }
    else if (labEdit == 4) {
        if (labValue >= 0x2000 && labValue < userRAMEnd()) {
            labAsmPC = labValue; labAsmPreview = false;
            labStatus(tr("Origine modifiee; PC inchange","Origin changed; PC unchanged"));
        } else labStatus(tr("Origine hors RAM utilisateur","Origin outside user RAM"));
    } else if (labEdit == 6 || labEdit == 7) {
        bool ok=false;
        if(labEdit==6 && labValue>=0x2000 && labValue<0x4000) {
            fileAddress=labValue;
            if(fileLength>0x4000-fileAddress)fileLength=0x4000-fileAddress;
            ok=true;
        } else if(labEdit==7 && labValue>0 && labValue<=0x4000-fileAddress) {
            fileLength=labValue;
            ok=true;
        }
        snprintf(notice,sizeof(notice),"%s",ok?"Parametre valide":"Refus : plage RAM 2000-3FFF");
    } else if (labEdit == 2 || labEdit == 5) {
        takeCPU();
        bool ok = false;
        if (!running && labEdit == 2 && ((labEditAddress >= 0x2000 && labEditAddress < 0x4000) || machine.hw.science.writable(labEditAddress)) &&
            labValue <= 255 && machine.hw.read(labEditAddress) == labOriginal) {
            machine.hw.write(labEditAddress, labValue); loadedProgram = -1; ok = true;
        } else if (!running && labEdit == 5) {
            ok = mpf26::edit(machine.cpu, labRegister, labOriginal, labValue);
            if (ok) { temporaryBreak = -1; loadedProgram = -1; if(labRegister==8)workshopLoaded=labValue>=0x2000&&labValue<0x4000; }
        }
        giveCPU();
        labStatus(ok ? "Modification OK" : "Refus : STOP / valeur modifiee / ROM");
        if(labEdit==2 && page==LAB_DUMP)snprintf(memoryNotice,sizeof(memoryNotice),"%s",ok?tr("Octet modifie","Byte updated"):tr("Refus : STOP / valeur changee / ROM","Refused: STOP / changed value / ROM"));
    }
    labEdit = 0;
    dirty = true;
}
static void drawLabEdit() {
    char line[64];
    const bool byte = labEdit == 2 || (labEdit == 5 && labRegister >= 12);
    label(160,64,labEdit==9?tr("DEBUT DE PLAGE","RANGE START"):labEdit==10?tr("FIN DE PLAGE","RANGE END"):labEdit==8?tr("ADRESSE POINT D ARRET","BREAKPOINT ADDRESS"):labEdit==2?"MODIFIER OCTET RAM":labEdit==5?"MODIFIER REGISTRE":labEdit==7?"TAILLE EN HEX (OCTETS)":labEdit==4?"ORIGINE DU CODE (ORG)":labEdit==1?"MEMOIRE A OBSERVER":labEdit==3?"DEBUT DESASSEMBLAGE":"DESTINATION RAM",1,yellow);
    snprintf(line,sizeof(line),byte?"%02X":"%04X",labValue);
    label(160,88,line,2);
    for(int i=0;i<16;++i) {
        char key[3];snprintf(key,sizeof(key),"%X",i);
        button(4+(i%8)*39,108+(i/8)*35,37,32,key,panelColor,2);
    }
    button(4,185,101,28,"ANNULER",panelColor);
    button(110,185,101,28,"VALIDER",green);
    button(216,185,100,28,"EFFACER",panelColor);
    label(160,226,"Saisie HEX | Effacer pour recommencer",1,muted);
}
static bool viewBreakpoint(const View &v,uint16_t addr) {
    for(int b:v.bpList) if(b==addr) return true;
    return false;
}
static void instructionRow(int x,int y,int width,uint16_t address,const uint8_t *raw,const View &v,bool compact) {
    auto d=studioDecode(address,raw);
    bool current=address==v.pc;
    uint16_t color=current?green:((y/14)%2?altRow:bg);
    lcd.fillRect(x,y,width,14,color);
    char text[64], bytes[13]="";
    for(int j=0;j<d.length && j<6;++j) snprintf(bytes+2*j,3,"%02X",raw[j]);
    snprintf(text,sizeof(text),"%c%04X",viewBreakpoint(v,address)?'*':current?'>':' ',address);
    leftText(x+2,y+3,text,viewBreakpoint(v,address)?0xF9A5:white);
    leftText(x+40,y+3,bytes,muted);
    snprintf(text,sizeof(text),compact?"%.31s":"%.32s",d.text);
    leftText(x+118,y+3,text,white);
}
static void asmMnemonic(const char *source, char *out, size_t capacity) {
    if (!capacity) return;
    while (*source==' ' || *source=='\t') ++source;
    const char *start=source;
    while (*source && *source!=' ' && *source!='\t' && *source!=':' && *source!=';' && *source!='\r' && *source!='\n') ++source;
    if (*source==':') {
        ++source;
        while (*source==' ' || *source=='\t') ++source;
        start=source;
        while (isalpha((unsigned char)*source)) ++source;
    }
    size_t n=std::min(size_t(source-start),capacity-1);
    for (size_t i=0;i<n;++i) out[i]=toupper((unsigned char)start[i]);
    out[n]=0;
}
static void prepareAsmHelp() {
    asmMnemonic(labAsmLine,asmHelpMnemonic,sizeof(asmHelpMnemonic));
    if(!asmHelpMnemonic[0])strcpy(asmHelpMnemonic,"LD");
    asmHelpPage=0;asmHelp=true;
}
// One canonical template list shared by both interfaces. The cache uses
// 16-bit indices (not strings) and is owned by the UI task, never the CPU.
static size_t expandAsmTemplate(const char *pat,char *out,size_t cap);
static char asmCacheMnemonic[16]="";
static uint16_t asmCache[7*256];
static unsigned asmCacheCount=0;
static const char *asmCachedPattern(unsigned i) {
    return labPatterns[asmCache[i]/256][asmCache[i]%256];
}
static const LabOpInfo &asmCachedInfo(unsigned i) {
    return labOpInfo[asmCache[i]/256][asmCache[i]%256];
}
static unsigned cacheAsmTemplates(const char *mnemonic) {
    if(!strcmp(asmCacheMnemonic,mnemonic))return asmCacheCount;
    snprintf(asmCacheMnemonic,sizeof(asmCacheMnemonic),"%s",mnemonic);
    asmCacheCount=0;
    const size_t len=strlen(mnemonic);
    for(int f=0;f<7;++f)for(int op=0;op<256;++op) {
        const char *pat=labPatterns[f][op];
        if(!pat || labUndoc[f][op] || strncmp(pat,mnemonic,len) || (pat[len] && pat[len]!=' '))continue;
        char expanded[64], prior[64];
        expandAsmTemplate(pat,expanded,sizeof(expanded));
        bool duplicate=false;
        for(unsigned i=0;i<asmCacheCount;++i) {
            expandAsmTemplate(asmCachedPattern(i),prior,sizeof(prior));
            if(!strcmp(expanded,prior)){duplicate=true;break;}
        }
        if(!duplicate)asmCache[asmCacheCount++]=uint16_t(f*256+op);
    }
    return asmCacheCount;
}
static bool asmHelpHasNext=false;
static void collectAsmHelp() {
    const unsigned count=cacheAsmTemplates(asmHelpMnemonic);
    const unsigned offset=unsigned(asmHelpPage)*6;
    memset(asmHelpItems,0,sizeof(asmHelpItems));
    memset(asmHelpInfo,0,sizeof(asmHelpInfo));
    for(unsigned i=0;i<6 && offset+i<count;++i) {
        asmHelpItems[i]=asmCachedPattern(offset+i);
        asmHelpInfo[i]=&asmCachedInfo(offset+i);
    }
    asmHelpHasNext=offset+6<count;
}
static void drawAsmHelp() {
    char line[64];
    snprintf(line,sizeof(line),tr("OPERANDES : %s | n=8 bits, w=16 bits","OPERANDS: %s | n=8 bits, w=16 bits"),asmHelpMnemonic);
    leftText(5,58,line,yellow);
    collectAsmHelp();
    for(int k=0;k<6;++k)if(asmHelpItems[k]){
        snprintf(line,sizeof(line),"%.50s",asmHelpItems[k]);
        for(char *c=line;*c;++c){if(*c=='@')*c='n';else if(*c=='%')*c='w';else if(*c=='~')*c='a';else if(*c=='^')*c='d';}
        lcd.fillRect(4,75+k*20,312,18,k%2?altRow:panelColor);
        leftText(8,76+k*20,line);
        snprintf(line,sizeof(line),"%s T | %s",asmHelpInfo[k]->cycles,asmHelpInfo[k]->flags);
        leftText(8,85+k*20,line,muted);
    }
    if(!asmHelpItems[0])leftText(8,85,tr("Aucun modele sur cette page","No template on this page"),muted);
    button(3,207,101,30,"< PAGE");button(109,207,101,30,"PAGE >",asmHelpHasNext?blue:panelColor);button(215,207,102,30,"RETOUR");
}
static size_t expandAsmTemplate(const char *pat,char *out,size_t cap) {
    if (!cap) return 0;
    size_t n=0;
    for(;*pat;++pat){
        const char *value=*pat=='@'?"00h":*pat=='%'?"2100h":*pat=='~'?"2100h":*pat=='^'?"+00h":nullptr;
        size_t k=value?strlen(value):1;
        if(n+k>=cap)break;
        if(value)memcpy(out+n,value,k);else out[n]=*pat;
        n+=k;
    }
    out[n]=0;return n;
}
static void chooseAsmTemplate(const char *pat) {
    // Keep indentation, label and trailing comment when replacing a line.
    char old[sizeof(labAsmLine)];
    memcpy(old,labAsmLine,sizeof(old));
    const char *start=old;
    while (*start==' ' || *start=='\t') ++start;
    size_t prefix=size_t(start-old);
    const char *end=start;
    while (isalnum((unsigned char)*end) || *end=='_') ++end;
    bool hasLabel=end>start && *end==':';
    if(hasLabel) prefix=size_t(end-old)+2;
    char expanded[96];
    expandAsmTemplate(pat,expanded,sizeof(expanded));
    const char *comment=strchr(old,';');
    size_t need=prefix+strlen(expanded)+(comment?strlen(comment)+1:0);
    if(need>=sizeof(labAsmLine)) { labStatus(tr("Ligne trop longue","Line too long")); return; }
    if(hasLabel) labAsmLine[prefix-1]=' ';
    strcpy(labAsmLine+prefix,expanded);
    if(comment) { strcat(labAsmLine," "); strcat(labAsmLine,comment); }
    editCursor=prefix+strlen(expanded);editOffset=0;editReplace=false;labAsmPreview=false;asmHelp=false;
    labStatus("Adapter puis Valider");
}
static bool beginQuickOperand() {
    if(labSelected<0)return false;
    const char *p=sourceLine(unsigned(labSelected));
    if(!p)return false;
    size_t n=strcspn(p,"\n;");
    while(n && (p[n-1]==' ' || p[n-1]=='\t' || p[n-1]=='\r'))--n;
    if(n<3||n>=sizeof(labAsmLine)||tolower((unsigned char)p[n-1])!='h')return false;
    size_t start=n-1;
    while(start&&isxdigit((unsigned char)p[start-1]))--start;
    if(!start||start==n-1||n-1-start>5|| (p[start-1]!=','&&p[start-1]!=' '))return false;
    if(!selectSourceLine(unsigned(labSelected)))return false;
    operandStart=start;operandEnd=n;operandDigits[0]=0;quickOperand=true;labLineMenu=false;return true;
}
static bool applyQuickOperand() {
    if(!operandDigits[0] || operandEnd<operandStart || operandEnd>strlen(labAsmLine))return false;
    char value[8];snprintf(value,sizeof(value),"0%sh",operandDigits);
    const size_t n=strlen(labAsmLine),k=strlen(value);
    if(n-(operandEnd-operandStart)+k>=sizeof(labAsmLine))return false;
    memmove(labAsmLine+operandStart+k,labAsmLine+operandEnd,n-operandEnd+1);
    memcpy(labAsmLine+operandStart,value,k);
    return appendAsmLine();
}
// Use specific operand-aware explanations for common learning instructions.
// The existing opcode table remains the reference for other decoded instructions.
static void labInstructionExplanation(const uint8_t *raw,char *text,size_t capacity){
    const auto *info=labInfo(raw);
    switch(raw[0]){
        case 0xDB:
            if((raw[1]&0xC0)==0x80 && (raw[1]&7)==6)
                snprintf(text,capacity,tr("Lit le port clavier %02Xh et place la valeur dans A. Les bits indiquent la touche et son etat.","Reads keypad port %02Xh into A. Bits encode the key and its state."),raw[1]);
            else snprintf(text,capacity,tr("Lit le port %02Xh dans A (adresse basse du bus E/S).","Reads port %02Xh into A (low I/O address byte)."),raw[1]);
            return;
        case 0xD3: snprintf(text,capacity,tr("Envoie A vers le port %02Xh. Le peripherique actif recoit cette valeur.","Writes A to port %02Xh. The active peripheral receives this value."),raw[1]);return;
        case 0x3E: snprintf(text,capacity,tr("Charge la valeur immediate %02Xh dans A.","Loads immediate value %02Xh into A."),raw[1]);return;
        case 0xC6: snprintf(text,capacity,tr("Ajoute %02Xh a A. Le resultat reste dans A ; les flags changent.","Adds %02Xh to A. The result stays in A; flags are updated."),raw[1]);return;
        case 0xCD: snprintf(text,capacity,tr("Appelle %04Xh. Empile l'adresse de retour ; SP diminue de 2.","Calls %04Xh. Pushes the return address; SP decreases by 2."),unsigned(raw[1]|(uint16_t(raw[2])<<8)));return;
        case 0xC9: snprintf(text,capacity,"%s",tr("Retour de sous-programme : depile le PC, SP augmente de 2.","Returns from a subroutine: pops PC, SP increases by 2."));return;
        case 0x76: snprintf(text,capacity,"%s",tr("Suspend le CPU jusqu'a une interruption acceptee ou RESET.","Suspends the CPU until an accepted interrupt or RESET."));return;
        case 0x28: snprintf(text,capacity,"%s",tr("Saut relatif si Z=1 (resultat nul). Sinon, continue a l'instruction suivante.","Relative jump if Z=1 (zero result). Otherwise continues to the next instruction."));return;
        case 0x20: snprintf(text,capacity,"%s",tr("Saut relatif si Z=0 (resultat non nul). Sinon, continue.","Relative jump if Z=0 (nonzero result). Otherwise continues."));return;
        case 0xF3: snprintf(text,capacity,"%s",tr("Desactive les interruptions masquables INT, pas NMI.","Disables maskable INT interrupts, not NMI."));return;
        case 0xFB: snprintf(text,capacity,"%s",tr("Autorise INT ; la prise en compte attend la fin de l'instruction suivante.","Enables INT; acknowledgement waits until after the next instruction."));return;
        case 0xCB: if((raw[1]&0xC0)==0x40){static const char *regs[]={"B","C","D","E","H","L","(HL)","A"};snprintf(text,capacity,tr("Teste le bit %u de %s. Z=1 si le bit vaut 0 ; la donnee ne change pas.","Tests bit %u of %s. Z=1 if the bit is 0; the operand is unchanged."),(raw[1]>>3)&7,regs[raw[1]&7]);return;}break;
    }
    snprintf(text,capacity,"%s",info?(english?info->en:info->fr):tr("Instruction non documentee dans cette table.","Instruction not documented in this table."));
}
// All memory navigation stays independent from the CPU PC and SP.
static void memoryRail(int y){
    const uint32_t rows=(uint32_t(memoryMaxTop())-memoryFirst)/8;
    const unsigned position=unsigned(std::max(85,std::min(182,y))-85);
    memoryMove(int32_t((rows*position+48)/97)-int32_t((uint32_t(memoryAddress)-memoryFirst)/8));
}
static void memoryShortcut(int action){
    if(action==-57){go(KEYBOARD);return;}
    takeCPU();
    bool ok=true;
    if(action==-50){ok=focusKeypadMemory();}
    else if(action==-51){
        if(!debugSize)ok=false;
        else {memoryKeypadFocus=false;memoryRange(debugStart,uint16_t(std::min(65535u,unsigned(debugStart)+debugSize-1)),debugStart);}
    } else {
        memoryKeypadFocus=false;
        if(action==-52 || action==-53){uint16_t a=action==-52?machine.cpu.pc:machine.cpu.sp;memoryRange(0,0xFFFF,a);}
        else if(action==-54)memoryRange(0,0x1FFF,0);
        else if(action==-55)memoryRange(0x2000,0x3FFF,0x2000);
        else if(action==-56)memoryRange(0,0xFFFF,memoryAddress);
    }
    giveCPU();
    if(!ok)snprintf(memoryNotice,sizeof(memoryNotice),"%s",action==-51?tr("Aucun programme charge","No loaded program"):tr("Adresse clavier inconnue","Unknown keypad address"));
    dirty=true;
}
static void drawLabBody(const View &v,bool live=false) {
    if(!live){lcd.fillRect(0,51,320,189,bg);lastLiveValid=false;}
    if (labEdit) { drawLabEdit(); return; }
    char line[96];
    if(page==LISTING && bpManager){
        if(live)return;
        leftText(8,56,tr("POINTS D ARRET (max. 8)","BREAKPOINTS (max. 8)"),yellow);
        leftText(8,71,tr("Toucher un point pour le retirer.","Tap a breakpoint to remove it."),muted);
        for(int i=0;i<8;++i){
            if(v.bpList[i]>=0){snprintf(line,sizeof(line),"%04Xh   X",v.bpList[i]);button(5+(i%2)*155,86+(i/2)*28,150,26,line,red);}
            else button(5+(i%2)*155,86+(i/2)*28,150,26,"---",panelColor);
        }
        button(5,201,101,36,tr("Retour","Back"),blue);
        button(110,201,101,36,tr("+ Ajouter","+ Add"),green);
        button(215,201,100,36,bpClearPending?tr("Confirmer","Confirm"):tr("Tout effacer","Clear all"),red);
        return;
    }
    if(page==LISTING && flagHelp>=0){
        if(live)return;
        snprintf(line,sizeof(line),"FLAG %s (bit %d) = %d",flagLabels[flagHelp],7-flagHelp,!!(v.f&(128>>flagHelp)));
        leftText(8,59,line,yellow);
        for(int i=0;i<3;++i)leftText(8,83+i*20,english?flagEN[flagHelp][i]:flagFR[flagHelp][i]);
        button(4,156,312,29,tr("Registres complets","All registers"),blue);
        button(4,188,312,18,tr("Retour DEBUG","Back to DEBUG"),panelColor);
        return;
    }
    if (page == LAB_DUMP) {
        const bool rangeChanged=!lastLiveValid || v.memAddr!=lastLiveView.memAddr || v.memFirst!=lastLiveView.memFirst || v.memLast!=lastLiveView.memLast;
        if(!live){
            snprintf(line,sizeof(line),tr("Debut %04X","Start %04X"),v.memFirst);button(3,52,115,22,line,blue);
            snprintf(line,sizeof(line),tr("Fin %04X","End %04X"),v.memLast);button(122,52,115,22,line,blue);
            button(241,52,75,22,v.run?"STOP":"RUN",v.run?red:green);
            leftText(5,76,tr("ADR","ADDR"),muted);leftText(51,76,tr("HEX (8 OCTETS)","HEX (8 BYTES)"),muted);leftText(243,76,"ASCII",muted);
        }
        bool anyChanged=false;
        for(int r=0;r<7;++r) {
            bool rowChanged=labDataValid&&labLastAddress==memoryAddress&&memcmp(labLastMemory+r*8,v.memory+r*8,8)!=0;
            const bool recentChanged=memcmp(v.memoryRecent+r*8,lastLiveView.memoryRecent+r*8,8)!=0;
            if(live&&!rangeChanged&&!rowChanged&&!recentChanged&&!labMemoryMarked[r])continue;
            labMemoryMarked[r]=rowChanged;anyChanged|=rowChanged;
            lcd.fillRect(3,85+r*14,296,14,r%2?altRow:bg);
            uint32_t rowAddress=uint32_t(v.memAddr)+r*8;
            if(rowAddress>v.memLast || rowAddress>65535)continue;
            snprintf(line,sizeof(line),"%04X",unsigned(rowAddress));leftText(5,88+r*14,line,yellow);
            char ascii[9];
            for(int c=0;c<8;++c) {
                int k=r*8+c;uint8_t b=v.memory[k];
                if(rowAddress+c>v.memLast || rowAddress+c>65535){ascii[c]=' ';leftText(51+c*19,88+r*14,"--",muted);continue;}
                snprintf(line,sizeof(line),"%02X",b);
                bool changed=labDataValid&&labLastAddress==memoryAddress&&labLastMemory[k]!=b;
                if(v.memoryRecent[k])lcd.fillRect(49+c*19,86+r*14,18,12,green);
                leftText(51+c*19,88+r*14,line,changed?yellow:white);
                ascii[c]=(b>=32&&b<127)?char(b):'.';
            }
            ascii[8]=0;leftText(243,88+r*14,ascii,muted);
        }
        memcpy(labLastMemory,v.memory,56);labLastAddress=memoryAddress;labDataValid=true;
        memoryHighlightUntil=anyChanged?millis()+500:0;
        if(rangeChanged){
            lcd.fillRect(301,85,15,98,panelColor);
            const uint32_t span=uint32_t(memoryMaxTop())-memoryFirst;
            const int thumb=span?std::max(9,int(98u*memoryWindow/(uint32_t(memoryLast)-memoryFirst+1))):98;
            int railY=85+(span?int((uint32_t(v.memAddr)-memoryFirst)*(98-thumb)/span):0);
            lcd.fillRoundRect(303,railY,11,thumb,2,green);
            lcd.fillRect(3,185,314,19,bg);
            snprintf(line,sizeof(line),tr("Vue %04X-%04X | %s","View %04X-%04X | %s"),v.memAddr,unsigned(std::min(uint32_t(v.memLast),uint32_t(v.memAddr)+55)),v.run?"STOP":tr("glisser","swipe"));
            if(memoryNotice[0])label(160,194,memoryNotice,1,yellow);
            else label(160,194,line,1,muted);
        }
        if(!live){button(3,207,76,30,tr("Clavier","Keypad"),panelColor);button(83,207,76,30,tr("Adresse","Address"));button(163,207,76,30,tr("Bloc -","Block -"));button(243,207,74,30,tr("Bloc +","Block +"));}
    } else if (page == LAB_DIS) {
        if (disDetail) {
            uint8_t raw[6];
            takeCPU();
            for (int i=0;i<6;++i) raw[i]=machine.hw.read(disSelected+i);
            giveCPU();
            auto decoded=studioDecode(disSelected,raw);
            snprintf(line,sizeof(line),"%04X  %s",disSelected,decoded.text);
            leftText(7,62,line,yellow);
            const auto *info=labInfo(raw);
            if(info){
                snprintf(line,sizeof(line),"Cycles: %s | Flags: %.24s",info->cycles,info->flags);
                leftText(7,82,line);
                char description[180];labInstructionExplanation(raw,description,sizeof(description));
                const char *pos=description;
                for(unsigned row=0;*pos && row<4;++row){
                    size_t n=std::min<size_t>(strlen(pos),49);
                    if(pos[n] && pos[n]!=' '){size_t cut=n;while(cut && pos[cut]!=' ')--cut;if(cut)n=cut;}
                    snprintf(line,sizeof(line),"%.*s",int(n),pos);
                    leftText(7,104+row*13,line,muted);
                    pos+=n;while(*pos==' ')++pos;
                }
            }
            button(3,165,101,28,"EDIT ASM");
            button(109,165,101,28,"BP");
            button(215,165,102,28,"DEBUG");
            button(3,207,314,30,disFromDebugger?tr("Retour au debogueur","Back to debugger"):tr("Retour desassemblage","Back to disassembly"));
            return;
        }
        leftText(5,57,"ADR",yellow);leftText(43,57,"OCTETS",yellow);leftText(121,57,"INSTRUCTION",yellow);
        unsigned offset=0;
        for(int r=0;r<9;++r) {
            uint16_t addr=labDisAddress+offset;
            disRows[r]=addr;
            instructionRow(3,70+r*14,314,addr,v.dis+offset,v,false);
            offset+=studioDecode(addr,v.dis+offset).length;
        }
        labDisNext=labDisAddress+offset;
        if(!live){button(3,207,60,30,tr("ACCUEIL","HOME"),panelColor);button(66,207,60,30,"ADR");button(129,207,60,30,"<PAGE");button(192,207,60,30,"PAGE>");button(255,207,62,30,"PC");}
    } else if (page == LAB_ASM) {
        if(asmNewPending){
            leftText(8,42,tr("Nouveau programme","New program"),yellow);
            leftText(8,78,tr("Remplacer le document en cours ?","Replace the current document?"));
            leftText(8,100,tr("Les modifications seront perdues.","Unsaved changes will be lost."),muted);
            button(4,156,154,48,tr("Annuler","Cancel"),blue);
            button(162,156,154,48,tr("Nouveau","New"),red);
            return;
        }
        if(quickOperand){
            leftText(8,53,"Nouvelle valeur HEX",yellow);
            label(160,75,operandDigits[0]?operandDigits:"----",2,white);
            for(int i=0;i<16;++i){char k[2]={"0123456789ABCDEF"[i],0};button(4+(i%4)*79,90+(i/4)*28,75,26,k,panelColor,2);}
            button(4,207,100,30,tr("Annuler","Cancel"));button(110,207,100,30,tr("Effacer","Delete"));button(216,207,100,30,tr("Valider","Apply"),green);return;
        }
        if(asmHelp){drawAsmHelp();return;}
        if (labSourceView) {
            if (labSourceFiles) {
                if(exampleBrowse){
                    if(workshopGroup<0){
                        leftText(8,28,tr("Choisir une famille ASM","Choose an ASM category"),yellow);
                        for(int i=0;i<6;++i)button(4+(i%2)*158,43+(i/2)*51,154,47,programCategoryTitle(i));
                        button(4,207,312,30,tr("Retour atelier","Back to editor"));return;
                    }
                    leftText(8,28,programCategoryTitle(workshopGroup),yellow);
                    for(int i=categoryStart[workshopGroup];i<categoryStart[workshopGroup+1];++i){
                        const int r=i-categoryStart[workshopGroup];
                        button(4,42+r*21,312,20,programTitle(i),unsigned(i)==exampleSelected?green:panelColor);
                    }
                    const bool confirm=examplePending==int(exampleSelected);
                    leftText(8,191,labMessage,confirm?yellow:muted);
                    button(4,207,154,30,confirm?tr("Annuler","Cancel"):tr("Categories","Categories"));
                    button(162,207,154,30,confirm?tr("Remplacer ASM","Replace ASM"):tr("Ouvrir ASM","Open ASM"),confirm?red:green);
                    return;
                }
                if(asmBrowse){
                    snprintf(line,sizeof(line),tr("Sources ASM : %u/%u | ouvrir pour editer","ASM sources: %u/%u | open to edit"),asmPathCount?asmPathSelected+1:0,asmPathCount);leftText(8,31,line,yellow);
                    for(unsigned r=0;r<6 && asmPathScroll+r<asmPathCount;++r){
                        unsigned i=asmPathScroll+r;const char *name=strrchr(asmPaths[i],'/');
                        lcd.fillRect(4,48+r*23,312,22,i==asmPathSelected?blue:panelColor);
                        leftText(8,50+r*23,name?name+1:asmPaths[i]);
                        const char *rel=asmPaths[i]+strlen("/SouthernCross/PROGRAMS/");
                        if(name && name>rel){char folder[54];snprintf(folder,sizeof(folder),"%.*s",int(name-rel),rel);leftText(8,60+r*23,folder,muted);}
                    }
                    if(!asmPathCount)leftText(8,65,sdOK?tr("Aucun ASM accessible","No accessible ASM files"):tr("Carte SD indisponible","SD card unavailable"),muted);
                    
                    leftText(8,188,labMessage,muted);
                    button(4,207,76,30,tr("Retour","Back"));button(83,207,76,30,"< Page");button(162,207,76,30,"Page >");button(241,207,75,30,tr("Ouvrir","Open"),asmPathCount?green:panelColor);return;
                }
                if(linkedSaveMode){
                    leftText(8,32,tr("Enregistrer le fichier ouvert","Save opened file"),yellow);
                    // Split the relative path into bounded lines, so nested paths are visible.
                    const char *relative=linkedSavePath[0]?linkedSavePath+sizeof("/SouthernCross/PROGRAMS"):"-";
                    for(unsigned i=0;i<4&&i*38<strlen(relative);++i){
                        snprintf(line,sizeof(line),"%.38s",relative+i*38);leftText(8,53+i*20,line);
                    }
                    leftText(8,139,tr("ASM seul - RAM inchangee","ASM only - RAM unchanged"),muted);
                    fitCaption(labMessage,48,line,sizeof(line));leftText(8,170,line,muted);
                    button(5,207,100,30,tr("Retour","Back"));button(110,207,205,30,tr("Confirmer","Confirm"),green);return;
                }
                leftText(8,32,tr("Enregistrer dans PROGRAMS","Save in PROGRAMS"),yellow);
                if(namingFile){
                    leftText(8,48,saveName);
                    const char *keys="ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_-";
                    for(int i=0;i<38;++i){char k[2]={keys[i],0};button(3+(i%10)*31,65+(i/10)*30,29,28,k);}
                    button(4,207,100,30,tr("Effacer","Delete"));button(110,207,100,30,tr("Vider","Clear"));button(215,207,100,30,"OK",green);return;
                }
                button(5,52,310,30,saveName);
                snprintf(line,sizeof(line),tr("ORG %04Xh | ASM toujours","ORG %04Xh | ASM always"),labAsmPC);leftText(8,89,line);
                button(5,110,150,35,saveBin?"[X] BIN":"[ ] BIN",saveBin?green:panelColor);
                button(165,110,150,35,saveHex?"[X] HEX":"[ ] HEX",saveHex?green:panelColor);
                leftText(8,151,tr("BIN : octets | HEX : adresses + controle","BIN: bytes | HEX: addresses + checksum"),muted);
                leftText(8,170,labMessage,muted);
                button(5,207,100,30,tr("Retour","Back"));button(110,207,205,30,confirmSave?tr("Confirmer","Confirm"):tr("Enregistrer","Save"),green);
                return;
            }
            if (labSourcePreview) {
                snprintf(line,sizeof(line),tr("OK : %u octets | entree %04Xh","OK : %u bytes | entry %04Xh"),labObject.length,labObject.address);
                leftText(8,35,line,green);
                if(labMessage[0]){fitCaption(labMessage,48,line,sizeof(line));leftText(8,54,line,yellow);}
                unsigned off=labObjectScroll;
                for(unsigned r=0;r<4 && off<labObject.length;++r){
                    uint8_t bytes[6]={};
                    memcpy(bytes,labObject.bytes+off,std::min(6u,unsigned(labObject.length-off)));
                    char mnemonic[64],hex[20]={};
                    unsigned n=labDisasm(bytes,labObject.address+off,mnemonic,sizeof(mnemonic));
                    if(!n || n>labObject.length-off || n>6) n=1;
                    for(unsigned j=0;j<n;++j) snprintf(hex+j*2,sizeof(hex)-j*2,"%02X",bytes[j]);
                    snprintf(line,sizeof(line),"%04X %-12s %.25s",labObject.address+off,hex,mnemonic);
                    leftText(8,72+r*19,line);off+=n;
                }
                button(4,151,154,40,tr("Retour source","Back to source"));button(162,151,154,40,tr("Page suivante","Next page"));
                button(4,195,154,42,tr("Charger + debug","Load + debug"),blue);button(162,195,154,42,tr("Charger + lancer","Load + run"),green);
                return;
            }
            if(labLineMenu){
                snprintf(line,sizeof(line),tr("Ligne %d selectionnee","Line %d selected"),labSelected+1);leftText(8,55,line,yellow);
                char *p=labSelected>=0?sourceLine(unsigned(labSelected)):nullptr;
                if(p){snprintf(line,sizeof(line),"%.*s",int(std::min(size_t(48),strcspn(p,"\n"))),p);leftText(8,73,line);}
                button(4,94,154,44,tr("Modifier","Edit"));button(162,94,154,44,tr("Inserer avant","Insert before"));
                button(4,142,154,44,labSourceDelete==labSelected?tr("Confirmer suppr.","Confirm delete"):tr("Supprimer","Delete"),red);
                button(162,142,154,44,tr("Valeur HEX","HEX value"),blue);
                button(4,192,312,44,tr("Retour au programme","Back to source"));return;
            }
            const unsigned count=asmLineCount();
            if(labSourceScroll>count)labSourceScroll=count;
            snprintf(line,sizeof(line),"ASM: %.34s",sourceName[0]?sourceName:tr("Sans nom","Untitled"));
            leftText(8,31,line,yellow);
            snprintf(line,sizeof(line),"ORG %04X",labAsmPC);button(249,26,67,18,line,panelColor);
            const unsigned activeLine=sourceEditorLine(loadedPCLine(v.pc,v.contextChanged));
            for(unsigned r=0;r<6;++r){
                unsigned index=labSourceScroll+r;
                if(index>count)break;
                const char *p=sourceLine(index);
                lcd.fillRect(4,45+r*20,312,19,index==count?blue:(activeLine==index+1?green:(int(index)==labSelected?blue:(r%2?altRow:panelColor))));
                snprintf(line,sizeof(line),"%03u",index+1);
                leftText(8,50+r*20,line,yellow);
                if(p){
                    snprintf(line,sizeof(line),"%.*s",int(std::min(size_t(39),strcspn(p,"\n"))),p);
                    leftText(40,50+r*20,line);
                }else leftText(40,50+r*20,tr("+ Saisir une instruction","+ Type an instruction"),white);
            }
            leftText(5,168,labMessage,muted);
            button(4,180,102,26,tr("< Page","< Page"),labSourceScroll?blue:panelColor);
            button(109,180,102,26,tr("Page >","Page >"),labSourceScroll+5<count?blue:panelColor);
            button(214,180,102,26,tr("Ligne...","Line..."),labSelected>=0&&sourceLine(unsigned(labSelected))?blue:panelColor);
            button(4,209,154,29,tr("Ajouter ligne","Add line"));
            button(162,209,154,29,tr("Assembler","Assemble"),count?green:panelColor);
            if(sourceEditorMapped()&&labSelected>=0)drawerRecord(-72,0,tr("Point arret ligne","Line breakpoint"),green);
            drawerRecord(-13,0,tr("Nouveau programme","New program"),blue);
            drawerRecord(-11,0,tr("Ouvrir programme","Open program"),blue);
            if(sourceSDPath[0]&&sourceDiskKnown&&!linkedSourceProtected(sourceSDPath))drawerRecord(-87,0,tr("Enregistrer fichier SD","Save SD file"),green);
            drawerRecord(-18,0,tr("Enregistrer sous","Save as"),blue);
            drawerRecord(-12,0,tr("Exemples de programmes","Program examples"),blue);
            drawerRecord(-10,0,tr("Origine code (ORG)","Code origin (ORG)"),blue);
            drawerRecord(-14,0,tr("Memoire RAM","RAM memory"),blue);
            drawerRecord(-15,0,tr("Desassemblage","Disassembly"),blue);
            drawerRecord(-16,0,tr("Registres","Registers"),blue);
            return;
        }
        snprintf(line,sizeof(line),"ORG %04Xh | %s %u",labAsmPC,tr("Ligne","Line"),unsigned(labSourceEditing>=0?labSourceEditing+1:labSourceInsert>=0?labSourceInsert+1:asmLineCount()+1));
        leftText(5,53,line,yellow);
        size_t n=strlen(labAsmLine);editCursor=std::min(editCursor,unsigned(n));
        if(editCursor<editOffset)editOffset=editCursor;
        if(editCursor>=editOffset+25)editOffset=editCursor-24;
        lcd.fillRect(4,67,312,22,panelColor);
        for(unsigned i=0;i<25&&editOffset+i<=n;++i){unsigned pos=editOffset+i;char c[2]={pos<n?labAsmLine[pos]:'_',0};int x=10+i*12;if(pos==editCursor)lcd.fillRect(x-6,67,12,22,yellow);label(x,78,c,2,pos==editCursor?bg:white);}
        button(4,29,55,22,"<");button(62,29,55,22,">");button(120,29,110,22,editReplace?tr("Remplacer","Replace"):tr("Inserer","Insert"));
        const char *modes[]={"Instr.","Reg.","Hex","A-X","Y-Z","Plus"};
        for(int i=0;i<6;++i)button(2+i*53,91,51,27,modes[i],i==labAsmMode?green:panelColor);
        for(int i=0;i<12;++i)button(3+(i%6)*53,121+(i/6)*28,50,26,labKeys[labAsmMode][labKeyPage*12+i],panelColor);
        button(4,178,76,28,labKeyPage?tr("Touches 1","Keys 1"):tr("Touches 2","Keys 2"));button(83,178,76,28,tr("Effacer","Delete"));button(162,178,76,28,tr("Espace","Space"));button(241,178,75,28,tr("Modeles","Templates"));
        button(4,209,76,29,tr("Annuler","Cancel"));button(83,209,76,29,tr("Inser/Rempl","Ins/Replace"));button(162,209,76,29,",");button(241,209,75,29,tr("Valider","Apply"),green);
    } else if (page == LAB_REG) {
        recordDebugChanges(v);
        for(int i=0;i<14;++i) {
            bool changed=(debugChangedRegs & (1u<<i))!=0;
            if(live&&lastLiveValid&&v.regs[i]==labLastRegs[i]&&changed==labRegisterMarked[i])continue;
            labRegisterMarked[i]=changed;
            int x=4+(i%2)*158,y=54+(i/2)*18;
            lcd.fillRect(x,y,154,17,(i/2)%2?altRow:bg);
            leftText(x+8,y+5,labRegNames[i],muted);
            snprintf(line,sizeof(line),i<12?"%04X":"%02X",v.regs[i]);
            leftText(x+91,y+5,line,changed?yellow:white);
        }
        memcpy(labLastRegs,v.regs,sizeof(labLastRegs));labDataValid=true;
        if(live)lcd.fillRect(0,181,320,27,bg);
        snprintf(line,sizeof(line),"IM %u IFF %u/%u HALT %u F=%02X",v.im,v.iff1,v.iff2,v.halted,v.f);label(160,188,line,1,yellow);
        static const char *flagNames[]={"S","Z","Y","H","X","PV","N","C"};
        for(int i=0;i<8;++i) {
            snprintf(line,sizeof(line),"%s%d",flagNames[i],!!(v.f&(128>>i)));
            button(3+i*39,196,37,13,line,(v.f&(128>>i))?green:panelColor);
        }
        if(!live){button(3,211,76,26,tr("ACCUEIL","HOME"),panelColor);button(83,211,76,26,v.run?"STOP":"RUN",v.run?red:green);button(163,211,76,26,"NMI");button(243,211,74,26,"INT FF");}
    } else {
        bool samePC=live&&lastLiveValid&&v.pc==lastLiveView.pc&&
            memcmp(v.dump,lastLiveView.dump,64)==0&&memcmp(v.bpList,lastLiveView.bpList,sizeof(v.bpList))==0;
        if(live){lcd.fillRect(0,51,320,28,bg);lcd.fillRect(0,150,320,55,bg);}
        if(v.contextSize)snprintf(line,sizeof(line),"%.22s %04X-%04Xh%s%s",v.context,v.contextEntry,unsigned(uint32_t(v.contextEntry)+v.contextSize-1),v.contextZero?" NOP":"",v.contextChanged?" *":v.contextOutside?" !":"");
        else snprintf(line,sizeof(line),"%.32s",v.context);
        leftText(5,55,line,yellow);
        snprintf(line,sizeof(line),"%s  PC %04X  SP %04X  %s",v.pc<0x2000?"ROM":v.pc<0x4000?"RAM":(v.scEnabled&2)&&((v.pc>=0x4000&&v.pc<0x6000)||v.pc>=0x8000)?"SC-MEM":tr("NON MAP","UNMAPPED"),v.pc,v.sp,v.run?"RUN":v.halted?"HALT":"STOP");
        if(workshopLoaded&&v.halted&&loadedProgram>=0)snprintf(line,sizeof(line),"PC %04X | HALT %02X/%02X %s",v.pc,v.result,v.expected,v.result==v.expected?"OK":tr("ECHEC","FAIL"));
        leftText(5,68,line,muted);
        if(debugSplit) lcd.fillRect(225,80,1,70,gridColor);
        
        unsigned offset=0;
        for(int i=0;i<5;++i) {
            debugRows[i]=v.pc+offset;
            auto d=studioDecode(debugRows[i],v.dump+offset);
            if(debugSplit){
                int y=80+i*14;bool bp=viewBreakpoint(v,debugRows[i]);
                if(!samePC){
                lcd.fillRect(3,y,221,14,i==0?green:i%2?altRow:bg);
                snprintf(line,sizeof(line),"%c%04X",bp?'*':i==0?'>':' ',debugRows[i]);leftText(5,y+3,line,bp?0xF9A5:white);if(bp)lcd.fillCircle(6,y+7,3,red);
                char code[13]="";for(int j=0;j<d.length&&j<4;++j)snprintf(code+j*2,3,"%02X",v.dump[offset+j]);
                if(d.length>4)code[7]='+';
                leftText(38,y+3,code,muted);snprintf(line,sizeof(line),"%.22s",d.text);leftText(88,y+3,line);
                }
                int k=i*3;
                const bool redrawRAM=!live || !lastLiveValid || v.memAddr!=lastLiveView.memAddr || memcmp(v.memory+k,lastLiveView.memory+k,3)!=0;
                if(redrawRAM){
                    lcd.fillRect(228,y,89,14,i%2?altRow:panelColor);
                    snprintf(line,sizeof(line),"%04X %02X %02X %02X",uint16_t(v.memAddr+k),v.memory[k],v.memory[k+1],v.memory[k+2]);
                    const bool changed=labDataValid&&labLastAddress==v.memAddr&&memcmp(labLastMemory+k,v.memory+k,3)!=0;
                    leftText(231,y+3,line,changed?yellow:white);
                }
            }else if(!samePC)instructionRow(3,80+i*14,314,debugRows[i],v.dump+offset,v,true);
            offset+=d.length;
        }
        memcpy(labLastMemory,v.memory,56);labLastAddress=v.memAddr;labDataValid=true;
        snprintf(line,sizeof(line),"RAM %04X: %02X %02X %02X %02X %02X %02X %02X %02X",v.memAddr,v.memory[0],v.memory[1],v.memory[2],v.memory[3],v.memory[4],v.memory[5],v.memory[6],v.memory[7]);
        recordDebugChanges(v);
        static const char *flags[]={"S","Z","Y","H","X","PV","N","C"};
        for(int i=0;i<8;++i){
            snprintf(line,sizeof(line),"%s:%d",flags[i],!!(v.f&(128>>i)));
            button(3+i*39,150,37,13,line,(v.f&(128>>i))?green:panelColor);
            if(debugChangedF&(128>>i))lcd.fillRect(3+i*39,150,37,2,yellow);
        }
        static constexpr const char *names[]={"AF","BC","DE","HL"};
        for(unsigned i=0;i<4;++i){
            snprintf(line,sizeof(line),"%s %04X",names[i],v.regs[i]);
            leftText(5+77*i,164,line,(debugChangedRegs&(1u<<i))?yellow:white);
        }
        unsigned bpCount=0;for(int bp:v.bpList)if(bp>=0)++bpCount;
        button(3,177,76,28,tr("? Aide","? Help"),blue);
        button(82,177,76,28,debugSplit?tr("Agrandir","Expand"):"RAM",blue);
        button(161,177,76,28,tr("Outils >","Tools >"),blue);
        snprintf(line,sizeof(line),tr("Arrets %u","Breaks %u"),bpCount);
        button(240,177,77,28,line,bpCount?red:blue);
        if(!live){
        button(3,207,60,30,tr("ACCUEIL","HOME"),panelColor);
        button(66,207,60,30,tr("Pas a pas","Step"),v.run?panelColor:blue);
        button(129,207,60,30,tr("Saut CALL","Over"),v.run?panelColor:blue);
        button(192,207,60,30,v.run?tr("Arreter","Stop"):tr("Executer","Run"),v.run?red:green);
        button(255,207,62,30,tr("Debut PC","Entry PC"));
        }

    }
    lastLiveView=v;lastLiveValid=true;
}
// Ignore unrelated peripheral counters when the CPU is stopped.
static bool labViewChanged(const View &v,const View &old){
    if(v.run!=old.run || v.pc!=old.pc || v.halted!=old.halted || v.memAddr!=old.memAddr)return true;
    if(page==LAB_REG)return memcmp(v.regs,old.regs,sizeof(v.regs)) || v.im!=old.im || v.iff1!=old.iff1 || v.iff2!=old.iff2;
    if(page==LAB_DUMP)return v.memFirst!=old.memFirst || v.memLast!=old.memLast || memcmp(v.memory,old.memory,sizeof(v.memory)) || memcmp(v.memoryRecent,old.memoryRecent,sizeof(v.memoryRecent));
    if(page==LAB_DIS)return memcmp(v.dis,old.dis,sizeof(v.dis)) || memcmp(v.bpList,old.bpList,sizeof(v.bpList));
    return memcmp(v.regs,old.regs,sizeof(v.regs)) || memcmp(v.dump,old.dump,sizeof(v.dump)) ||
        memcmp(v.memory,old.memory,sizeof(v.memory)) || memcmp(v.bpList,old.bpList,sizeof(v.bpList)) ||
        strcmp(v.context,old.context) || v.contextEntry!=old.contextEntry || v.contextSize!=old.contextSize ||
        v.contextChanged!=old.contextChanged || v.contextOutside!=old.contextOutside || v.result!=old.result || v.expected!=old.expected || v.scEnabled!=old.scEnabled;
}
static void drawLab(const View &v) {
    char labTitle[32];
    if(page==LAB_ASM)snprintf(labTitle,sizeof(labTitle),"ASM : %.24s",labSource[0]?(sourceName[0]?sourceName:tr("Sans nom","Untitled")):tr("Nouveau","New"));
    else snprintf(labTitle,sizeof(labTitle),"Z80 | ROM %s",romVersion);
    header(labTitle,v);
    if(page!=LAB_ASM) for(int i=0;i<6;++i)button(2+i*53,25,51,24,(english?(i==0?"MEM":i==1?"DISASM":i==4?"REG":labTabs[i]):labTabs[i]),page==labPages[i]?green:panelColor);
    drawLabBody(v);
}
static void handleLabTap(int x,int y) {
    if(page==LISTING&&flagHelp>=0){
        if(y>=156&&y<185){flagHelp=-1;go(LAB_REG);return;}
        if(y>=188&&y<207){flagHelp=-1;dirty=true;return;}
        // Quick STEP/OVER/RUN controls remain available through their normal handler.
        if(y<207)return;
        flagHelp=-1;
    }
    if (labEdit) {
        if(y>=108&&y<178&&x>=4&&x<316) {
            unsigned digit=(x-4)/39+((y-108)/35)*8;
            unsigned maxDigits=(labEdit==2||(labEdit==5&&labRegister>=12))?2:4;
            if(digit<16&&labDigits<maxDigits) {if(!labDigits)labValue=0;labValue=(labValue<<4)|digit;++labDigits;}
        } else if(y>=185&&y<233) {if(x<108)labEdit=0;else if(x<215)finishLabEdit();else {labDigits=0;labValue=0;}}
        dirty=true;return;
    }
    if(page==LISTING&&bpManager){
        if(y>=201){if(x<108){bpManager=bpClearPending=false;}else if(x<213){bpClearPending=false;beginLabEdit(8,machine.cpu.pc);}else if(bpClearPending){takeCPU();if(!running)clearBreakpoints();giveCPU();bpClearPending=false;}else bpClearPending=true;}
        else if(y>=86&&y<198){unsigned i=unsigned((y-86)/28)*2+(x>=160);takeCPU();if(!running&&i<8){int a=i?extraBreaks[i-1]:breakpoint;if(a>=0)toggleBreakpoint(uint16_t(a));}giveCPU();bpClearPending=false;}
        dirty=true;return;
    }
    if(page!=LAB_ASM&&y>=25&&y<49) {disDetail=false;lastBPAddress=-1;go(labPages[x/53>5?5:x/53]);return;}
    if(page==LAB_DUMP) {
        if(y>=52&&y<75){
            if(x>=241){takeCPU();toggleRun();giveCPU();}
            else if(x<120)beginLabEdit(9,memoryFirst);
            else beginLabEdit(10,memoryLast);
        } else if(y>=207) {
            if(x<80)go(KEYBOARD);else if(x<160)beginLabEdit(1,memoryAddress);
            else memoryMove(x<240?-int(memoryRows):int(memoryRows));
        } else if(y>=85&&y<183&&x>=301){memoryRail(y);}
        else if(y>=85&&y<183&&x>=5&&x<47){beginLabEdit(1,uint16_t(std::min(65535u,unsigned(memoryAddress)+unsigned((y-85)/14)*8)));}
        else if(y>=85&&y<183&&x>=51&&x<203) {
            const uint32_t address=uint32_t(memoryAddress)+((y-85)/14)*8+(x-51)/19;
            if(address>memoryLast || address>65535)return;
            uint16_t a=uint16_t(address);
            takeCPU();
            bool editable=!running && ((a>=0x2000 && a<0x4000) || machine.hw.science.writable(a));
            uint8_t b=machine.hw.read(a);giveCPU();
            if(editable){labEditAddress=a;beginLabEdit(2,b);}
            else {snprintf(memoryNotice,sizeof(memoryNotice),"%s",running?tr("Arreter CPU pour modifier","Stop CPU to edit"):tr("Adresse en lecture seule","Read-only address"));dirty=true;}
        }
    } else if(page==LAB_DIS) {
        if(disDetail){
            if(y>=207){if(disFromDebugger){go(LISTING);return;}disDetail=false;}
            else if(y>=165&&y<193){
                if(x<106){
                    if(disSelected>=0x2000&&disSelected<0x4000&&!running.load()){
                        uint8_t raw[6];takeCPU();
                        for(int i=0;i<6;++i)raw[i]=machine.hw.read(disSelected+i);
                        giveCPU();
                        auto d=studioDecode(disSelected,raw);
                        labAsmPC=disSelected;labAsmPreview=false;
                        snprintf(labAsmLine,sizeof(labAsmLine),"%s",d.text);editCursor=0;editOffset=0;editReplace=true;
                        labSourceView=false;labSourceEditing=labSourceInsert=-1;labStatus("Modifier puis Valider");disDetail=false;go(LAB_ASM);
                    }
                }else if(x<213){takeCPU();if(!running)toggleBreakpoint(disSelected);giveCPU();}
                else {disDetail=false;go(LISTING);}
            }
            dirty=true;return;
        }
        if(y>=70&&y<196){disSelected=disRows[(y-70)/14];disDetail=true;dirty=true;return;}
        if(y>=207) {
            int k=x/64;
            if(k==0)go(HOME);else if(k==1)beginLabEdit(3,labDisAddress);
            else if(k==2&&labHistoryCount)labDisAddress=labHistory[--labHistoryCount];
            else if(k==3) {if(labHistoryCount==32){memmove(labHistory,labHistory+1,31*sizeof(uint16_t));--labHistoryCount;}labHistory[labHistoryCount++]=labDisAddress;labDisAddress=labDisNext;}
            else if(k==4){takeCPU();labDisAddress=machine.cpu.pc;giveCPU();labHistoryCount=0;}
        }
    } else if(page==LAB_ASM) {
        if(asmNewPending){
            if(y>=156 && y<204){
                if(x>=162) newAsmDocument();
                else asmNewPending=false;
            }
            dirty=true;return;
        }
        if(quickOperand){
            if(y>=90&&y<202){unsigned i=(x/79)+((y-90)/28)*4;size_t n=strlen(operandDigits);if(i<16&&n<4){operandDigits[n]="0123456789ABCDEF"[i];operandDigits[n+1]=0;}}
            else if(y>=207){if(x<105){quickOperand=false;labAsmLine[0]=0;labSourceEditing=-1;labSourceView=true;}else if(x<215)operandDigits[0]=0;else if(operandDigits[0]){if(applyQuickOperand()){quickOperand=false;labStatus("Valeur modifiee");}else{quickOperand=false;labStatus("Erreur de ligne");}}}
            dirty=true;return;
        }
        if(asmHelp){
            if(y>=207){if(x<107){if(asmHelpPage) --asmHelpPage;}else if(x<214){if(asmHelpHasNext)++asmHelpPage;}else asmHelp=false;}
            else if(y>=75&&y<195){int k=(y-75)/20;if(asmHelpItems[k])chooseAsmTemplate(asmHelpItems[k]);}
            dirty=true;return;
        }
        if (labSourceView) {
            if (labSourceFiles) {
                if(exampleBrowse){
                    if(workshopGroup<0){
                        if(y>=207){examplePending=-1;exampleBrowse=false;labSourceFiles=false;}
                        else if(x>=4&&x<316&&y>=43&&y<196&&(y-43)%51<47){
                            workshopGroup=(y-43)/51*2+(x>=162);
                            exampleSelected=categoryStart[workshopGroup];
                            examplePending=-1;
                            labStatus("Choisir un exemple");
                        }
                    }else if(x>=4&&x<316&&y>=42&&y<189&&(y-42)%21<20){
                        unsigned i=categoryStart[workshopGroup]+(y-42)/21;
                        if(i<unsigned(categoryStart[workshopGroup+1])){
                            exampleSelected=i;
                            examplePending=-1;
                            labStatus("Exemple selectionne");
                        }
                    }else if(y>=207&&y<237){
                        if(x>=4&&x<158){
                            if(examplePending>=0){examplePending=-1;labStatus("Exemple selectionne");}
                            else{workshopGroup=-1;labStatus("Choisir un exemple");}
                        }else if(x>=162&&x<316){
                            if(examplePending!=int(exampleSelected)&&!canReplaceExampleSource()){
                                examplePending=int(exampleSelected);
                                labStatus("Source existante : remplacer ?");
                            }else if(openSelectedExample()){
                                labStatus("Exemple ouvert");
                            }else{
                                examplePending=-1;
                                labStatus("Echec ouverture : source conservee");
                            }
                        }
                    }
                    dirty=true;return;
                }
                if(asmBrowse){
                    if(y>=48&&y<186){unsigned i=asmPathScroll+(y-48)/23;if(i<asmPathCount){asmPathSelected=i;labStatus(tr("Fichier selectionne","File selected"));}}
                    else if(y>=207){if(x<80){asmBrowse=false;labSourceFiles=false;}else if(x<160){asmPathScroll=asmPathScroll>=6?asmPathScroll-6:0;asmPathSelected=asmPathScroll;labStatus(tr("Choisir un fichier ASM","Select an ASM file"));}else if(x<240){if(asmPathScroll+6<asmPathCount)asmPathScroll+=6;asmPathSelected=asmPathScroll;labStatus(tr("Choisir un fichier ASM","Select an ASM file"));}else if(asmPathCount){if(labSource[0]&&strcmp(labMessage,"Retoucher OUVRIR pour remplacer"))labStatus("Retoucher OUVRIR pour remplacer");else if(openWorkshopSource()){asmBrowse=false;labSourceFiles=false;labStatus("Source ouverte");}else labStatus(sourceImportError);}}
                    dirty=true;return;
                }
                if(linkedSaveMode){
                    if(y>=207){if(x<108){linkedSaveMode=false;labSourceFiles=false;}else if(strcmp(linkedSavePath,sourceSDPath)){labStatus(tr("Chemin change : annuler et recommencer","Path changed: cancel and retry"));}else if(saveLinkedWorkshopSource()){linkedSaveMode=false;labSourceFiles=false;}}
                    dirty=true;return;
                }
                if(namingFile){
                    if(y>=65&&y<185){int i=(y-65)/30*10+std::min(9,x/31);const char *keys="ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_-";size_t n=strlen(saveName);if(i<38&&n<28){saveName[n]=keys[i];saveName[n+1]=0;}}
                    else if(y>=207){size_t n=strlen(saveName);if(x<108){if(n)saveName[n-1]=0;}else if(x<213)saveName[0]=0;else namingFile=false;}
                }else if(y>=52&&y<82){namingFile=true;confirmSave=false;}
                else if(y>=110&&y<145){if(x<160)saveBin=!saveBin;else saveHex=!saveHex;confirmSave=false;}
                else if(y>=207){if(x<108){labSourceFiles=false;confirmSave=false;}else saveNamedProgram();}
                dirty=true; return;
            }
            if(labSourcePreview){
                if(y>=151 && y<191){
                    if(x<160)labSourcePreview=false;
                    else {for(unsigned r=0;r<4 && labObjectScroll<labObject.length;++r){uint8_t bytes[6]={};memcpy(bytes,labObject.bytes+labObjectScroll,std::min(6u,unsigned(labObject.length-labObjectScroll)));char t[64];unsigned n=labDisasm(bytes,labObject.address+labObjectScroll,t,sizeof(t));labObjectScroll+=n&&n<=6&&n<=labObject.length-labObjectScroll?n:1;}if(labObjectScroll>=labObject.length)labObjectScroll=0;}
                }else if(y>=195){
                    auto &source=sourceScratch;char msg[96];snprintf(source,sourceScratchCapacity,"ORG %04Xh\n%s",labAsmPC,labSource);
                    const auto *entry=trustedAsmEntry(source);
                    if(entry && (entry->category==10 || libraryStem(entry,"SRAM_FULL")) && strcmp(labMessage,tr("Confirmer : test ecrase donnees","Confirm: test overwrites data"))){labStatus(tr("Confirmer : test ecrase donnees","Confirm: test overwrites data"));return;}
                    if(!prepareCatalogProgram(entry,x>=160?240:80,220))return;
                    if(loadAsmSource(source,msg,sizeof(msg))){labSourcePreview=false;labSourceView=true;if(x>=160){if(!entry&&returnWorkspace(extensionDebugReturn))returnToExtension(true);else finishCatalogRun(entry);}}
                    // A failed load keeps the assembled preview and its actions.
                    labStatus(msg);
                }
                dirty=true;return;
            }
            if(labLineMenu){
                if(y>=94&&y<138){labAsmLine[0]=0;editCursor=editOffset=0;editReplace=false;labSourceInsert=-1;labSourceEditing=-1;labKeyPage=0;
                    if(x<160)selectSourceLine(unsigned(labSelected));else{labSourceInsert=labSelected;labSourceView=false;labAsmMode=0;}labLineMenu=false;labSourceDelete=-1;
                }else if(y>=142&&y<186){
                    if(x<160){if(labSourceDelete==labSelected){deleteSourceLine(unsigned(labSelected));labSelected=-1;labSourceDelete=-1;labSourceScroll=0;labLineMenu=false;labStatus("Ligne supprimee");}else labSourceDelete=labSelected;}
                    else{if(!beginQuickOperand())labStatus("Valeur finale HEX requise; Modifier");}
                }else if(y>=192){labLineMenu=false;labSourceDelete=-1;}
                dirty=true;return;
            }
            if(y>=26&&y<44){beginLabEdit(4,labAsmPC);}
            else if(y>=45&&y<165){
                unsigned index=labSourceScroll+(y-45)/20;
                if(sourceLine(index)){
                    labSelected=int(index);labSourceDelete=-1;
                    if(x<40)labLineMenu=true;
                    else if(selectSourceLine(index)){
                        editCursor=std::min(unsigned((x-40)/6),unsigned(strlen(labAsmLine)));
                        editReplace=false;
                    }else labStatus(tr("Ligne trop longue pour TFT","Line too long for TFT"));
                }else if(index==asmLineCount())beginAsmAppend();
            }
            else if(y>=180&&y<206){
                if(x<107)labSourceScroll=labSourceScroll>5?labSourceScroll-5:0;
                else if(x<213){const unsigned count=asmLineCount();if(labSourceScroll+5<count)labSourceScroll=std::min(labSourceScroll+5,count-5);}
                else if(labSelected>=0&&sourceLine(unsigned(labSelected))){labLineMenu=true;labSourceDelete=-1;}
            }
            else if(y>=209){if(x<160)beginAsmAppend();
                else if(labSource[0]){auto &source=sourceScratch;snprintf(source,sourceScratchCapacity,"ORG %04Xh\n%s",labAsmPC,labSource);if(labAssemble(source,labObject)&&labObject.address>=0x2000&&uint32_t(labObject.address)+labObject.length<=userRAMEnd()&&labObject.length){labSourcePreview=true;labObjectScroll=0;labStatus(tr("Assemblage OK","Assembly OK"));}else{char msg[64];if (labObject.errorLine>1 && sourceLine(labObject.errorLine-2)) {
                        labSelected=labObject.errorLine-2;
                        labSourceScroll=unsigned(labSelected);
                    }
                    if(labObject.ok)snprintf(msg,sizeof(msg),"%s",tr("Code hors RAM utilisateur de la ROM active","Code outside active ROM user RAM"));
                    else snprintf(msg,sizeof(msg),tr("Erreur ligne %u : %.35s","Error line %u : %.35s"),labObject.errorLine?labObject.errorLine-1:0,labObject.error);
                    labStatus(msg);}}}
            dirty=true;return;
        }
        if(y>=29&&y<51){if(x<60){if(editCursor)--editCursor;}else if(x<118)editCursor=std::min(editCursor+1,unsigned(strlen(labAsmLine)));else editReplace=!editReplace;}
        else if(y>=67&&y<89){editCursor=std::min(editOffset+unsigned(std::max(0,x-4)/12),unsigned(strlen(labAsmLine)));editReplace=true;}
        else if(y>=91&&y<118){labAsmMode=std::min(5,x/53);labKeyPage=0;}
        else if(y>=121&&y<177){int i=std::min(5,x/53)+((y-121)/28)*6;const char *key=labKeys[labAsmMode][labKeyPage*12+i];bool space=labAsmMode==0||(labAsmMode>=4&&strlen(key)>1);editPut(key);if(space){bool old=editReplace;editReplace=false;editPut(" ");editReplace=old;labAsmMode=1;labKeyPage=0;}}
        else if(y>=178&&y<207){if(x<80)labKeyPage=1-labKeyPage;else if(x<160)editErase();else if(x<240)editPut(" ");else prepareAsmHelp();}
        else if(y>=209){if(x<80){labAsmLine[0]=0;labSourceEditing=labSourceInsert=-1;labSourceView=true;labStatus(tr("Modification annulee","Edit cancelled"));}else if(x<160)editReplace=!editReplace;else if(x<240)editPut(",");else labStatus(appendAsmLine()?tr("Ligne validee","Line applied"):tr("Ligne vide ou source pleine","Empty line or source full"));}

    } else if(page==LAB_REG) {
        if(y>=211) {
            if(x<80)go(HOME);else {takeCPU();if(x<160)toggleRun();else if(x<240)z80_gen_nmi(&machine.cpu);else z80_gen_int(&machine.cpu,255);giveCPU();}
        } else if(y>=196&&y<210) {
            unsigned i=(x<3?0:(x-3)/39);
            takeCPU();
            if(!running&&i<8){mpf26::setFlags(machine.cpu,machine.flags()^(128>>i));loadedProgram=-1;}
            giveCPU();
        } else if(y>=54&&y<180) {
            unsigned k=((y-54)/18)*2+(x>=160);uint16_t r[mpf26::Count];
            takeCPU();bool stopped=!running;mpf26::capture(machine.cpu,r);giveCPU();
            if(stopped&&k<14){labRegister=k;beginLabEdit(5,r[k]);}
        }
    } else {
        if(y>=207) {
            int n=x<65?0:x<129?1:x<192?2:x<255?3:4;
            if(n==0){go(HOME);return;}
            if(n==2){stepOver();}
            else {
                takeCPU();
                if(n==1)debugStepLocked();
                if(n==3)toggleRun();
                // Rewind execution only; retain RAM, stack, registers and interrupt state.
                if(n==4 && debugSize && workshopLoaded){
                    if(running) toggleRun();
                    machine.cpu.pc=debugStart;
                    machine.cpu.halted=false;
                    temporaryBreak=-1;
                    breakSkip=false;
                }
                giveCPU();
            }
        } else if(y>=177&&y<205){
            if(x<80){uint16_t pc;takeCPU();if(running)toggleRun();pc=machine.cpu.pc;giveCPU();go(LAB_DIS);disSelected=pc;disDetail=disFromDebugger=true;}
            else if(x<160)debugSplit=!debugSplit;
            else if(x<240){go(ADV_DEBUG);return;}
            else {takeCPU();if(running)toggleRun();giveCPU();bpManager=true;bpClearPending=false;}
        } else if(y>=80&&y<150&&debugSplit&&x>=228){beginLabEdit(1,memoryAddress);}
        else if(y>=80&&y<150) {
            takeCPU();
            if(!running){
                uint16_t a=debugRows[(y-80)/14];
                uint32_t now=millis();
                if(lastBPAddress==a&&now-lastBPTime<=600){if(!toggleBreakpoint(a))labStatus("Limite : 8 points d arret");lastBPAddress=-1;}
                else {lastBPAddress=a;lastBPTime=now;}
            }
            giveCPU();
        } else if(y>=150&&y<163) {takeCPU();if(running)toggleRun();giveCPU();flagHelp=std::min(7,std::max(0,(x-3)/39));dirty=true;return;}
        else if(y>=164&&y<177){beginLabEdit(1,memoryAddress);}

    }
    dirty=true;
}

static bool asmSourceScreen(){return page==LAB_ASM && !asmNewPending && !labEdit && labSourceView && !labSourceFiles && !labSourcePreview && !labLineMenu && !quickOperand && !asmHelp;}
static void asmDrawerAction(int action){
    switch(action){
        case -10: beginLabEdit(4,labAsmPC); break;
        case -11: exampleBrowse=false;asmBrowse=false;labSourceFiles=false;asmFiles=true;hexFiles=false;notice[0]=0;go(FILES);break;
        case -87: if(sourceSDPath[0]&&sourceDiskKnown&&!linkedSourceProtected(sourceSDPath)){
            snprintf(linkedSavePath,sizeof(linkedSavePath),"%s",sourceSDPath);
            linkedSaveMode=true;exampleBrowse=asmBrowse=namingFile=false;labSourceFiles=true;confirmSave=false;labStatus(tr("Confirmer ecriture du fichier SD","Confirm writing SD file"));}break;
        case -18: linkedSaveMode=false;exampleBrowse=false;asmBrowse=false;labSourceFiles=true;namingFile=false;confirmSave=false;labStatus(sdOK?"Choisir nom et formats":"Carte SD indisponible");break;
        case -12: linkedSaveMode=false;exampleBrowse=true;asmBrowse=false;labSourceFiles=true;exampleScroll=exampleSelected=0;workshopGroup=-1;examplePending=-1;labStatus("Choisir un exemple");break;
        case -13:
            if(labSource[0] || labAsmLine[0]) asmNewPending=true;
            else newAsmDocument();
            break;
        case -14: go(LAB_DUMP); break;
        case -15: go(LAB_DIS); break;
        case -16: go(LAB_REG); break;
    }
    dirty=true;
}
