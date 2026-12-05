#pragma once
#include "TerminalBuffer.h"
#include "SerialHex.h"
#include "Mandelbrot.h"

static TerminalBuffer terminal;
static void academyCapture(char c);
static bool serialPage() { return page == SERIAL_MONITOR || page == SERIAL_ACADEMY; }
static unsigned serialPhosphor = 0;
static unsigned terminalOffset = 0;
static bool serialKeyboard = true;
static bool serialFullscreen = false;
static bool serialOptions = false;
static unsigned serialFont = 1;
static void saveTerminalPrefs() {
    const uint8_t values[] = {uint8_t(serialKeyboard), uint8_t(serialFullscreen), uint8_t(serialFont), uint8_t(serialPhosphor)};
    Preferences prefs;
    if (prefs.begin("sc-terminal", false)) { prefs.putBytes("view", values, sizeof(values)); prefs.end(); }
}
static void loadTerminalPrefs() {
    uint8_t values[4]{};
    Preferences prefs;
    if (!prefs.begin("sc-terminal", true)) return;
    const size_t n = prefs.getBytes("view", values, sizeof(values));
    prefs.end();
    if (n != sizeof(values) || values[0] > 1 || values[1] > 1 || values[2] < 1 || values[2] > 3 || values[3] > 2) return;
    serialKeyboard = values[0]; serialFullscreen = values[1]; serialFont = values[2]; serialPhosphor = values[3];
}
static int serialColumns() { return 308 / (6 * serialFont); }
static int serialRowsFor(const char *line) {
    const int n = strlen(line), cols = serialColumns();
    return n ? (n + cols - 1) / cols : 1;
}
static int serialVisualRows() {
    int n = 0;
    for (int i = 0; i < terminal.size(); ++i) n += serialRowsFor(terminal.line(i));
    return n;
}
static void serialVisualLine(int offset, char *out) {
    *out = 0;
    for (int i = 0; i < terminal.size(); ++i) {
        const char *line = terminal.line(i);
        const int rows = serialRowsFor(line);
        if (offset < rows) {
            snprintf(out, TerminalBuffer::Cols + 1, "%.*s", serialColumns(), line + (rows - 1 - offset) * serialColumns());
            return;
        }
        offset -= rows;
    }
}
static bool saveTerminalLog() {
    if (!sdOK) return false;
    // Capture the complete bounded history, then publish only verified bytes.
    auto buffer=makeScratch<uint8_t>(TerminalBuffer::Rows*(TerminalBuffer::Cols+2));
    if(!buffer) return false;
    size_t used=0;
    for(int row=terminal.size()-1;row>=0;--row){
        const char *line=terminal.line(row);
        size_t length=strlen(line);
        memcpy(buffer.get()+used,line,length);used+=length;
        buffer.get()[used++]='\r';buffer.get()[used++]='\n';
    }
    char path[64];
    SD_MMC.mkdir("/SouthernCross");
    SD_MMC.mkdir("/SouthernCross/LOGS");
    for(unsigned i=1;i<=999;++i){
        snprintf(path,sizeof(path),"/SouthernCross/LOGS/TERM%03u.TXT",i);
        if(!newSDPathAvailable(path))continue;
        return saveNewVerifiedSD(path,buffer.get(),used);
    }
    return false;
}
static unsigned serialStartPhase = 0;
static uint64_t serialStartAt = 0;
static uint32_t serialGeneration = 0, serialDeadline = 0;
static bool serialReady = false, serialSession = false, serialBooting = false;
static bool serialRefreshPending = false;
static char serialManualCommand = 0;
static char serialNotice[54] = "Appuyer sur DEMARRER";
static const char serialExample[] = ":082100003E05C607321021C99B\n:00000001FF\n";
// Four rows of eight keys, shared by drawing and touch dispatch.
static unsigned serialKeyMode = 0;
static constexpr const char *serialModeNames[] = {"CMD", "ABC", "HEX", "SYM", "CTRL"};
static constexpr const char *serialKeyRows[][3] = {
    {"HDMGTXI ", "01234567", "89ABCDEF"},
    {"ABCDEFGH", "IJKLMNOP", "QRSTUVWX"},
    {"01234567", "89ABCDEF", ": +-.,/="},
    {"!\"#$%&'(", ")*+,-./:", ";<=>?@[\\"},
    {"ABCDEFGH", "IJKLMNOP", "QRSTUVWX"}
};
static const char *serialKeyLabel(unsigned row, unsigned col, char (&label)[8]) {
    if (row == 0) {
        if (col < 5) return serialModeNames[col];
        if (col == 5) return serialKeyMode == 4 ? "^Y" : serialKeyMode == 1 ? "Y" : serialKeyMode == 3 ? "]" : "SPACE";
        if (col == 6) return serialKeyMode == 4 ? "^Z" : serialKeyMode == 1 ? "Z" : serialKeyMode == 3 ? "_" : "BS";
        return "BS";
    }
    char c = serialKeyRows[serialKeyMode][row-1][col];
    if (c == ' ') return "SPACE";
    if (serialKeyMode == 4) { label[0]='^'; label[1]=c; label[2]=0; }
    else { label[0]=c; label[1]=0; }
    return label;
}
enum class SerialState { Idle, Boot, Paused, Ready, Busy, Halted, Unsupported };
static SerialState serialState = SerialState::Idle;

static void serialChanged() {
    serialRefreshPending = true;
    // Academy phase changes request their own full refresh; serial bytes only
    // invalidate the CRT area, avoiding full-screen flicker.
}
static void serialMessage(const char *message) {
    snprintf(serialNotice, sizeof(serialNotice), "%s", message);
    serialChanged();
}
static void resetSerialSession() {
    serialGeneration = machineResetGeneration;
    serialStartPhase = 0;
    serialReady = serialSession = serialBooting = false;
    terminal.clear();
    terminalOffset = 0;
    serialState = SerialState::Idle;
    serialManualCommand = 0;
    serialMessage("Appuyer sur DEMARRER");
}
static void cancelSerialBoot() {
    serialStartPhase = 0;
    serialReady = serialSession = serialBooting = false;
    serialState = SerialState::Idle;
    serialMessage("Demarrage annule : DEMARRER");
}

// A real Fn/Fn sequence goes through the 74C923, not a PC assignment.
static void startSerialMonitor() {
    takeCPU();
    const bool supported = machine.serial.enabled && (selectedROM == 5 || machine.hw.neoMode);
    if (!supported) {
        giveCPU();
        serialMessage("ROM 1.8 / SCNEO requise");
        return;
    }
    resetMachine();
    rate = 4000000;
    serialGeneration = machineResetGeneration;
    serialStartPhase = 1;
    serialStartAt = 8000000;
    serialDeadline = millis() + 30000;
    giveCPU();
    terminal.clear();
    terminalOffset = 0;
    serialReady = false;
    serialSession = serialBooting = true;
    serialState = SerialState::Boot;
    serialManualCommand = 0;
    serialMessage("RESET + Fn + Fn : patienter...");
}
static bool startMandelbrot() {
    takeCPU();
    const bool allowed=selectedROM==5 && machine.serial.enabled && !machine.hw.aciaEnabled && !guideActive;
    if(allowed){
        resetMachine();
        memcpy(machine.hw.ram+0x100,mandelbrotCode,sizeof(mandelbrotCode));
        machine.cpu.pc=0x2100;machine.cpu.sp=0x3F00;rate=4000000;
        serialGeneration=machineResetGeneration;
    }
    giveCPU();
    if(!allowed){serialMessage("Fractale : profil ORIGINAL ROM 1.8 requis");return false;}
    terminal.clear();terminalOffset=0;serialStartPhase=0;
    serialReady=serialBooting=false;serialSession=true;serialState=SerialState::Busy;serialManualCommand=0;
    serialKeyboard=false;serialFullscreen=true;serialOptions=false;serialFont=1;
    serialMessage("Fractale Z80 48x32 - calcul en cours");dirty=true;
    return true;
}
static void serialService() {
    char incoming[256];
    takeCPU();
    if (serialGeneration != machineResetGeneration) resetSerialSession();
    if (serialStartPhase && running && machine.hw.cycles >= serialStartAt) {
        const uint64_t now = machine.hw.cycles;
        switch (serialStartPhase) {
            case 1: case 3:
                machine.hw.press(16);
                serialStartAt = now + 800000;
                ++serialStartPhase;
                break;
            case 2:
                machine.hw.release();
                serialStartAt = now + 1200000;
                ++serialStartPhase;
                break;
            case 4:
                machine.hw.release();
                serialStartPhase = 0;
                break;
        }
    }
    if (serialBooting && running && int32_t(millis() - serialDeadline) >= 0) {
        machine.hw.release();
        cancelSerialBoot();
        serialMessage("Delai depasse : DEMARRER a nouveau");
    }
    const size_t n = machine.serial.read(incoming, sizeof(incoming));
    const bool supported = machine.serial.enabled;
    const bool run = running, halted = machine.cpu.halted;
    const bool waiting = machine.serial.waiting;
    const bool ready = supported && run && !halted && waiting && machine.serial.inputEmpty() && !serialStartPhase;
    giveCPU();
    bool exited = false;
    const int oldVisualRows = terminalOffset ? serialVisualRows() : 0;
    const uint32_t oldSequence = terminal.lineSequence;
    for (size_t i = 0; i < n; ++i) {
        terminal.add(uint8_t(incoming[i]));
        academyCapture(incoming[i]);
        if (strcmp(terminal.line(0), "Bye...") == 0) exited = true;
    }
    if (terminalOffset && n) {
        // Anchor history as new output arrives. At ring saturation the oldest rows expire.
        int added = serialVisualRows() - oldVisualRows;
        const uint32_t newLines = terminal.lineSequence - oldSequence;
        if (newLines > 0 && newLines <= n && added < int(newLines)) added = int(newLines);
        if (added > 0) terminalOffset += added;
    }
    if (waiting && !serialStartPhase && !exited) serialSession = true;
    if (exited) {
        serialSession = serialBooting = false;
        serialMessage("Moniteur quitte : DEMARRER pour revenir");
    }
    if (ready && serialBooting) {
        serialBooting = false;
        serialMessage("H : aide immediate, sans ENTREE");
    }
    SerialState next = !supported ? SerialState::Unsupported :
        halted ? SerialState::Halted :
        !run && serialSession ? SerialState::Paused :
        serialBooting ? SerialState::Boot :
        ready ? SerialState::Ready :
        serialSession ? SerialState::Busy : SerialState::Idle;
    if (next != serialState || ready != serialReady) {
        serialState = next;
        serialReady = ready;
        serialChanged();
    }
    if (n) {
        if (page == SERIAL_MONITOR && ready && terminal.prompt() && serialManualCommand) {
            const char completed = serialManualCommand;
            serialManualCommand = 0;
            serialMessage(completed == 'T' ? "T : latch pas-a-pas non emule" : "H aide | D lire | G executer");
        }
        serialChanged(); // Keep a manually selected history page until tapped again.
    }
}
static const char *serialActionLabel() {
    switch (serialState) {
        case SerialState::Paused: return "REPRENDRE";
        case SerialState::Boot: return "ATTENDRE";
        case SerialState::Ready: case SerialState::Busy: return "RESET";
        case SerialState::Unsupported: return "ROM";
        default: return "DEMARRER";
    }
}
static void serialAction() {
    serialService();
    if (serialState == SerialState::Paused) {
        takeCPU();
        if (!running && !machine.cpu.halted) toggleRun();
        serialDeadline = millis() + 30000;
        giveCPU();
        serialMessage("CPU repris sans RESET ni perte du PC");
        serialService();
    } else if (serialState == SerialState::Unsupported) {
        openHardwareSetup();
    } else if (serialState != SerialState::Boot) {
        startSerialMonitor();
    }
}
static bool sendSerial(const char *text, size_t n) {
    takeCPU();
    const char *reason = nullptr;
    if (!serialPage() || guideActive) reason = "Ouvrir le terminal";
    else if (!machine.serial.enabled) reason = "ROM 1.8 / SCNEO requise";
    else if (machine.cpu.halted) reason = "CPU HALT : DEMARRER (RESET)";
    else if (!running) reason = serialSession ? "CPU STOP : appuyer sur REPRENDRE" : "CPU STOP : appuyer sur DEMARRER";
    else if (serialBooting || serialStartPhase) reason = "Initialisation : attendre l'invite >";
    else if (!machine.serial.waiting || !machine.serial.inputEmpty()) reason = serialSession ? "Z80 occupe : attendre PRET" : "Appuyer sur DEMARRER";
    else if (!n || !machine.serial.enqueue(text, n)) reason = "Envoi refuse : taille ou file pleine";
    giveCPU();
    if (!reason) {
        serialReady = false;
        serialState = SerialState::Busy;
        terminalOffset = 0;
        serialMessage("Envoye au Z80");
        return true;
    }
    serialMessage(reason);
    return false;
}
static bool sendSerialHex(const char *text) {
    static char validated[SerialBridge::Capacity];
    size_t n;
    if (!serialReady || !terminal.prompt()) {
        serialMessage("HEX : attendre PRET et l'invite >");
        return false;
    }
    if (!scHexTransfer(text, validated, sizeof(validated), n)) {
        serialMessage("HEX invalide : somme / RAM / taille");
        return false;
    }
    return sendSerial(validated, n);
}
static const char *serialStateLabel() {
    switch (serialState) {
        case SerialState::Idle: return "NON DEMARRE";
        case SerialState::Boot: return "INITIALISATION";
        case SerialState::Paused: return "CPU STOP - REPRENDRE";
        case SerialState::Ready: return terminal.prompt() ? "PRET - INVITE >" : "PRET - SAISIE";
        case SerialState::Busy: return "Z80 OCCUPE";
        case SerialState::Halted: return "CPU HALT - DEMARRER";
        default: return "ROM NON COMPATIBLE";
    }
}
static uint16_t serialInk() {
    return serialPhosphor == 0 ? rgb(113,225,129) : serialPhosphor == 1 ? yellow : white;
}
static int serialTop() { return serialFullscreen && !serialKeyboard ? 25 : 49; }
// Shared geometry for drawing, partial refresh and touch dispatch.
// Hidden keyboard: CRT ends at 182, status/notice at 182..207,
// actions at 210..237. No region overlaps another.
static constexpr int serialFooterY = 210;
static constexpr int serialHistoryHiddenX = 240;
static int serialStatusY() { return serialKeyboard ? 94 : 182; }
static int serialHistoryX() { return serialKeyboard ? 258 : serialHistoryHiddenX; }
static int serialHistoryY() { return serialKeyboard ? 94 : 182; }
static int serialHistoryH() { return serialKeyboard ? 14 : 26; }
static bool serialHistoryHit(int x, int y) {
    return x >= serialHistoryX() && x < 317 &&
           y >= serialHistoryY() && y < serialHistoryY() + serialHistoryH();
}
static void serialHistoryAction();
static int serialPitch() { return 8 * serialFont + 2; }
static int serialVisible() { return (serialStatusY() - serialTop()) / serialPitch(); }
static void serialScroll(int delta) {
    int limit = serialVisualRows() - serialVisible();
    if (limit < 0) limit = 0;
    int offset = int(terminalOffset) + delta;
    terminalOffset = unsigned(offset < 0 ? 0 : offset > limit ? limit : offset);
    serialChanged();
}

static void serialHistoryAction() {
    if (terminalOffset) { terminalOffset=0; serialChanged(); }
    else serialScroll(serialVisible());
}

static void serialText(int x, int y, int w, int h, const char *text, uint16_t ink, uint16_t paper, int scale=1) {
    char fitted[54];
    if(w<5 || h<2 || scale<1) return;
    unsigned limit=unsigned((w-4)/(6*scale));
    if(limit>=sizeof(fitted))limit=sizeof(fitted)-1;
    size_t n=std::min<size_t>(strlen(text),limit);
    while(n && (static_cast<unsigned char>(text[n])&0xC0)==0x80)--n;
    memcpy(fitted,text,n);fitted[n]=0;
    lcd.setClipRect(x, y, w, h);
    lcd.fillRect(x, y, w, h, paper);
    lcd.setFont(&fonts::Font0);
    lcd.setTextSize(scale);
    lcd.setTextDatum(lgfx::textdatum_t::top_left);
    lcd.setTextColor(ink, paper);
    lcd.drawString(fitted, x + 2, y + 1);
    lcd.clearClipRect();
}
static char serialDrawnLines[21][TerminalBuffer::Cols+1]{};
static char serialDrawnState[54]{}, serialDrawnNotice[54]{}, serialDrawnAction[16]{};
static unsigned serialDrawnOffset = 0;
static void drawSerialLive(bool force) {
    const uint16_t ink = serialInk();
    const int rows = serialVisualRows();
    if (terminalOffset > unsigned(rows > serialVisible() ? rows - serialVisible() : 0)) terminalOffset = rows > serialVisible() ? rows - serialVisible() : 0;
    const int available = rows - int(terminalOffset);
    const int visible = available < serialVisible() ? available : serialVisible();
    for (int i = 0; i < serialVisible(); ++i) {
        char line[TerminalBuffer::Cols+1]{};
        if (i < visible) serialVisualLine(visible - 1 - i + terminalOffset, line);
        // A display-only prompt, never added to the serial log or sent to Z80.
        if (i == 0 && rows <= 1 && !line[0] && !terminalOffset && !serialReady) {
            const char *hint = serialState == SerialState::Unsupported ? "ROM NON COMPATIBLE" :
                serialState == SerialState::Boot ? "INITIALISATION" :
                serialState == SerialState::Paused ? "CPU STOP - REPRENDRE" :
                serialState == SerialState::Idle || serialState == SerialState::Halted ? "Appuyer sur DEMARRER" : "Z80 OCCUPE";
            snprintf(line, sizeof(line), "%.*s", serialColumns(), interfaceCaption(hint,english));
        }
        if (force || strcmp(serialDrawnLines[i], line)) {
            serialText(4, serialTop() + i * serialPitch(), 312, serialPitch(), line, ink, TFT_BLACK, serialFont);
            snprintf(serialDrawnLines[i], sizeof(serialDrawnLines[i]), "%s", line);
        }
    }
    const char *state = interfaceCaption(serialStateLabel(),english);
    if (force || strcmp(serialDrawnState, state)) {
        serialText(3, serialStatusY(), serialHistoryX()-6, 12, state, serialReady ? serialInk() : yellow, panelColor);
        snprintf(serialDrawnState, sizeof(serialDrawnState), "%s", state);
    }
    if (force || serialDrawnOffset != terminalOffset) {
        const bool savedHide=drawerHideFooter;drawerHideFooter=false;
        button(serialHistoryX(), serialHistoryY(), 317-serialHistoryX(), serialHistoryH(),
               terminalOffset ? tr("DIRECT","LIVE") : tr("HIST.","HISTORY"), panelColor);
        drawerHideFooter=savedHide;
        serialDrawnOffset = terminalOffset;
    }
    if (force || strcmp(serialDrawnNotice, serialNotice)) {
        serialText(3, serialKeyboard ? 108 : 195, 234, 12, interfaceCaption(serialNotice,english), white, bg);
        snprintf(serialDrawnNotice, sizeof(serialDrawnNotice), "%s", serialNotice);
    }
    const char *action = serialActionLabel();
    if (force || strcmp(serialDrawnAction, action)) {
        button(82, serialFooterY, 77, 28, action, serialState == SerialState::Ready || serialState == SerialState::Busy ? red : green);
        snprintf(serialDrawnAction, sizeof(serialDrawnAction), "%s", action);
    }
    serialRefreshPending = false;
}
static void drawSerialMonitor(const View &v) {
    if (serialOptions) {
        header("TERMINAL / OPTIONS", v);
        button(4,32,154,34,"TAILLE +",blue);
        button(162,32,154,34,"COULEUR",blue);
        button(4,74,154,34,"EFFACER ECRAN",panelColor);
        button(162,74,154,34,"SAUVER TXT",green);
        char info[54]; snprintf(info,sizeof(info),"Police x%u | %s",serialFont,serialPhosphor==0?"VERT":serialPhosphor==1?"AMBRE":"BLANC");
        serialText(4,120,312,14,info,white,bg);
        serialText(4,140,312,14,interfaceCaption(serialNotice,english),yellow,bg);
        button(4,162,154,36,"FRACTALE Z80",green);
        button(162,162,154,36,"HEX EXEMPLE",blue);
        button(4,207,312,30,"RETOUR TERMINAL",blue);
        return;
    }
    header(machine.hw.neoMode ? "SCNEO 1.0 / SCBUG" : v.acia ? "SCBUG 1.8 ACIA / OPT." : "SCBUG 1.8 / OPTIONS", v);
    if (!serialFullscreen || serialKeyboard) {
    button(3, 25, 76, 22, v.acia ? "ACIA" : "ORIGINAL", green);
    button(82, 25, 76, 22, "COMMANDES");
    button(161, 25, 76, 22, "EXERCICES");
    button(240, 25, 77, 22, "OUTILS");
    }
    lcd.fillRect(3, serialTop()-1, 314, serialStatusY()-serialTop()+1, TFT_BLACK);
    if (serialKeyboard) {
    button(240,108,77,12,"MASQUER",blue);
    for (unsigned row=0; row<4; ++row) {
        for (unsigned col=0; col<8; ++col) {
            char label[8]{};
            button(2+col*40, 120+row*22, 37, 21,
                   serialKeyLabel(row,col,label), row==0 && col==serialKeyMode ? green : panelColor);
        }
    }
    } else {
        button(3, 210, 76, 28, "ACCUEIL", panelColor);
        button(161, serialFooterY, 76, 28, "CLAVIER", blue);
        button(240, serialFooterY, 77, 28, serialFullscreen ? tr("REDUIRE","NORMAL") : "PLEIN ECRAN", panelColor);
        drawSerialLive(true);
        return;
    }
    button(3, 210, 76, 28, "ACCUEIL", panelColor);
    button(161, 210, 76, 28, "ESC", panelColor);
    button(240, 210, 77, 28, "ENTREE", blue);
    drawSerialLive(true);
}
static void updateSerialMonitor(const View &v, const View &previous) {
    lcd.startWrite();
    if (v.run != previous.run || v.halted != previous.halted) headerStatus(v);
    if (serialRefreshPending && !serialOptions) drawSerialLive(false);
    else if (serialOptions) serialRefreshPending=false;
    lcd.endWrite();
}
static void handleSerialCommandTap(int x, int y) {
    if (y >= 25 && y < 47) {
        if (x < 80) openHardwareSetup();
        else if (x < 160) go(SERIAL_REFERENCE);
        else if (x < 240) go(SERIAL_ACADEMY);
        else go(ADV_DEBUG);
    } else if (serialHistoryHit(x,y)) {
        serialHistoryAction();
    } else if (y >= 210) {
        if (x < 80) go(HOME);
        else if (x < 160) serialAction();
        else if (x < 240) {
            if (sendSerial("\033", 1)) serialMessage("ESC : retour si commande compatible");
        } else if (sendSerial("\r", 1)) {
            if (serialManualCommand == 'D') serialMessage("D : SPACE bloc suivant / ESC retour");
            else if (serialManualCommand == 'G') serialMessage("G : execution; RET revient au moniteur");
        }
    } else if (y >= 120 && y < 208 && x >= 0 && x < 320) {
        const unsigned row = (y-120)/22, col = x/40;
        if (row == 0 && col < 5) { serialKeyMode=col; dirty=true; return; }
        char c;
        if (row == 0) {
            if (col == 7) c='\b';
            else if (serialKeyMode == 1 || serialKeyMode == 4) c=col==5?'Y':'Z';
            else if (serialKeyMode == 3) c=col==5?']':'_';
            else c=col==5?' ':'\b';
        } else c=serialKeyRows[serialKeyMode][row-1][col];
        if (serialKeyMode == 4 && c >= 'A' && c <= 'Z') c &= 31;
        const bool atPrompt = terminal.prompt();
        if (sendSerial(&c,1) && atPrompt) {
            serialManualCommand=c;
            if (c=='I') serialMessage("I : attente des lignes Intel HEX");
            else if (c=='D' || c=='G') serialMessage("4 chiffres HEX, puis ENTREE");
            else if (c=='M') serialMessage("Adresse + octets HEX; ESC pour sortir");
        }
    }
}

static bool serialTextArea(int x, int y) {
    return !serialOptions && x >= 3 && x < 317 && y >= serialTop() && y < serialStatusY();
}
static void handleSerialTap(int x, int y) {
    if (serialOptions) {
        if (y >= 207) { serialOptions=false; dirty=true; }
        else if(y>=162 && y<198){if(x<160) startMandelbrot(); else if(sendSerialHex(serialExample)) serialOptions=false; dirty=true;}
        else if (y >= 32 && y < 66) {
            if (x < 160) { serialFont=serialFont%3+1; terminalOffset=0; }
            else serialPhosphor=(serialPhosphor+1)%3;
            saveTerminalPrefs(); dirty=true;
        } else if (y >= 74 && y < 108) {
            if (x < 160) { terminal.clearHistory(); terminalOffset=0; serialMessage("Historique efface; CPU inchange"); }
            else serialMessage(saveTerminalLog()?"Session sauvee : SD / LOGS":"Sauvegarde impossible : verifier SD");
            dirty=true;
        }
        return;
    }
    if (y < 24 && x < 220) { serialOptions=true; dirty=true; return; }
    if (serialKeyboard && y >= 108 && y < 120 && x >= 240) {
        serialKeyboard=false; saveTerminalPrefs(); dirty=true; return;
    }
    if (serialHistoryHit(x,y)) { serialHistoryAction(); return; }
    if (!serialKeyboard && y >= serialFooterY && y < 238) {
        if (x >= 3 && x < 79) go(HOME);
        else if (x >= 82 && x < 159) serialAction();
        else if (x >= 161 && x < 237) { serialKeyboard=true; saveTerminalPrefs(); dirty=true; }
        else if (x >= 240 && x < 317) { serialFullscreen=!serialFullscreen; saveTerminalPrefs(); dirty=true; }
        return;
    }
    if (serialTextArea(x,y)) { serialScroll(y < (serialTop()+serialStatusY())/2 ? serialVisible() : -serialVisible()); return; }
    if (serialKeyboard || (!serialFullscreen && y>=25 && y<47)) handleSerialCommandTap(x,y);
}
