#pragma once
// Built-in examples available without an SD card.
struct WorkshopExample { Page page; const char *name; const char *source; bool dual; };
static const WorkshopExample workshopExamples[] = {
    {EXT_ALED, "RGB ARC EN CIEL", "XOR A\nOUT (43h),A\nLD HL,COLORS\nLD B,24\nSEND: LD A,(HL)\nOUT (42h),A\nINC HL\nDJNZ SEND\nLD A,01h\nOUT (43h),A\nHALT\nCOLORS: DB 0,255,0,128,255,0,255,255,0,255,0,0,255,0,255,0,0,255,0,255,255,255,255,255\n", false},
    {EXT_ALED, "RGB CHENILLARD", "DI\nLD SP,3F00h\nLD C,8\nFRAME: XOR A\nOUT (43h),A\nLD B,8\nPIXEL: LD A,B\nCP C\nLD A,0\nJR NZ,NOG\nLD A,C\nRLCA\nRLCA\nRLCA\nRLCA\nNOG: OUT (42h),A\nLD A,B\nCP C\nLD A,0\nJR NZ,NOR\nLD A,0FFh\nNOR: OUT (42h),A\nLD A,B\nCP C\nLD A,0\nJR NZ,NOB\nLD A,C\nRLCA\nRLCA\nRLCA\nNOB: OUT (42h),A\nDJNZ PIXEL\nLD A,01h\nOUT (43h),A\nCALL PAUSE\nDEC C\nJR NZ,FRAME\nLD C,8\nJR FRAME\nPAUSE: LD DE,0B000h\nWAITD: DEC DE\nLD A,D\nOR E\nJR NZ,WAITD\nRET\n", false},
    {EXT_ALED, "RGB LUMINOSITE", "DI\nLD SP,3F00h\nLD C,0\nFRAME: XOR A\nOUT (43h),A\nLD B,8\nPIXEL: XOR A\nOUT (42h),A\nLD A,C\nOUT (42h),A\nOUT (42h),A\nDJNZ PIXEL\nLD A,01h\nOUT (43h),A\nCALL PAUSE\nLD A,C\nADD A,10h\nLD C,A\nJR FRAME\nPAUSE: LD DE,0B000h\nWAITD: DEC DE\nLD A,D\nOR E\nJR NZ,WAITD\nRET\n", false},
    {EXT_ALED, "RGB CLAVIER 0-7", "DI\nWAITKEY: IN A,(86h)\nBIT 5,A\nJR Z,WAITKEY\nAND 07h\nLD C,A\nXOR A\nOUT (43h),A\nLD B,8\nPIXEL: BIT 1,C\nLD A,0\nJR Z,NOG\nLD A,0FFh\nNOG: OUT (42h),A\nBIT 0,C\nLD A,0\nJR Z,NOR\nLD A,0FFh\nNOR: OUT (42h),A\nBIT 2,C\nLD A,0\nJR Z,NOB\nLD A,0FFh\nNOB: OUT (42h),A\nDJNZ PIXEL\nLD A,01h\nOUT (43h),A\nRELEASE: IN A,(86h)\nBIT 5,A\nJR NZ,RELEASE\nJR WAITKEY\n", false},
    {EXT_LCD, "LCD BIENVENUE", "LD A,01h\nOUT (44h),A\nLD A,0Ch\nOUT (44h),A\nLD A,06h\nOUT (44h),A\nLD HL,LINE1\nLD B,16\nCALL PRINT\nLD A,0C0h\nOUT (44h),A\nLD HL,LINE2\nLD B,16\nCALL PRINT\nHALT\nPRINT: LD A,(HL)\nOUT (45h),A\nINC HL\nDJNZ PRINT\nRET\nLINE1: DB 83,79,85,84,72,69,82,78,32,67,82,79,83,83,32,32\nLINE2: DB 90,56,48,32,83,84,85,68,73,79,32,32,32,32,32,32\n", false},
    {EXT_LCD, "LCD TEXTE DEFILANT", "DI\nLD SP,3F00h\nLD A,01h\nOUT (44h),A\nLD A,0Ch\nOUT (44h),A\nLD A,06h\nOUT (44h),A\nLD C,0\nFRAME: LD A,80h\nOUT (44h),A\nLD HL,TEXT\nLD E,C\nLD D,0\nADD HL,DE\nLD B,16\nPRINT: LD A,(HL)\nOUT (45h),A\nINC HL\nDJNZ PRINT\nCALL PAUSE\nINC C\nLD A,C\nCP 16\nJR NZ,FRAME\nLD C,0\nJR FRAME\nPAUSE: LD DE,0B000h\nWAITD: DEC DE\nLD A,D\nOR E\nJR NZ,WAITD\nRET\nTEXT: DB 32,32,32,32,83,79,85,84,72,69,82,78,32,67,82,79,83,83,32,90,56,48,32,32,32,32,32,32,32,32,32\n", false},
    {EXT_LCD, "LCD COMPTEUR", "DI\nLD SP,3F00h\nLD A,01h\nOUT (44h),A\nLD A,0Ch\nOUT (44h),A\nLD A,06h\nOUT (44h),A\nLD C,0\nFRAME: LD A,80h\nOUT (44h),A\nLD A,C\nRRCA\nRRCA\nRRCA\nRRCA\nAND 0Fh\nADD A,30h\nOUT (45h),A\nLD A,C\nAND 0Fh\nADD A,30h\nOUT (45h),A\nCALL PAUSE\nLD A,C\nADD A,1\nDAA\nLD C,A\nJR FRAME\nPAUSE: LD DE,0B000h\nWAITD: DEC DE\nLD A,D\nOR E\nJR NZ,WAITD\nRET\n", false},
    {EXT_LCD, "LCD CLAVIER", "DI\nLD A,01h\nOUT (44h),A\nLD A,0Ch\nOUT (44h),A\nLD A,06h\nOUT (44h),A\nWAITKEY: IN A,(86h)\nBIT 5,A\nJR Z,WAITKEY\nAND 0Fh\nCP 10\nJR C,DIGIT\nADD A,7\nDIGIT: ADD A,30h\nLD C,A\nLD A,80h\nOUT (44h),A\nLD A,C\nOUT (45h),A\nRELEASE: IN A,(86h)\nBIT 5,A\nJR NZ,RELEASE\nJR WAITKEY\n", false},
    {EXT_LCD, "LCD PROGRESSION", "DI\nLD SP,3F00h\nLD A,01h\nOUT (44h),A\nLD A,0Ch\nOUT (44h),A\nLD A,06h\nOUT (44h),A\nLD C,16\nFRAME: LD A,80h\nOUT (44h),A\nLD B,16\nPIXEL: LD A,B\nCP C\nLD A,20h\nJR C,SPACE\nLD A,23h\nSPACE: OUT (45h),A\nDJNZ PIXEL\nCALL PAUSE\nDEC C\nJR NZ,FRAME\nLD C,16\nJR FRAME\nPAUSE: LD DE,0B000h\nWAITD: DEC DE\nLD A,D\nOR E\nJR NZ,WAITD\nRET\n", false},
    {EXT_LCD, "LCD HORLOGE 4MHZ", "DI\nLD SP,3F00h\nLD A,01h\nOUT (44h),A\nLD A,0Ch\nOUT (44h),A\nLD A,06h\nOUT (44h),A\nLD HL,2200h\nLD (HL),20h\nINC HL\nLD (HL),55h\nINC HL\nLD (HL),0\nFRAME: LD A,80h\nOUT (44h),A\nLD HL,2200h\nLD B,3\nSHOW: LD A,(HL)\nRRCA\nRRCA\nRRCA\nRRCA\nAND 0Fh\nADD A,30h\nOUT (45h),A\nLD A,(HL)\nAND 0Fh\nADD A,30h\nOUT (45h),A\nINC HL\nDEC B\nJR Z,TICK\nLD A,3Ah\nOUT (45h),A\nJR SHOW\nTICK: LD B,3\nDELAY: LD DE,0C800h\nWAITD: DEC DE\nLD A,D\nOR E\nJR NZ,WAITD\nDJNZ DELAY\nLD HL,2202h\nLD B,2\nNEXT: LD A,(HL)\nADD A,1\nDAA\nCP 60h\nJR C,SAVE\nLD (HL),0\nDEC HL\nDJNZ NEXT\nLD A,(HL)\nADD A,1\nDAA\nCP 24h\nJR C,SAVE\nXOR A\nSAVE: LD (HL),A\nJR FRAME\n", false},

    {EXT_ACIA, "SERIAL TX A", "LD A,095h\nOUT (080h),A\nLD A,041h\nOUT (081h),A\nWAITTX: IN A,(080h)\nBIT 1,A\nJR Z,WAITTX\nHALT\n", false},
    {EXT_ALED, "RGB RED", "XOR A\nOUT (043h),A\nOUT (042h),A\nLD A,0FFh\nOUT (042h),A\nXOR A\nOUT (042h),A\nLD A,01h\nOUT (043h),A\nHALT\n", false},
    {EXT_CART, "CART BANKS", "XOR A\nOUT (050h),A\nLD A,(6000h)\nLD (2180h),A\nLD A,01h\nOUT (050h),A\nLD A,(6000h)\nLD (2181h),A\nHALT\n", false},
    {EXT_BUS, "BUS TRACE", "LD A,0A5h\nLD (2180h),A\nOUT (087h),A\nHALT\n", false},
    {EXT_BACKUP, "RAM MARKER", "LD A,05Ah\nLD (2200h),A\nHALT\n", false},
    {EXT_APU, "APU1", "LD A,005h\nOUT (040h),A\nLD A,000h\nOUT (040h),A\nLD A,007h\nOUT (040h),A\nLD A,000h\nOUT (040h),A\nLD A,06Ch\nOUT (041h),A\nIN A,(40h)\nLD (2181h),A\nIN A,(40h)\nLD (2180h),A\nHALT\n", false},
    {EXT_APU, "APU2", "LD A,019h\nOUT (040h),A\nLD A,000h\nOUT (040h),A\nLD A,011h\nOUT (040h),A\nLD A,000h\nOUT (040h),A\nLD A,06Ch\nOUT (041h),A\nIN A,(40h)\nLD (2181h),A\nIN A,(40h)\nLD (2180h),A\nHALT\n", false},
    {EXT_APU, "APU3", "LD A,064h\nOUT (040h),A\nLD A,000h\nOUT (040h),A\nLD A,023h\nOUT (040h),A\nLD A,000h\nOUT (040h),A\nLD A,06Dh\nOUT (041h),A\nIN A,(40h)\nLD (2181h),A\nIN A,(40h)\nLD (2180h),A\nHALT\n", false},
    {EXT_APU, "APU4", "LD A,00Ch\nOUT (040h),A\nLD A,000h\nOUT (040h),A\nLD A,008h\nOUT (040h),A\nLD A,000h\nOUT (040h),A\nLD A,06Eh\nOUT (041h),A\nIN A,(40h)\nLD (2181h),A\nIN A,(40h)\nLD (2180h),A\nHALT\n", false},
    {EXT_APU, "APU5", "LD A,090h\nOUT (040h),A\nLD A,000h\nOUT (040h),A\nLD A,00Ch\nOUT (040h),A\nLD A,000h\nOUT (040h),A\nLD A,06Fh\nOUT (041h),A\nIN A,(40h)\nLD (2181h),A\nIN A,(40h)\nLD (2180h),A\nHALT\n", false},
    {EXT_RELAYS, "RELAY1", "LD A,001h\nOUT (081h),A\n\nHALT\n", false},
    {EXT_MATRIX, "MATRIX1", "LD A,001h\nOUT (080h),A\nLD A,080h\nOUT (082h),A\n\nHALT\n", false},
    {EXT_MATRIX, "DUAL1", "LD A,001h\nOUT (080h),A\nLD A,080h\nOUT (082h),A\nLD A,0FEh\nOUT (081h),A\nLD A,080h\nOUT (083h),A\n\nHALT\n", true},
    {EXT_RELAYS, "RELAY2", "LD A,080h\nOUT (081h),A\n\nHALT\n", false},
    {EXT_MATRIX, "MATRIX2", "LD A,080h\nOUT (080h),A\nLD A,080h\nOUT (082h),A\n\nHALT\n", false},
    {EXT_MATRIX, "DUAL2", "LD A,080h\nOUT (080h),A\nLD A,080h\nOUT (082h),A\nLD A,07Fh\nOUT (081h),A\nLD A,080h\nOUT (083h),A\n\nHALT\n", true},
    {EXT_RELAYS, "RELAY3", "LD A,055h\nOUT (081h),A\n\nHALT\n", false},
    {EXT_MATRIX, "MATRIX3", "LD A,055h\nOUT (080h),A\nLD A,080h\nOUT (082h),A\n\nHALT\n", false},
    {EXT_MATRIX, "DUAL3", "LD A,055h\nOUT (080h),A\nLD A,080h\nOUT (082h),A\nLD A,0AAh\nOUT (081h),A\nLD A,080h\nOUT (083h),A\n\nHALT\n", true},
    {EXT_RELAYS, "RELAY4", "LD A,0AAh\nOUT (081h),A\n\nHALT\n", false},
    {EXT_MATRIX, "MATRIX4", "LD A,0AAh\nOUT (080h),A\nLD A,080h\nOUT (082h),A\n\nHALT\n", false},
    {EXT_MATRIX, "DUAL4", "LD A,0AAh\nOUT (080h),A\nLD A,080h\nOUT (082h),A\nLD A,055h\nOUT (081h),A\nLD A,080h\nOUT (083h),A\n\nHALT\n", true},
    {EXT_RELAYS, "RELAY5", "LD A,0FFh\nOUT (081h),A\n\nHALT\n", false},
    {EXT_MATRIX, "MATRIX5", "LD A,0FFh\nOUT (080h),A\nLD A,080h\nOUT (082h),A\n\nHALT\n", false},
    {EXT_MATRIX, "DUAL5", "LD A,0FFh\nOUT (080h),A\nLD A,080h\nOUT (082h),A\nLD A,000h\nOUT (081h),A\nLD A,080h\nOUT (083h),A\n\nHALT\n", true},
    {EXT_RELAYS, "RELAY6", "LD A,000h\nOUT (081h),A\n\nHALT\n", false},
    {EXT_MATRIX, "MATRIX6", "LD A,000h\nOUT (080h),A\nLD A,080h\nOUT (082h),A\n\nHALT\n", false},
    {EXT_MATRIX, "DUAL6", "LD A,000h\nOUT (080h),A\nLD A,080h\nOUT (082h),A\nLD A,0FFh\nOUT (081h),A\nLD A,080h\nOUT (083h),A\n\nHALT\n", true},
    {EXT_RELAYS, "RELAY7", "LD A,00Fh\nOUT (081h),A\n\nHALT\n", false},
    {EXT_MATRIX, "MATRIX7", "LD A,00Fh\nOUT (080h),A\nLD A,080h\nOUT (082h),A\n\nHALT\n", false},
    {EXT_MATRIX, "DUAL7", "LD A,00Fh\nOUT (080h),A\nLD A,080h\nOUT (082h),A\nLD A,0F0h\nOUT (081h),A\nLD A,080h\nOUT (083h),A\n\nHALT\n", true},
    {EXT_RELAYS, "RELAY8", "LD A,0F0h\nOUT (081h),A\n\nHALT\n", false},
    {EXT_MATRIX, "MATRIX8", "LD A,0F0h\nOUT (080h),A\nLD A,080h\nOUT (082h),A\n\nHALT\n", false},
    {EXT_MATRIX, "DUAL8", "LD A,0F0h\nOUT (080h),A\nLD A,080h\nOUT (082h),A\nLD A,00Fh\nOUT (081h),A\nLD A,080h\nOUT (083h),A\n\nHALT\n", true},
    {EXT_MEM, "MEM1", "LD A,000h\nLD (4000h),A\nLD A,(4000h)\nLD (2180h),A\nHALT\n", false},
    {EXT_CPU, "CPU1", "LD A,000h\nADD A,01h\nLD (2180h),A\nHALT\n", false},
    {EXT_MEM, "MEM2", "LD A,001h\nLD (4000h),A\nLD A,(4000h)\nLD (2180h),A\nHALT\n", false},
    {EXT_CPU, "CPU2", "LD A,001h\nADD A,01h\nLD (2180h),A\nHALT\n", false},
    {EXT_MEM, "MEM3", "LD A,02Ah\nLD (4000h),A\nLD A,(4000h)\nLD (2180h),A\nHALT\n", false},
    {EXT_CPU, "CPU3", "LD A,02Ah\nADD A,01h\nLD (2180h),A\nHALT\n", false},
    {EXT_MEM, "MEM4", "LD A,055h\nLD (4000h),A\nLD A,(4000h)\nLD (2180h),A\nHALT\n", false},
    {EXT_CPU, "CPU4", "LD A,055h\nADD A,01h\nLD (2180h),A\nHALT\n", false},
    {EXT_MEM, "MEM5", "LD A,0AAh\nLD (4000h),A\nLD A,(4000h)\nLD (2180h),A\nHALT\n", false},
    {EXT_CPU, "CPU5", "LD A,0AAh\nADD A,01h\nLD (2180h),A\nHALT\n", false},
    {EXT_MEM, "MEM6", "LD A,0FFh\nLD (4000h),A\nLD A,(4000h)\nLD (2180h),A\nHALT\n", false},
    {EXT_CPU, "CPU6", "LD A,0FFh\nADD A,01h\nLD (2180h),A\nHALT\n", false},
    {EXT_LCD, "LCD1", "LD A,001h\nOUT (044h),A\nLD A,00Ch\nOUT (044h),A\nLD A,006h\nOUT (044h),A\nLD A,041h\nOUT (045h),A\n\nHALT\n", false},
    {EXT_LCD, "LCD2", "LD A,001h\nOUT (044h),A\nLD A,00Ch\nOUT (044h),A\nLD A,006h\nOUT (044h),A\nLD A,042h\nOUT (045h),A\n\nHALT\n", false},
    {EXT_LCD, "LCD3", "LD A,001h\nOUT (044h),A\nLD A,00Ch\nOUT (044h),A\nLD A,006h\nOUT (044h),A\nLD A,043h\nOUT (045h),A\n\nHALT\n", false},
    {EXT_LCD, "LCD4", "LD A,001h\nOUT (044h),A\nLD A,00Ch\nOUT (044h),A\nLD A,006h\nOUT (044h),A\nLD A,05Ah\nOUT (045h),A\n\nHALT\n", false},
    {EXT_LCD, "LCD5", "LD A,001h\nOUT (044h),A\nLD A,00Ch\nOUT (044h),A\nLD A,006h\nOUT (044h),A\nLD A,030h\nOUT (045h),A\n\nHALT\n", false},
    {EXT_LCD, "LCD6", "LD A,001h\nOUT (044h),A\nLD A,00Ch\nOUT (044h),A\nLD A,006h\nOUT (044h),A\nLD A,039h\nOUT (045h),A\n\nHALT\n", false},
    {EXT_LCD, "LCD7", "LD A,001h\nOUT (044h),A\nLD A,00Ch\nOUT (044h),A\nLD A,006h\nOUT (044h),A\nLD A,021h\nOUT (045h),A\n\nHALT\n", false},
};
static Page workshopReturn = EXT_HUB;
static unsigned workshopIndex = 0;
static char workshopNotice[80] = "Choisir un exemple";
static unsigned workshopCount(Page p) {
    unsigned n = 0;
    for (const auto &e : workshopExamples) if (e.page == p) ++n;
    return n;
}
static const WorkshopExample *workshopSelected() {
    unsigned n = workshopIndex;
    for (const auto &e : workshopExamples) {
        if (e.page == workshopReturn && n-- == 0) return &e;
    }
    return nullptr;
}
static int workshopEditArmed=-1;
static uint32_t workshopEditHash=0;
static void openHardwareWorkshop() {
    workshopEditArmed=-1;
    workshopReturn = page;
    workshopIndex = 0;
    go(EXT_WORKSHOP);
}
static const char *workshopPurpose(const WorkshopExample &e){
    if(strstr(e.name,"CHENILLARD"))return tr("Decaler une sortie; modifier la pause.","Shift an output; change the delay.");
    if(strstr(e.name,"HORLOGE"))return tr("Compter le temps; modifier heure/pause.","Count time; change time/delay.");
    if(strstr(e.name,"CLAVIER"))return tr("Lire une touche; tester le code IN.","Read a key; test the IN instruction.");
    if(strstr(e.name,"LUMINOSITE"))return tr("Varier les intensites; modifier le pas.","Vary intensity; change the increment.");
    if(strstr(e.name,"PROGRESSION"))return tr("Ajouter des caracteres; modifier la pause.","Add characters; change the delay.");
    if(strstr(e.name,"COMPTEUR"))return tr("Convertir les nombres; suivre les registres.","Convert numbers; follow the registers.");
    if(!strcmp(e.name,"RGB RED"))return tr("Envoyer trois octets pour une LED rouge.","Send three bytes for one red LED.");
    if(e.page==EXT_ALED)return tr("Envoyer 24 octets RGB puis valider la trame.","Send 24 RGB bytes, then commit the frame.");
    if(e.page==EXT_LCD)return tr("Ecrire commandes 44h et caracteres 45h.","Write commands 44h and characters 45h.");
    if(e.page==EXT_MATRIX)return tr("Tester les colonnes et lignes par OUT.","Test column and row outputs with OUT.");
    if(e.page==EXT_RELAYS)return tr("Observer les bits du port de sortie 81h.","Observe output port 81h bits.");
    if(e.page==EXT_ACIA)return tr("Envoyer A par ACIA; observer le terminal.","Send A via ACIA; observe the terminal.");
    if(e.page==EXT_CART)return tr("Changer de banque et comparer les octets.","Switch banks and compare bytes.");
    if(e.page==EXT_BUS)return tr("Observer les lectures et ecritures bus.","Observe bus reads and writes.");
    if(e.page==EXT_BACKUP)return tr("Ecrire un marqueur RAM et verifier retention.","Write a RAM marker and check retention.");
    if(e.page==EXT_APU)return tr("Envoyer des operandes; lire le resultat APU.","Send operands; read the APU result.");
    if(e.page==EXT_MEM)return tr("Tester une zone SRAM; observer le dump.","Test a SRAM area; inspect the dump.");
    if(e.page==EXT_CPU)return tr("Observer registres et instructions Z80.","Inspect Z80 registers and instructions.");
    return tr("Suivre le PC et les ports; modifier un operande.","Follow PC and ports; change an operand.");
}
static const char *workshopProfile(const WorkshopExample &e){
    if(e.page==EXT_MATRIX||e.page==EXT_RELAYS)return e.dual?tr("Classic Plus - deux matrices SC4","Classic Plus - dual SC4 matrices"):tr("Classic Plus - E/S historiques","Classic Plus - historical I/O");
    if(e.page==EXT_BACKUP)return tr("RAM utilisateur et sauvegarde si installee","User RAM and backup if installed");
    if(e.page==EXT_CPU)return tr("Z80 - RAM utilisateur","Z80 - user RAM");
    if(e.page==EXT_ACIA)return tr("Extended - ACIA historique, pas SCNEO","Extended - historical ACIA, not SCNEO");
    return tr("Extended - carte compatible installee","Extended - compatible card installed");
}
static const char *workshopTask(const WorkshopExample &e){
    if(e.page==EXT_RELAYS)return tr("Modifier le premier LD A puis comparer les huit sorties 81h.","Change the first LD A and compare the eight 81h outputs.");
    if(e.page==EXT_MATRIX)return tr("Modifier le premier motif LD A; observer la ligne selectionnee par 82h.","Change the first LD A pattern; observe the row selected by 82h.");
    if(e.page==EXT_APU)return tr("Modifier un operande; lire le resultat dans 2180h/2181h.","Change one operand; read the result at 2180h/2181h.");
    if(e.page==EXT_MEM)return tr("Modifier le premier octet; comparer 4000h et 2180h.","Change the first byte; compare 4000h and 2180h.");
    if(e.page==EXT_CPU)return tr("Modifier le premier LD A; verifier A et 2180h apres ADD.","Change the first LD A; check A and 2180h after ADD.");
    if(e.page==EXT_CART)return tr("Comparer les deux octets lus a 2180h/2181h; monter la cartouche avant.","Compare the bytes at 2180h/2181h; mount the cartridge first.");
    if(e.page==EXT_BUS)return tr("Modifier A5h et observer la trace des ecritures.","Change A5h and observe the write trace.");
    if(e.page==EXT_BACKUP)return tr("Modifier 5Ah et lire 2200h avant un test de sauvegarde.","Change 5Ah and read 2200h before a backup test.");
    if(e.page==EXT_ACIA)return tr("Remplacer 41h par 42h et observer le caractere transmis.","Replace 41h with 42h and observe the transmitted character.");
    if(strstr(e.name,"CLAVIER"))return tr("Presser une touche 0-7; observer IN et le resultat.","Press a key 0-7; observe IN and its result.");
    if(strstr(e.name,"HORLOGE"))return tr("Observer deux secondes; modifier l'heure initiale dans le source.","Observe two seconds; change the starting time in the source.");
    if(strstr(e.name,"CHENILLARD")||strstr(e.name,"LUMINOSITE")||strstr(e.name,"PROGRESSION")||strstr(e.name,"COMPTEUR")||strstr(e.name,"DEFILANT"))return tr("Modifier une constante de boucle; observer le resultat pas a pas.","Change a loop constant; observe the result step by step.");
    if(e.page==EXT_ALED)return tr("Modifier un octet de couleur puis observer la validation 43h.","Change one color byte, then observe commit on 43h.");
    return tr("Modifier un code ASCII envoye sur 45h; comparer l'affichage.","Change an ASCII code sent to 45h; compare the display.");
}
static void drawHardwareWorkshop(const View &v) {
    header("EXEMPLES EXTENSION", v);
    const auto *e = workshopSelected();
    if (!e) return;
    char line[64];
    snprintf(line, sizeof(line), "%s   %u/%u", e->name, workshopIndex+1, workshopCount(workshopReturn));
    leftText(8, 32, line, yellow);
    const char *start = e->source;
    for (int i=0; i<5 && *start; ++i) {
        const char *end = strchr(start, '\n');
        size_t len = end ? size_t(end-start) : strlen(start);
        snprintf(line, sizeof(line), "%.*s", int(len), start);
        leftText(8, 48+i*13, line, white);
        start += len + (end ? 1 : 0);
    }
    char purpose[54];fitCaption(workshopPurpose(*e),50,purpose,sizeof(purpose));leftText(8,119,purpose,muted);
    fitCaption(workshopProfile(*e),50,purpose,sizeof(purpose));leftText(8,132,purpose,muted);
    fitCaption(workshopNotice,50,purpose,sizeof(purpose));leftText(8,144,purpose,yellow);
    button(5, 159, 100, 40, "PRECEDENT");
    button(110, 159, 100, 40, "SUIVANT");
    button(215, 159, 100, 40, "EDITER", green);
    homeBar("RETOUR", "CHARGER", "TEST CARTE");
}
static bool workshopCompatible(const WorkshopExample &e) {
    const auto &h = machine.hw;
    if (e.page == EXT_MATRIX || e.page == EXT_RELAYS)
        return h.legacyIOEnabled && !h.aciaEnabled && h.dualMatrix == e.dual;
    if (e.page == EXT_ACIA) return h.aciaEnabled && !h.neoMode;
    if (e.page == EXT_ALED) return h.aciaEnabled && (h.science.enabled & 4);
    if (e.page == EXT_CART) return h.aciaEnabled && (h.advanced.enabled & 2) && h.advanced.cartMounted;
    if (e.page == EXT_BUS) return h.aciaEnabled && (h.advanced.enabled & 4);
    if (e.page == EXT_APU) return h.aciaEnabled && (h.science.enabled & 1);
    if (e.page == EXT_MEM) return h.aciaEnabled && (h.science.enabled & 2);
    if (e.page == EXT_LCD) return h.aciaEnabled && (h.science.enabled & 8);
    return true;
}
static void handleHardwareWorkshop(int x, int y) {
    const auto *e = workshopSelected();
    if (!e) return;
    if (y >= 207) {
        if (x < 80) go(HOME);
        else if (x < 160) go(workshopReturn);
        else if (x >= 240) openCardDiagnostic(workshopReturn);
        else {
            if(!smartEnsure(e->page,e->dual,200,222,e->page==EXT_ACIA))return;
            if(e->page==EXT_CART && !machine.hw.advanced.cartMounted){
                mountAdvancedMedia(false);
                if(!machine.hw.advanced.cartMounted){snprintf(workshopNotice,sizeof(workshopNotice),"%s",advNotice);return;}
            }
            takeCPU();
            bool ready = !running && workshopCompatible(*e);
            giveCPU();
            if (!ready) snprintf(workshopNotice, sizeof(workshopNotice), "STOP / installer le profil et la carte");
            else {
                auto text=makeScratch<char>(strlen(e->source)+32);
                if(!text){snprintf(workshopNotice,sizeof(workshopNotice),"RAM insuffisante");return;}
                char *source=text.get();
                snprintf(source, strlen(e->source)+32, "ORG 2100h\n%s", e->source);
                if(loadAsmSource(source, workshopNotice, sizeof(workshopNotice), e->name)){
                    demoPage=workshopReturn;demoGeneration=machineResetGeneration;
                    demoAddress=fileAddress;demoLength=fileLength;
                    snprintf(demoSource,sizeof(demoSource),"%s",e->source);
                    legacyLoadedCode=nullptr;legacyLoadedGeneration=machineResetGeneration;
                }
            }
        }
    } else if (y >= 159 && y < 199) {
        unsigned n = workshopCount(workshopReturn);
        if (x < 105) {workshopIndex = (workshopIndex+n-1)%n;workshopEditArmed=-1;workshopNotice[0]=0;}
        else if (x < 215) {workshopIndex = (workshopIndex+1)%n;workshopEditArmed=-1;workshopNotice[0]=0;}
        else if(labAsmLine[0])snprintf(workshopNotice,sizeof(workshopNotice),"Terminer ligne ASM / Finish ASM line");
        else if(labSource[0]&&(workshopEditArmed!=int(workshopIndex)||workshopEditHash!=sdHash(reinterpret_cast<const uint8_t*>(labSource),strlen(labSource)))){
            workshopEditArmed=workshopIndex;workshopEditHash=sdHash(reinterpret_cast<const uint8_t*>(labSource),strlen(labSource));snprintf(workshopNotice,sizeof(workshopNotice),"%s",tr("Sauver brouillon; confirmer EDITER","Save draft; confirm EDIT"));
        }
        else if (strlen(e->source) < labSourceCapacity) {
            workshopEditArmed=-1;sourceEditorRevision=0;sourceLibraryEntry=nullptr;
            strcpy(labSource, e->source);
            snprintf(sourceName,sizeof(sourceName),"%s",e->name);
            labAsmPC = 0x2100;
            labSourceView = true;
            labSourceScroll = 0;
            labSourcePreview = labSourceFiles = false;
            labSourceEditing = labSourceInsert = labSourceDelete = -1;
            go(LAB_ASM);
        }
    }
    dirty = true;
}

static Page ioReturn = EXT_HUB;
static int ioFilterPort=-1;
static uint8_t ioFilterMode=0;
static const int ioPorts[]={-1,0x40,0x41,0x42,0x43,0x44,0x45,0x48,0x4e,0x4f,0x50,0x80,0x81,0x82,0x83,0x86,0x87};
static unsigned ioPortIndex=0;
static void openLiveIO() {
    ioReturn=page;
    go(EXT_IO_LIVE);
}
static void drawLiveIORows(const View &v) {
    char line[64];
    lcd.fillRect(0,30,320,140,bg);
    snprintf(line,sizeof(line),"PC %04X | %.36s",v.pc,v.context);
    leftText(8,32,line,yellow);
    unsigned row=0;
    for(unsigned i=0;i<v.ioCount && row<7;++i) {
        const auto &e=v.ioEvents[i];
        if(ioFilterPort>=0 && uint8_t(e.address)!=ioFilterPort) continue;
        if(ioFilterMode && ioFilterMode!=(e.kind==AdvancedExtensions::PortRead?1:2)) continue;
        snprintf(line,sizeof(line),"%s  %02Xh   %02Xh",e.kind==AdvancedExtensions::PortRead?"IN ":"OUT",uint8_t(e.address),e.value);
        leftText(12,48+16*row++,line,white);
    }
}
static void drawLiveIO(const View &v) {
    header("TRACE I/O Z80",v);
    drawLiveIORows(v);
    char portLabel[24];
    if(ioFilterPort<0) strcpy(portLabel,"PORT: TOUS");
    else snprintf(portLabel,sizeof(portLabel),"PORT: %02X",ioFilterPort);
    button(3,174,103,30,portLabel);
    button(109,174,103,30,ioFilterMode==1?"IN":ioFilterMode==2?"OUT":"IN / OUT");
    takeCPU(); bool armed=machine.hw.ioBreakMode!=0; giveCPU();
    button(215,174,102,30,armed?"BP ACTIF":"ARMER BP",armed?green:panelColor);
    homeBar("RETOUR", "STEP", v.run?"STOP":"RUN");
}
static void handleLiveIO(int x,int y) {
    if(y>=174 && y<204) {
        if(x<107) { ioPortIndex=(ioPortIndex+1)%(sizeof(ioPorts)/sizeof(ioPorts[0])); ioFilterPort=ioPorts[ioPortIndex]; }
        else if(x<214) ioFilterMode=(ioFilterMode+1)%3;
        else {
            takeCPU();
            if(machine.hw.ioBreakMode) machine.hw.ioBreakMode=0;
            else if(ioFilterPort>=0) { machine.hw.ioBreakPort=ioFilterPort; machine.hw.ioBreakMode=ioFilterMode?ioFilterMode:3; }
            machine.hw.ioBreakHit=false;
            giveCPU();
        }
        dirty=true; return;
    }
    if(y<207) return;
    if(x<80) go(HOME);
    else if(x<160) go(ioReturn);
    else {
        takeCPU();
        if(x<240) {
            if(running) toggleRun();
            if(!machine.cpu.halted) machine.step();
        } else toggleRun();
        giveCPU();
        dirty=true;
    }
}
