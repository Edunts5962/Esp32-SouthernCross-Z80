#pragma once

// One independent virtual-machine test at a time; the active machine is not
// reset, reconfigured or used as scratch memory. Hardware status is separate.
static constexpr unsigned systemLogicCount = 9 + unsigned(CardTest::Count);
static constexpr unsigned systemMatrixCount=sizeof(matrixDemos)/sizeof(matrixDemos[0]);
static constexpr unsigned systemRelayCount=sizeof(relayDemos)/sizeof(relayDemos[0]);
static constexpr unsigned systemMemoryCount=sizeof(memoryDemos)/sizeof(memoryDemos[0]);
static constexpr unsigned systemTestCount=systemLogicCount+systemMatrixCount+systemRelayCount+1+systemMemoryCount;
static constexpr unsigned systemPages=(systemTestCount+6)/7;
static uint8_t systemRelaySeen=0;
static bool systemDemoVisible=false, systemMemoryBeforeOK=false;
struct SystemTestResult {
    uint8_t status = 0; // 0 pending, 1 pass, 2 fail, 3 unavailable
    unsigned passed = 0, checks = 0;
    const char *detail = "";
};
static SystemTestResult systemResults[systemTestCount];
static unsigned systemNext = 0, systemGroup = 0;
static int systemSelected = -1;
static bool systemTesting = false;
static bool systemHardwareView = false;
static uint8_t benchmarkStatus=0; // 0 pending, 1 active, 2 done, 3 unavailable, 4 cancelled
static uint32_t benchmarkCycles=0, benchmarkMicros=0, benchmarkHz=0;
static constexpr uint32_t benchmarkTarget=2000000;
static uint8_t systemHardware[4] = {}; // SD, PSRAM, touch targets, visual TFT
static uint8_t systemTouchMask = 0;
// Measures software timing only: start of FT5x06 poll to completion of TFT
// drawing. Physical finger-to-photon timing requires external equipment.
struct TouchTiming {
    uint32_t previousPoll=0, maxPollGap=0, started=0, maximum=0;
    uint64_t total=0;
    unsigned samples=0;
    bool active=false, havePoll=false, pending=false;
    void reset() { *this=TouchTiming{}; active=true; }
    void poll(uint32_t now) {
        if(!active)return;
        if(havePoll)maxPollGap=std::max(maxPollGap,uint32_t(now-previousPoll));
        previousPoll=now;havePoll=true;
    }
    void begin(uint32_t now) { if(active && !pending){started=now;pending=true;} }
    bool finish(uint32_t now) {
        if(!pending)return false;
        const uint32_t duration=now-started;
        total+=duration;maximum=std::max(maximum,duration);++samples;pending=false;
        return true;
    }
    void pause() { havePoll=false;pending=false; }
    uint32_t average() const { return samples?uint32_t(total/samples):0; }
};
static TouchTiming touchTiming;
static char systemReport[48] = "";
static uint8_t systemReportStatus = 0;
static constexpr unsigned systemMemoryBytes = 16384;
// Passive 30-minute session; samples valid uninterrupted RUN intervals only.
// All fields belong to the UI task. The CPU snapshot is taken under its mutex.
struct StabilityMonitor {
    uint8_t status=0; // 0 idle, 1 active, 2 complete, 3 stopped
    uint32_t started=0, elapsed=0, lastLoop=0, lastSample=0;
    uint32_t maxLoopGap=0, gaps100=0, gaps1000=0;
    uint32_t pollAt=0,pollGap=0,polls=0,contacts=0;
    uint32_t paintSamples=0,maxPaintUs=0;
    uint32_t memorySamples=0,minInternal=UINT32_MAX,minPsram=UINT32_MAX;
    uint32_t samples=0, minHz=0, maxHz=0, minPercent=UINT32_MAX, percentSamples=0;
    uint64_t sumHz=0, sumPercent=0;
    uint32_t lastEpoch=0, lastGeneration=0, lastTarget=0;
    uint64_t lastCycles=0;
    bool lastRun=false;
    uint32_t meanHz() const { return samples?uint32_t(sumHz/samples):0; }
    uint32_t meanPercent() const { return percentSamples?uint32_t(sumPercent/percentSamples):0; }
};
static StabilityMonitor stability;
static bool stabilityPaintPending=false;
static constexpr uint32_t stabilityDuration=30u*60u*1000u;
static void stabilityBaseline() {
    takeCPU();
    stability.lastCycles=machine.hw.cycles;
    stability.lastRun=running.load();
    stability.lastEpoch=clockEpoch;
    stability.lastGeneration=machineResetGeneration;
    stability.lastTarget=rate;
    giveCPU();
}
static void toggleStabilityMonitor() {
    if(stability.status==1) { stability.status=3; stability.elapsed=millis()-stability.started; }
    else {
        stability=StabilityMonitor{};
        stability.status=1;
        stability.started=stability.lastLoop=stability.lastSample=millis();
        stabilityBaseline();
    }
    dirty=true;
}
static void serviceStabilityMonitor() {
    if(stability.status!=1)return;
    const uint32_t now=millis(), gap=now-stability.lastLoop;
    stability.lastLoop=now;
    stability.elapsed=now-stability.started;
    stability.maxLoopGap=std::max(stability.maxLoopGap,gap);
    if(gap>=100)++stability.gaps100;
    if(gap>=1000)++stability.gaps1000;
    const uint32_t interval=now-stability.lastSample;
    if(interval>=1000) {
        ++stability.memorySamples;
#if defined(ARDUINO_ARCH_ESP32)
        stability.minInternal=std::min(stability.minInternal,uint32_t(heap_caps_get_free_size(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT)));
        stability.minPsram=std::min(stability.minPsram,uint32_t(heap_caps_get_free_size(MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT)));
#else
        // Host stubs cannot measure ESP32 memory. A zero value is not a hardware result.
        stability.minInternal=stability.minPsram=0;
#endif
        takeCPU();
        const uint64_t cycles=machine.hw.cycles;
        const uint32_t epoch=clockEpoch,generation=machineResetGeneration,target=rate;
        const bool run=running.load();
        giveCPU();
        if(run && stability.lastRun && epoch==stability.lastEpoch && generation==stability.lastGeneration && target==stability.lastTarget && cycles>=stability.lastCycles) {
            const uint32_t hz=uint32_t(std::min<uint64_t>(UINT32_MAX,(cycles-stability.lastCycles)*1000ULL/interval));
            if(!stability.samples || hz<stability.minHz)stability.minHz=hz;
            stability.maxHz=std::max(stability.maxHz,hz);
            ++stability.samples; stability.sumHz+=hz;
            if(target) {
                const uint32_t pct=uint32_t(uint64_t(hz)*100/target);
                stability.minPercent=std::min(stability.minPercent,pct);
                ++stability.percentSamples;stability.sumPercent+=pct;
            }
        }
        stability.lastCycles=cycles;stability.lastRun=run;stability.lastEpoch=epoch;
        stability.lastGeneration=generation;stability.lastTarget=target;stability.lastSample=now;
        if(page==SYSTEM_DIAGNOSTIC && systemHardwareView && !physicalTouchHeld && !drawerOpen && !drawerClosing && stability.elapsed/5000!=(stability.elapsed-interval)/5000)stabilityPaintPending=true;
    }
    if(stability.elapsed>=stabilityDuration){stability.status=2;if(page==SYSTEM_DIAGNOSTIC)dirty=true;}
}
static void stabilityTouchPoll(uint32_t now) {
    if(stability.status!=1)return;
    if(stability.polls)stability.pollGap=std::max(stability.pollGap,uint32_t(now-stability.pollAt));
    stability.pollAt=now;++stability.polls;
}
static const char *stabilityStatus() {
    switch(stability.status){case 1:return tr("En cours","Running");case 2:return tr("Termine","Completed");case 3:return tr("Arrete","Stopped");default:return tr("Inactif","Idle");}
}

// Two complementary patterns; private allocation only, never live Z80 RAM.
static bool systemMemoryPattern(uint8_t *memory, size_t length) {
    for (unsigned pass=0; pass<2; ++pass) {
        for (size_t i=0; i<length; ++i) memory[i]=uint8_t(i ^ (i>>8) ^ (pass?0xFF:0));
        for (size_t i=0; i<length; ++i)
            if (memory[i]!=uint8_t(i ^ (i>>8) ^ (pass?0xFF:0))) return false;
    }
    return true;
}
static void runSystemHardware() {
    if(systemTesting || benchmarkStatus==1) return;
    systemTouchMask=0;
    touchTiming.reset();
    systemHardware[2]=touchOK?0:3;
    systemHardware[3]=0;
    systemHardware[0]=sdOK?2:3;
    if(sdOK && !sdTransactionPending()) {
        SD_MMC.mkdir("/SouthernCross/LOGS");
        auto bytes=makeScratch<uint8_t>(1024);
        if(bytes) {
            for(unsigned i=0;i<1024;++i)bytes[i]=uint8_t(i ^ (i>>8));
            char path[80];
            for(unsigned i=0;i<1000;++i) {
                snprintf(path,sizeof(path),"/SouthernCross/LOGS/DIAGTEST%03u.TXT",i);
                if(!newSDPathAvailable(path))continue;
                const bool ok=writeVerifiedSD(path,bytes.get(),1024);
                const bool cleaned=!SD_MMC.exists(path)||SD_MMC.remove(path);
                systemHardware[0]=ok&&cleaned?1:2;
                break;
            }
        } else systemHardware[0]=3;
    } else systemHardware[0]=3;
#ifdef ARDUINO_ARCH_ESP32
    auto *memory=static_cast<uint8_t *>(heap_caps_malloc(systemMemoryBytes,MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT));
    systemHardware[1]=memory?(systemMemoryPattern(memory,systemMemoryBytes)?1:2):3;
    free(memory);
#else
    systemHardware[1]=3; // host RAM is not physical PSRAM
#endif
    systemHardwareView=true;
    dirty=true;
}
// Called ONLY for new contacts from the actual touch controller, never Web taps.
static bool systemPhysicalContact(int x,int y) {
    if(page!=SYSTEM_DIAGNOSTIC || !systemHardwareView || drawerOpen || drawerClosing) return false;
    for(unsigned i=0;i<4;++i) {
        const int tx=12+int(i%2)*236, ty=92+int(i/2)*28;
        if(x>=tx && x<tx+60 && y>=ty && y<ty+24 && systemHardware[2]!=3) {
            if(systemTouchMask&(1u<<i))return true;
            systemTouchMask|=uint8_t(1u<<i);
            if(systemTouchMask==15)systemHardware[2]=1;
            dirty=true;
            return true;
        }
    }
    if(y>=175 && y<190 && ((x>=8 && x<153)||(x>=167 && x<312))) {
        systemHardware[3]=x<153?1:2;
        dirty=true;
        return true;
    }
    return false;
}

static uint32_t systemDue = 0, systemRomCycles = 0;
static ScratchBuffer<uint8_t> systemStorage;
static Machine *systemMachine = nullptr;

static const char *systemTestName(unsigned i) {
    static const char *const names[] = {"Z80 / RAM / ROM", "ROM 1.21", "ROM 1.4", "ROM 1.5", "ROM 1.6", "ROM 1.7", "ROM 1.8", "1.8-ACIA", "SCNEO 1.0"};
    if(i<9)return names[i];
    if(i<systemLogicCount)return cardTestName(CardTest(i-9));
    i-=systemLogicCount;
    if(i<systemMatrixCount)return matrixDemos[i].name;
    i-=systemMatrixCount;
    if(i<systemRelayCount)return relayDemos[i].name;
    i-=systemRelayCount;
    if(i==0)return "SC4 : double matrix";
    return memDebugNames[i-1];
}
static void releaseSystemMachine() {
    if (systemMachine) systemMachine->~Machine();
    systemMachine = nullptr;
    systemStorage.reset();
}
static void cancelSystemDiagnostics() {
    releaseSystemMachine();
    systemTesting = false;
    if(benchmarkStatus==1)benchmarkStatus=4;
    systemRomCycles = 0;
}
static void startSystemDiagnostics() {
    cancelSystemDiagnostics();
    for (auto &r : systemResults) r = SystemTestResult{};
    systemNext = systemGroup = 0;
    systemSelected = -1;
    systemHardwareView = false;
    systemReportStatus = 0;
    systemTesting = true;
    systemDue = millis();
    dirty = true;
}
static void finishSystemTest(unsigned passed, unsigned checks, bool available, const char *detail = "") {
    auto &r = systemResults[systemNext];
    r = {uint8_t(!available ? 3 : passed == checks && checks ? 1 : 2), passed, checks, detail};
    ++systemNext;
    releaseSystemMachine();
    systemRomCycles = 0;
    if (systemNext == systemTestCount) systemTesting = false;
    dirty = true;
}
// Fixed instruction mix on a separate Machine; report CPU execution time only.
static void startSystemBenchmark() {
    if(systemTesting || benchmarkStatus==1)return;
    benchmarkCycles=benchmarkMicros=benchmarkHz=0;
    if(running){benchmarkStatus=3;dirty=true;return;}
    systemStorage=makeScratch<uint8_t>(sizeof(Machine));
    if(!systemStorage){benchmarkStatus=3;dirty=true;return;}
    systemMachine=new(systemStorage.get()) Machine;
    auto &m=*systemMachine;
    // INC A; LD (2200h),A; XOR B; JP 2100h. No HALT or external IO.
    const uint8_t code[]={0x3c,0x32,0x00,0x22,0xa8,0xc3,0x00,0x21};
    memcpy(m.hw.ram+0x100,code,sizeof(code));
    m.cpu.pc=0x2100;
    benchmarkStatus=1;systemHardwareView=true;dirty=true;
}
static void serviceSystemBenchmark() {
    if(benchmarkStatus!=1)return;
    if(running||page!=SYSTEM_DIAGNOSTIC||!systemHardwareView){releaseSystemMachine();benchmarkStatus=4;dirty=true;return;}
    if(drawerOpen||drawerClosing)return;
    const uint32_t start=micros();
    const uint32_t used=systemMachine->run(12000);
    benchmarkMicros+=uint32_t(micros()-start);
    const uint32_t previous=benchmarkCycles;
    benchmarkCycles+=used;
    if(previous/200000!=benchmarkCycles/200000)dirty=true;
    if(!used||benchmarkCycles>=benchmarkTarget){
        benchmarkHz=benchmarkMicros?uint32_t(uint64_t(benchmarkCycles)*1000000ULL/benchmarkMicros):0;
        benchmarkStatus=benchmarkHz?2:3;
        releaseSystemMachine();dirty=true;
    }
}
// Run actual catalog bytes on the target, with private RAM and input stimuli.
// This verifies the model, not physical extension PCBs or a visual observation.
static void serviceCatalogDiagnostic() {
    const unsigned i=systemNext-systemLogicCount;
    const unsigned relayBase=systemMatrixCount, dualIndex=relayBase+systemRelayCount;
    const bool matrix=i<relayBase, relay=i>=relayBase && i<dualIndex, dual=i==dualIndex;
    const unsigned memory=i>dualIndex?i-dualIndex-1:0;
    if(!systemMachine) {
        systemStorage=makeScratch<uint8_t>(sizeof(Machine));
        if(!systemStorage){finishSystemTest(0,0,false);return;}
        systemMachine=new(systemStorage.get()) Machine;
        auto &m=*systemMachine;auto &h=m.hw;
        h.dualMatrix=dual;
        h.legacyIOEnabled=matrix||relay||dual;
        if(i>dualIndex && memory!=1)h.science.enabled=ScientificExtensions::MEM;
        systemMemoryBeforeOK=false;
        const uint8_t *code=matrix?matrixDemos[i].code:relay?relayDemos[i-relayBase].code:dual?dualDemo:memoryDemos[memory].bytes;
        const size_t size=matrix?matrixDemos[i].length:relay?relayDemos[i-relayBase].length:dual?sizeof(dualDemo):memoryDemos[memory].size;
        memcpy(h.ram+0x100,code,size);m.cpu.pc=0x2100;m.cpu.sp=0x3f00;
        h.inputSwitches=0x93;
        if(relay && i==relayBase)h.press(15);
        systemRelaySeen=0;systemDemoVisible=false;
    }
    auto &m=*systemMachine;auto &h=m.hw;
    uint32_t used=0;
    while(used<12000 && !m.cpu.halted) {
        const uint32_t n=m.step();if(!n)break;used+=n;
    }
    systemRomCycles+=used;
    if(matrix && i==0 && systemRomCycles>=160000)h.press(15);
    if(matrix) {
        for(int r=0;r<8;++r)systemDemoVisible|=h.visibleRow(r)!=0;
        if(systemRomCycles>=180000 && systemDemoVisible && h.portWrites[0] && h.portWrites[2]){finishSystemTest(1,1,true);return;}
    } else if(relay) {
        const unsigned n=i-relayBase;
        if(n==4) {
            if(h.relays && !(h.relays&(h.relays-1)))systemRelaySeen|=h.relays;
            if(systemRelaySeen==255){finishSystemTest(8,8,true);return;}
        } else {
            const uint8_t expected[]={15,0x93,0x6c,0x26};
            if(h.portWrites[1] && h.relays==expected[n]){finishSystemTest(1,1,true);return;}
        }
    } else if(dual) {
        bool ok=true;
        for(unsigned r=0;r<8;++r)ok &= h.visibleRow(r)==(128>>r) && h.visibleRow2(r)==(1<<r);
        if(ok && h.portWrites[2] && h.portWrites[3] && !h.relays){finishSystemTest(1,1,true);return;}
    } else if(m.cpu.halted) {
        if(memory==1 && !h.science.enabled) {
            systemMemoryBeforeOK=h.read(0x2180)==0xFF && h.read(0x2181)==0xFF;
            h.science.enabled=ScientificExtensions::MEM;
            m.reset();m.cpu.pc=0x2100;m.cpu.sp=0x3f00;
            return;
        }
        bool ok=h.read(0x2180)==memExpected[memory][0] && h.read(0x2181)==memExpected[memory][1];
        if(memory==1)ok &= systemMemoryBeforeOK;
        if(memory==4)ok &= h.science.memWrites==40960 && h.science.memReads>=40960;
        finishSystemTest(ok?1:0,1,true,ok?"":"SRAM result");return;
    }
    const uint32_t limit=relay && i-relayBase==4?20000000u:i>dualIndex?12000000u:3400000u;
    if(!used || m.cpu.halted || systemRomCycles>=limit)finishSystemTest(0,1,true,"Demo timeout / result");
}
static void serviceSystemDiagnostics() {
    serviceSystemBenchmark();
    if (!systemTesting || page != SYSTEM_DIAGNOSTIC || drawerOpen || drawerClosing) return;
    if (int32_t(millis() - systemDue) < 0) return;
    systemDue = millis() + 2;
    if(systemNext>=systemLogicCount){serviceCatalogDiagnostic();return;}
    if (systemNext >= 9) {
        const auto report = runCardDiagnostic(CardTest(systemNext - 9));
        const char *detail = "";
        for (unsigned i=0;i<report.count;++i) if (!report.checks[i].passed) { detail=report.checks[i].name; break; }
        finishSystemTest(report.passed(), report.count, report.available, detail);
        return;
    }
    if (!systemMachine) {
        systemStorage = makeScratch<uint8_t>(sizeof(Machine));
        if (!systemStorage) { finishSystemTest(0, 0, false); return; }
        systemMachine = new(systemStorage.get()) Machine;
        auto &m = *systemMachine;
        const unsigned n = systemNext;
        m.hw.legacyIOEnabled = false;
        m.hw.aciaEnabled = n >= 7;
        m.hw.neoMode = n == 8;
        memcpy(m.hw.rom, n == 8 ? neoROM : flashMonitors[n == 0 ? 5 : n >= 7 ? 5 : n - 1], 8192);
        if (n == 7) patchAciaROM(m.hw.rom);
        m.reset();
    }
    auto &m = *systemMachine;
    if (systemNext == 0) {
        const uint8_t code[] = {0x3e,0x7f,0xc6,1,0x32,0x00,0x22,0x76};
        CardReport r;
        bool executed = testProgram(m,r,code,sizeof(code));
        unsigned passed = unsigned(executed && m.cpu.a == 0x80 && m.cpu.sf && m.cpu.pf);
        passed += m.hw.read(0x2200) == 0x80;
        // Sweep every byte of the private base RAM, never live RAM.
        bool memoryOK = true;
        for (unsigned a = 0x2000; a < 0x4000; ++a) m.hw.write(a,uint8_t(a ^ (a >> 8)));
        for (unsigned a = 0x2000; a < 0x4000; ++a) memoryOK &= m.hw.read(a) == uint8_t(a ^ (a >> 8));
        passed += memoryOK;
        uint8_t before = m.hw.read(0);
        m.hw.write(0,uint8_t(~before));
        passed += m.hw.read(0) == before;
        finishSystemTest(passed,4,true,passed==4?"":"CPU / RAM / ROM");
        return;
    }
    // Bound each ROM slice so touch and Web remain serviceable between slices.
    systemRomCycles += m.run(40000);
    if (systemRomCycles < 8000000) return;
    const uint8_t expected[] = {0x5b,0x3f,0x3f,0x3f};
    bool displayOK = true;
    for (unsigned d=0; d<4; ++d) displayOK &= (m.hw.visible(d)&0x7f) == expected[d];
    unsigned passed = unsigned(m.hw.reads>0 && m.hw.writes>0 && !m.cpu.halted);
    passed += displayOK;
    if (systemNext == 8) passed += m.cpu.interrupt_mode == 1;
    finishSystemTest(passed,systemNext == 8 ? 3 : 2,true, !displayOK?"LED 2000h":passed<(systemNext==8?3u:2u)?"CPU / IM1":"");
}
static const char *systemStatus(unsigned n) {
    switch(n) {
        case 1:return "OK";
        case 2:return tr("ECHEC","FAIL");
        case 3:return tr("INDISP.","UNAVAIL.");
        default:return "--";
    }
}
static bool exportSystemReport() {
    systemReportStatus=2;
    systemReport[0]=0;
    if(!sdOK || systemTesting || benchmarkStatus==1 || sdTransactionPending()) {dirty=true;return false;}
    auto buffer=makeScratch<char>(8192);
    if(!buffer){dirty=true;return false;}
    size_t pos=0;
    auto add=[&](const char *fmt,auto... args){
        if(pos>=8192)return;
        int n=snprintf(buffer.get()+pos,8192-pos,fmt,args...);
        if(n<0 || size_t(n)>=8192-pos)pos=8192;
        else pos+=size_t(n);
    };
    const View &v = captureUiView();
    add("Southern Cross Z80 %s\nLogic + catalog diagnostics: %u/%u completed\nROM: %s\nActive CPU: %lu kHz (not benchmark)\n",version,systemNext,systemTestCount,romVersion,(unsigned long)(v.hz/1000));
#ifdef ARDUINO_ARCH_ESP32
    add("Environment: ESP32 (virtual extension model, not physical extension PCB)\n");
#else
    add("Environment: simulated PC peripherals\n");
#endif
    add("Live CPU task: target Hz %lu; current Hz %lu; last running sample Hz %lu; sample target Hz %lu\n",(unsigned long)v.targetHz,(unsigned long)v.hz,(unsigned long)v.lastHz,(unsigned long)v.lastTargetHz);
    add("APU timing: %s; remaining logical BUSY cycles %lu; PCB addresses unverified\n",v.apuTimed?"ON":"OFF",(unsigned long)v.apuBusy);
    add("APU WAIT total: %lu; CF command errors: %lu; rejected cart banks: %lu\n",(unsigned long)v.apuWaitTotal,(unsigned long)v.cfAborts,(unsigned long)v.cartBankErrors);
    add("Audio: ready %d; enabled %d; queue drops %lu; skipped CPU cycles %lu; DMA errors %d; peak %d\n",mpfAudioReady.load(),mpfAudioOn.load(),(unsigned long)mpfAudioDrops.load(),(unsigned long)mpfAudioGapCycles.load(),mpfAudioErrors.load(),mpfAudioPeak.load());
    add("Task cores: Z80 %u; audio %u (UI / HTTP on Arduino loop)\n",unsigned(SC_Z80_CORE),unsigned(SC_AUDIO_CORE));
    add("UI CPU mutex since boot: samples %lu; mean us %lu; max us %lu; waits >= 2 ms %lu\n",(unsigned long)uiLockSamples,(unsigned long)(uiLockSamples?uiLockTotalUs/uiLockSamples:0),(unsigned long)uiLockMaxUs,(unsigned long)uiLockSlow);
    add("Adaptive slice T-states %lu; last window us %lu; busy us %lu; slices %lu; max execution slice us %lu\n",(unsigned long)v.sliceLimit,(unsigned long)v.windowWallUs,(unsigned long)v.windowBusyUs,(unsigned long)v.windowSlices,(unsigned long)v.sliceMaxUs);
    for(unsigned i=0;i<systemTestCount;++i) {
        const auto &r=systemResults[i];
        add("%02u %s: %s %u/%u %s\n",i+1,systemTestName(i),systemStatus(r.status),r.passed,r.checks,r.detail);
    }
    add("Hardware checks (0 pending, 1 pass, 2 fail, 3 unavailable)\nSD scratch write/read/delete: %u\nPSRAM private 16 KiB: %u\nPhysical touch targets: %u (mask %u/15)\nTFT visual USER confirmation: %u\nSD mounted: %u\nTouch controller detected: %u\n",systemHardware[0],systemHardware[1],systemHardware[2],systemTouchMask,systemHardware[3],sdOK,touchOK);
    add("Touch timing: software poll start to TFT draw end, NOT physical finger-to-photon\nSamples: %u; mean us: %lu; max us: %lu; max poll interval us: %lu\n",touchTiming.samples,(unsigned long)touchTiming.average(),(unsigned long)touchTiming.maximum,(unsigned long)touchTiming.maxPollGap);
    add("Isolated CPU benchmark (status 0 pending, 1 active, 2 done, 3 unavailable, 4 cancelled): %u\nBenchmark T-states: %lu; execution us: %lu; Hz: %lu\n",benchmarkStatus,(unsigned long)benchmarkCycles,(unsigned long)benchmarkMicros,(unsigned long)benchmarkHz);
    add("Stability observation: status %u (0 idle,1 active,2 complete,3 stopped); elapsed ms %lu\n",stability.status,(unsigned long)stability.elapsed);
    add("Uninterrupted RUN intervals: %lu; Hz min/mean/max %lu/%lu/%lu; target ratio samples %lu; mean %% %lu\n",(unsigned long)stability.samples,(unsigned long)stability.minHz,(unsigned long)stability.meanHz(),(unsigned long)stability.maxHz,(unsigned long)stability.percentSamples,(unsigned long)stability.meanPercent());
    add("UI loop max gap ms %lu; gaps >=100 ms %lu; >=1000 ms %lu; not a watchdog or proof of no hangs\n",(unsigned long)stability.maxLoopGap,(unsigned long)stability.gaps100,(unsigned long)stability.gaps1000);
    add("Observation UI refresh samples %lu; max refresh us %lu (includes snapshot)\n",(unsigned long)stability.paintSamples,(unsigned long)stability.maxPaintUs);
    add("Observation memory samples %lu; minimum free internal/PSRAM bytes %lu/%lu\n",(unsigned long)stability.memorySamples,(unsigned long)(stability.memorySamples?stability.minInternal:0),(unsigned long)(stability.memorySamples?stability.minPsram:0));
    add("Observation touch polls %lu; max poll interval us %lu; new contacts %lu (controller, not physical latency)\n",(unsigned long)stability.polls,(unsigned long)stability.pollGap,(unsigned long)stability.contacts);
    if(pos>=8192){dirty=true;return false;}
    SD_MMC.mkdir("/SouthernCross/LOGS");
    char path[80];
    for(unsigned i=0;i<1000;++i) {
        snprintf(path,sizeof(path),"/SouthernCross/LOGS/DIAG%03u.TXT",i);
        if(!newSDPathAvailable(path))continue;
        if(saveNewVerifiedSD(path,reinterpret_cast<const uint8_t *>(buffer.get()),pos)) {
            snprintf(systemReport,sizeof(systemReport),"DIAG%03u.TXT",i);
            systemReportStatus=1;
        }
        break;
    }
    dirty=true;
    return systemReportStatus==1;
}
static void drawTouchTimingLine() {
    char line[80];
    lcd.fillRect(4,77,312,12,bg);
    if(touchTiming.samples)snprintf(line,sizeof(line),"%u/4 UI %lu/%lu ms | poll %lu ms",touchTiming.samples,(unsigned long)(touchTiming.average()/1000),(unsigned long)(touchTiming.maximum/1000),(unsigned long)(touchTiming.maxPollGap/1000));
    else snprintf(line,sizeof(line),"%s: %s",tr("Tactile","Touch"),systemStatus(systemHardware[2]));
    leftText(5,78,line,systemHardware[2]==1?green:yellow);
}
static void drawStabilityStatus() {
    char line[64];
    lcd.fillRect(82,116,156,30,bg);
    snprintf(line,sizeof(line),"%s %lu:%02lu",stabilityStatus(),(unsigned long)(stability.elapsed/60000),(unsigned long)(stability.elapsed/1000%60));
    label(160,124,line,1,muted);
    if(stability.samples)snprintf(line,sizeof(line),"%lu kHz | %lu ms",(unsigned long)(stability.meanHz()/1000),(unsigned long)stability.maxLoopGap);
    else snprintf(line,sizeof(line),"-- kHz | %lu ms",(unsigned long)stability.maxLoopGap);
    label(160,137,line,1,white);
    stabilityPaintPending=false;
}
static void drawSystemHardware(const View &v) {
    header(tr("TESTS MATERIELS","HARDWARE CHECKS"),v);
    char line[64];
    snprintf(line,sizeof(line),"SD 1 Kio: %s | PSRAM 16 Kio: %s",systemStatus(systemHardware[0]),systemStatus(systemHardware[1]));
    leftText(5,30,line,white);
    button(5,44,106,16,benchmarkStatus==1?tr("ANNULER","CANCEL"):"BENCH CPU",panelColor);
    if(benchmarkStatus==2)snprintf(line,sizeof(line),"%lu kHz (isol.)",(unsigned long)(benchmarkHz/1000));
    else if(benchmarkStatus==1)snprintf(line,sizeof(line),"%lu%%",(unsigned long)(100ULL*benchmarkCycles/benchmarkTarget));
    else if(benchmarkStatus==3)snprintf(line,sizeof(line),"%s",tr("STOP requis / N/A","STOP required / N/A"));
    else if(benchmarkStatus==4)snprintf(line,sizeof(line),"%s",tr("Annule","Cancelled"));
    else snprintf(line,sizeof(line),"%s",tr("CPU STOP pour tester","Stop CPU to test"));
    leftText(119,47,line,benchmarkStatus==2?green:muted);
    leftText(5,62,tr("Tactile: toucher les 4 cibles","Touch: tap all four targets"),white);
    drawTouchTimingLine();
    for(unsigned i=0;i<4;++i){char n[3];snprintf(n,sizeof(n),"%u",i+1);button(12+236*(i%2),92+28*(i/2),60,24,n,(systemTouchMask&(1<<i))?green:panelColor);}
    button(82,92,156,24,stability.status==1?tr("Arreter suivi","Stop monitor"):tr("Suivi 30 min","30 min monitor"),stability.status==1?red:panelColor);
    drawStabilityStatus();
    const uint16_t colors[]={TFT_RED,TFT_GREEN,TFT_BLUE,TFT_WHITE,TFT_BLACK};
    for(unsigned i=0;i<5;++i)lcd.fillRect(10+60*i,148,60,14,colors[i]);
    leftText(5,164,tr("Couleurs correctes ? (sur TFT)","Correct colors? (on TFT)"),white);
    button(8,175,145,15,tr("OUI","YES"),systemHardware[3]==1?green:panelColor);
    button(167,175,145,15,tr("NON","NO"),systemHardware[3]==2?red:panelColor);
    button(5,190,310,16,tr("RETOUR TESTS LOGIQUES","BACK TO LOGIC TESTS"),panelColor);
    homeBar(tr("REGLAGES","SETTINGS"),tr("TESTER","TEST"),tr("EXPORT","EXPORT"));
}
static void drawSystemDiagnostics(const View &v) {
    if(systemHardwareView){drawSystemHardware(v);return;}
    header(tr("DIAGNOSTIC GENERAL","SYSTEM DIAGNOSTICS"),v);
    char line[80];
    unsigned ok=0, failed=0, unavailable=0;
    for(const auto &r:systemResults) {ok+=r.status==1;failed+=r.status==2;unavailable+=r.status==3;}
    snprintf(line,sizeof(line),"%u/%u | OK %u | %s %u | N/A %u",systemNext,systemTestCount,ok,tr("ECHEC","FAIL"),failed,unavailable);
    leftText(5,28,line,yellow);
    lcd.fillRect(5,42,310,5,panelColor);
    if(systemNext)lcd.fillRect(5,42,310*systemNext/systemTestCount,5,green);
    for(unsigned row=0;row<7;++row) {
        unsigned i=systemGroup*7+row;
        if(i>=systemTestCount)break;
        const auto &r=systemResults[i];
        snprintf(line,sizeof(line),"%02u %s",i+1,systemTestName(i));
        leftText(5,53+14*row,line,int(i)==systemSelected?yellow:white);
        snprintf(line,sizeof(line),"%s %u/%u",systemStatus(r.status),r.passed,r.checks);
        leftText(242,53+14*row,line,r.status==1?green:r.status==2?red:muted);
    }
    snprintf(line,sizeof(line),"SD: %s | Touch: %s | %s %lu kHz",sdOK?"OK":"--",touchOK?"I2C":"--",tr("CPU","CPU"),(unsigned long)(v.hz/1000));
    leftText(5,154,line,muted);
#ifdef ARDUINO_ARCH_ESP32
    snprintf(line,sizeof(line),"PSRAM %lu Kio %s",(unsigned long)(heap_caps_get_free_size(MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT)/1024),tr("libres","free"));
#else
    snprintf(line,sizeof(line),"PSRAM : %s",tr("simulation PC","PC simulation"));
#endif
    leftText(5,166,line,muted);
    if(systemTesting && systemNext<systemTestCount){snprintf(line,sizeof(line),"%s %02u: %s",tr("Test en cours","Running test"),systemNext+1,systemTestName(systemNext));leftText(5,178,line,yellow);}
    else if(systemSelected>=0 && systemResults[systemSelected].detail[0])leftText(5,178,systemResults[systemSelected].detail,yellow);
    else if(systemReportStatus==1)leftText(5,178,systemReport,green);
    else if(systemReportStatus==2)leftText(5,178,tr("Export SD impossible","SD export failed"),red);
    else if(v.lastHz){snprintf(line,sizeof(line),"%s %lu/%lu kHz | %lu us",tr("Dernier RUN","Last RUN"),(unsigned long)(v.lastHz/1000),(unsigned long)(v.lastTargetHz/1000),(unsigned long)v.sliceMaxUs);leftText(5,178,line,muted);}
    else leftText(5,178,tr("Toucher la page pour tests materiels","Tap page number for hardware tests"),muted);
    button(5,190,98,16,"<",panelColor);
    snprintf(line,sizeof(line),"%u/%u %s",systemGroup+1,systemPages,tr("MAT.","HW"));
    button(109,190,102,16,line,panelColor);
    button(217,190,98,16,">",panelColor);
    homeBar(tr("REGLAGES","SETTINGS"),systemTesting?tr("ARRETER","CANCEL"):tr("TESTER","TEST"),tr("EXPORT","EXPORT"));
}
static void handleSystemDiagnostics(int x,int y) {
    if (y>=207) {
        if(x<80)go(HOME);
        else if(x<160)go(SETTINGS);
        else if(x<240) { if(systemTesting){cancelSystemDiagnostics();dirty=true;}else if(systemHardwareView)runSystemHardware();else startSystemDiagnostics(); }
        else exportSystemReport();
    } else if(systemHardwareView) {
        if(y>=190 && y<207){if(benchmarkStatus==1)cancelSystemDiagnostics();systemHardwareView=false;touchTiming.pause();dirty=true;}
        else if(y>=44 && y<60 && x>=5 && x<111){if(benchmarkStatus==1)cancelSystemDiagnostics();else startSystemBenchmark();dirty=true;}
        else if(y>=92 && y<116 && x>=82 && x<238)toggleStabilityMonitor();
        // Manual checks require physical touch and are never handled here.
    } else if(y>=53 && y<151) {
        unsigned i=systemGroup*7+(y-53)/14;
        if(i<systemTestCount){systemSelected=int(i);dirty=true;}
    } else if(y>=190 && y<207) {
        if(x<105)systemGroup=(systemGroup+systemPages-1)%systemPages;
        else if(x>=217)systemGroup=(systemGroup+1)%systemPages;
        else if(!systemTesting)systemHardwareView=true;
        systemSelected=-1;dirty=true;
    }
}
