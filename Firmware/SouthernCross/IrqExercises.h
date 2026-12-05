#pragma once
struct IrqExercise {const char *name,*fr,*en,*taskFR,*taskEN,*source;uint8_t vector;uint16_t frequency;bool io,bug,neo;};
static const IrqExercise irqExercises[]={
    {"IRQ01_COUNTER.asm","Compteur INT","INT counter","Générer INT puis observer le chiffre et 3000h.","Generate INT, inspect digit and 3000h.",R"IRQ(; IRQ01_COUNTER
; SCM 1.8 | RAM 2000H | stack 3E00H
; Generate INT, inspect digit and 3000h.
ORG 2000H
DI
LD SP,3E00H
XOR A
LD (3000H),A
LD (3001H),A
LD HL,ISR
LD (3110H),HL
LD A,31H
LD I,A
IM 2
EI
LOOP:
    CALL DISPLAY
    JP LOOP
ISR:
    PUSH AF
    LD A,(3000H)
    INC A
    LD (3000H),A
    POP AF
    EI
    RETI
DISPLAY:
    PUSH AF
    PUSH HL
    LD A,(3000H)
    AND 0FH
    LD HL,TABLE
    ADD A,L
    LD L,A
    JR NC,SEGOK
    INC H
SEGOK:
    LD A,(HL)
    OUT (84H),A
    LD A,41H
    OUT (85H),A
    POP HL
    POP AF
    RET
TABLE:
    DEFB 3FH,06H,5BH,4FH,66H,6DH,7DH,07H,7FH,6FH,77H,7CH,39H,5EH,79H,71H
)IRQ",16,1,false,false,false},
    {"IRQ02_STACK.asm","Pile et retour","Stack and return","Après EI, arrêter puis INT et pas à pas. SP baisse de 2, puis PUSH AF de 2.","After EI stop, request INT and step. SP drops by 2, then PUSH AF by 2.",R"IRQ(; IRQ02_STACK
; SCM 1.8 | RAM 2000H | stack 3E00H
; After EI stop, request INT and step. SP drops by 2, then PUSH AF by 2.
ORG 2000H
DI
LD SP,3E00H
XOR A
LD (3000H),A
LD (3001H),A
LD HL,ISR
LD (3110H),HL
LD A,31H
LD I,A
IM 2
EI
LD A,12H
LOOP:
    NOP
    JP LOOP
ISR:
    PUSH AF
    LD A,01H
    OUT (81H),A
    POP AF
    EI
    RETI
)IRQ",16,1,true,false,false},
    {"IRQ03_HALT.asm","HALT et réveil","HALT and wake","RUN jusqu’à HALT, INT, puis observer le relais.","Run until HALT, request INT, watch relay.",R"IRQ(; IRQ03_HALT
; SCM 1.8 | RAM 2000H | stack 3E00H
; Run until HALT, request INT, watch relay.
ORG 2000H
DI
LD SP,3E00H
XOR A
LD (3000H),A
LD (3001H),A
LD HL,ISR
LD (3110H),HL
LD A,31H
LD I,A
IM 2
EI
LOOP:
    HALT
    JP LOOP
ISR:
    PUSH AF
    LD A,(3000H)
    INC A
    LD (3000H),A
    OUT (81H),A
    POP AF
    EI
    RETI
)IRQ",16,1,true,false,false},
    {"IRQ04_MASK.asm","DI / EI","DI / EI","INT reste en attente pendant DI; pas à pas jusqu’à EI.","INT stays pending during DI; step to EI.",R"IRQ(; IRQ04_MASK
; SCM 1.8 | RAM 2000H | stack 3E00H
; INT stays pending during DI; step to EI.
ORG 2000H
DI
LD SP,3E00H
XOR A
LD (3000H),A
LD (3001H),A
LD HL,ISR
LD (3110H),HL
LD A,31H
LD I,A
IM 2
EI
DI
NOP
NOP
EI
NOP
LOOP:
    CALL DISPLAY
    JP LOOP
ISR:
    PUSH AF
    LD A,(3000H)
    INC A
    LD (3000H),A
    POP AF
    EI
    RETI
DISPLAY:
    PUSH AF
    PUSH HL
    LD A,(3000H)
    AND 0FH
    LD HL,TABLE
    ADD A,L
    LD L,A
    JR NC,SEGOK
    INC H
SEGOK:
    LD A,(HL)
    OUT (84H),A
    LD A,41H
    OUT (85H),A
    POP HL
    POP AF
    RET
TABLE:
    DEFB 3FH,06H,5BH,4FH,66H,6DH,7DH,07H,7FH,6FH,77H,7CH,39H,5EH,79H,71H
)IRQ",16,1,false,false,false},
    {"IRQ05_NMI.asm","NMI malgré DI","NMI despite DI","INT est masquée, NMI incrémente le compteur.","INT is masked; NMI increments counter.",R"IRQ(; IRQ05_NMI
; SCM 1.8 | RAM 2000H | stack 3E00H
; INT is masked; NMI increments counter.
ORG 2000H
DI
LD SP,3E00H
XOR A
LD (3000H),A
LD (3001H),A
LD HL,ISR
LD (3F5DH),HL
LOOP:
    CALL DISPLAY
    JP LOOP
ISR:
    POP HL
    PUSH AF
    LD A,(3000H)
    INC A
    LD (3000H),A
    POP AF
    RETN
DISPLAY:
    PUSH AF
    PUSH HL
    LD A,(3000H)
    AND 0FH
    LD HL,TABLE
    ADD A,L
    LD L,A
    JR NC,SEGOK
    INC H
SEGOK:
    LD A,(HL)
    OUT (84H),A
    LD A,41H
    OUT (85H),A
    POP HL
    POP AF
    RET
TABLE:
    DEFB 3FH,06H,5BH,4FH,66H,6DH,7DH,07H,7FH,6FH,77H,7CH,39H,5EH,79H,71H
)IRQ",255,1,false,false,false},
    {"IRQ06_IM0.asm","IM 0 : RST 08/10","IM 0: RST 08/10","Choisir CF ou D7 : sorties 01h ou 02h.","Choose CF or D7: output 01h or 02h.",R"IRQ(; IRQ06_IM0
; SCM 1.8 | RAM 2000H | stack 3E00H
; Choose CF or D7: output 01h or 02h.
ORG 2000H
DI
LD SP,3E00H
XOR A
LD (3000H),A
LD (3001H),A
LD HL,HAND1
LD (3F51H),HL
LD HL,HAND2
LD (3F53H),HL
IM 0
EI
LOOP:
    JP LOOP
HAND1:
    POP HL
    PUSH AF
    LD A,01H
    OUT (81H),A
    POP AF
    EI
    RETI
HAND2:
    POP HL
    PUSH AF
    LD A,02H
    OUT (81H),A
    POP AF
    EI
    RETI
)IRQ",207,1,true,false,false},
    {"IRQ07_IM1.asm","IM 1 : vecteur ROM","IM 1: ROM vector","Observer 0038h puis le PUSH HL du moniteur et le retour.","Observe 0038h, monitor PUSH HL, then return.",R"IRQ(; IRQ07_IM1
; SCM 1.8 | RAM 2000H | stack 3E00H
; Observe 0038h, monitor PUSH HL, then return.
ORG 2000H
DI
LD SP,3E00H
XOR A
LD (3000H),A
LD (3001H),A
LD HL,ISR
LD (3F5BH),HL
IM 1
EI
LOOP:
    CALL DISPLAY
    JP LOOP
ISR:
    POP HL
    PUSH AF
    LD A,(3000H)
    INC A
    LD (3000H),A
    POP AF
    EI
    RETI
DISPLAY:
    PUSH AF
    PUSH HL
    LD A,(3000H)
    AND 0FH
    LD HL,TABLE
    ADD A,L
    LD L,A
    JR NC,SEGOK
    INC H
SEGOK:
    LD A,(HL)
    OUT (84H),A
    LD A,41H
    OUT (85H),A
    POP HL
    POP AF
    RET
TABLE:
    DEFB 3FH,06H,5BH,4FH,66H,6DH,7DH,07H,7FH,6FH,77H,7CH,39H,5EH,79H,71H
)IRQ",255,1,false,false,false},
    {"IRQ08_IM2.asm","IM 2 : trois vecteurs","IM 2: three vectors","Choisir 10h, 12h, 14h pour trois relais.","Choose 10h, 12h, 14h for three relays.",R"IRQ(; IRQ08_IM2
; SCM 1.8 | RAM 2000H | stack 3E00H
; Choose 10h, 12h, 14h for three relays.
ORG 2000H
DI
LD SP,3E00H
XOR A
LD (3000H),A
LD (3001H),A
LD HL,HAND1
LD (3110H),HL
LD HL,HAND2
LD (3112H),HL
LD HL,HAND3
LD (3114H),HL
LD A,31H
LD I,A
IM 2
EI
LOOP:
    JP LOOP
HAND1:
    PUSH AF
    LD A,01H
    OUT (81H),A
    POP AF
    EI
    RETI
HAND2:
    PUSH AF
    LD A,02H
    OUT (81H),A
    POP AF
    EI
    RETI
HAND3:
    PUSH AF
    LD A,04H
    OUT (81H),A
    POP AF
    EI
    RETI
)IRQ",16,1,true,false,false},
    {"IRQ09_CLOCK.asm","Horloge HH.MM.SS","Clock HH.MM.SS","AUTO 1 Hz : afficher 20.55.00 puis observer le temps avancer.","AUTO 1 Hz: display 20.55.00 then watch time advance.",R"IRQ(; IRQ09_CLOCK
; SCM 1.8 | RAM 2000H | stack 3E00H
; AUTO 1 Hz: display 20.55.00 then watch time advance.
ORG 2000H
RAM_START EQU 2000H
STACK_TOP EQU 3E00H
PORT_SEG EQU 84H
PORT_DIG EQU 85H
TIME_H EQU 2100H
TIME_M EQU 2101H
TIME_S EQU 2102H
DISP_BUF EQU 2110H
INIT_H EQU 20H
INIT_M EQU 55H
INIT_S EQU 00H
SCAN_COUNT EQU 100
DIGIT_WAIT EQU 245

START:
            DI
            LD SP,STACK_TOP
            LD A,40H
            OUT (PORT_DIG),A
            LD A,INIT_H
            LD (TIME_H),A
            LD A,INIT_M
            LD (TIME_M),A
            LD A,INIT_S
            LD (TIME_S),A

            LD HL,ISR
            LD (3110H),HL
            LD A,31H
            LD I,A
            IM 2
            EI
MAIN_LOOP:
            DI
            CALL FORMAT_CLOCK
            EI
            CALL SHOW_DIGITS
            JP MAIN_LOOP
ISR:
            PUSH AF
            CALL TICK_SECOND
            POP AF
            EI
            RETI

; Incrementation BCD, avec passage a minuit.
TICK_SECOND:
            LD A,(TIME_S)
            ADD A,01H
            DAA
            CP 60H
            JR C,SAVE_S
            XOR A
            LD (TIME_S),A
            LD A,(TIME_M)
            ADD A,01H
            DAA
            CP 60H
            JR C,SAVE_M
            XOR A
            LD (TIME_M),A
            LD A,(TIME_H)
            ADD A,01H
            DAA
            CP 24H
            JR C,SAVE_H
            XOR A
SAVE_H:
            LD (TIME_H),A
            RET
SAVE_M:
            LD (TIME_M),A
            RET
SAVE_S:
            LD (TIME_S),A
            RET

; Six chiffres decimaux, de gauche a droite.
FORMAT_CLOCK:
            LD HL,DISP_BUF
            LD A,(TIME_H)
            CALL SPLIT_BCD
            LD (HL),B
            INC HL
            LD (HL),C
            INC HL
            LD A,(TIME_M)
            CALL SPLIT_BCD
            LD (HL),B
            INC HL
            LD (HL),C
            INC HL
            LD A,(TIME_S)
            CALL SPLIT_BCD
            LD (HL),B
            INC HL
            LD (HL),C
            RET

SPLIT_BCD:
            PUSH AF
            AND 0FH
            LD C,A
            POP AF
            RRCA
            RRCA
            RRCA
            RRCA
            AND 0FH
            LD B,A
            RET

; Multiplexage: 20H,10H,08H,04H,02H,01H.
; Bit 6 du port 85H maintenu a 1 (sortie serie au repos).
; Points decimaux apres les heures et les minutes.
SHOW_DIGITS:
            PUSH AF
            PUSH BC
            PUSH DE
            PUSH HL
            LD HL,DISP_BUF
            LD E,20H
            LD B,06H
DIGIT_LOOP:
            LD A,40H
            OUT (PORT_DIG),A
            LD A,(HL)
            CALL GET_SEG_PATTERN
            LD D,A
            LD A,B
            CP 05H
            JR Z,ADD_POINT
            CP 03H
            JR Z,ADD_POINT
            LD A,D
            JR WRITE_SEG
ADD_POINT:
            LD A,D
            OR 80H
WRITE_SEG:
            OUT (PORT_SEG),A
            LD A,E
            OR 40H
            OUT (PORT_DIG),A
            CALL DIGIT_DELAY
            INC HL
            LD A,E
            RRCA
            LD E,A
            DJNZ DIGIT_LOOP
            LD A,40H
            OUT (PORT_DIG),A
            POP HL
            POP DE
            POP BC
            POP AF
            RET

GET_SEG_PATTERN:
            PUSH HL
            LD HL,SEG_TABLE
            ADD A,L
            LD L,A
            JR NC,SEG_NO_CARRY
            INC H
SEG_NO_CARRY:
            LD A,(HL)
            POP HL
            RET

DIGIT_DELAY:
            PUSH DE
            LD DE,DIGIT_WAIT
DD_LOOP:
            DEC DE
            LD A,D
            OR E
            JR NZ,DD_LOOP
            POP DE
            RET

SEG_TABLE:
            DEFB 3FH,06H,5BH,4FH,66H
            DEFB 6DH,7DH,07H,7FH,6FH
)IRQ",16,1,false,false,false},
    {"IRQ10_CHASER.asm","Chenillard SC4","SC4 chaser","AUTO 10 Hz; une INT décale le motif.","AUTO 10 Hz; each INT shifts the pattern.",R"IRQ(; IRQ10_CHASER
; SCM 1.8 | RAM 2000H | stack 3E00H
; AUTO 10 Hz; each INT shifts the pattern.
ORG 2000H
DI
LD SP,3E00H
XOR A
LD (3000H),A
LD (3001H),A
LD HL,ISR
LD (3110H),HL
LD A,31H
LD I,A
IM 2
EI
LD A,01H
LD (3000H),A
LOOP:
    LD A,(3000H)
    OUT (80H),A
    LD A,01H
    OUT (82H),A
    JP LOOP
ISR:
    PUSH AF
    LD A,(3000H)
    RLCA
    LD (3000H),A
    POP AF
    EI
    RETI
)IRQ",16,10,true,false,false},
    {"IRQ11_TRAFFIC.asm","Feux sur relais","Relay traffic lights","INT fait avancer rouge/vert/jaune sur R1/R2/R3.","INT advances red/green/yellow on R1/R2/R3.",R"IRQ(; IRQ11_TRAFFIC
; SCM 1.8 | RAM 2000H | stack 3E00H
; INT advances red/green/yellow on R1/R2/R3.
ORG 2000H
DI
LD SP,3E00H
XOR A
LD (3000H),A
LD (3001H),A
LD HL,ISR
LD (3110H),HL
LD A,31H
LD I,A
IM 2
EI
LD A,01H
LD (3000H),A
OUT (81H),A
LOOP:
    JP LOOP
ISR:
    PUSH AF
    LD A,(3000H)
    RLCA
    CP 08H
    JR C,KEEP
    LD A,01H
KEEP:
    LD (3000H),A
    OUT (81H),A
    POP AF
    EI
    RETI
)IRQ",16,1,true,false,false},
    {"IRQ12_PRIORITY.asm","Priorité NMI","NMI priority","CPU arrêté : demander INT et NMI; pas à pas observe NMI en premier.","CPU stopped: request INT and NMI; step observes NMI first.",R"IRQ(; IRQ12_PRIORITY
; SCM 1.8 | RAM 2000H | stack 3E00H
; CPU stopped: request INT and NMI; step observes NMI first.
ORG 2000H
DI
LD SP,3E00H
XOR A
LD (3000H),A
LD (3001H),A
LD HL,ISR
LD (3110H),HL
LD A,31H
LD I,A
LD HL,ALERT
LD (3F5DH),HL
IM 2
EI
LOOP:
    NOP
    JP LOOP
ISR:
    PUSH AF
    LD A,01H
    OUT (81H),A
    POP AF
    EI
    RETI
ALERT:
    POP HL
    PUSH AF
    LD A,80H
    OUT (81H),A
    POP AF
    RETN
)IRQ",16,1,true,false,false},
    {"IRQ13_REGISTERS.asm","Contexte AF / BC","AF / BC context","Après initialisation, INT : vérifier AF et BC restaurés.","After setup request INT: verify AF and BC restored.",R"IRQ(; IRQ13_REGISTERS
; SCM 1.8 | RAM 2000H | stack 3E00H
; After setup request INT: verify AF and BC restored.
ORG 2000H
DI
LD SP,3E00H
XOR A
LD (3000H),A
LD (3001H),A
LD HL,ISR
LD (3110H),HL
LD A,31H
LD I,A
IM 2
EI
LD A,12H
LD BC,3456H
LOOP:
    NOP
    JP LOOP
ISR:
    PUSH AF
    PUSH BC
    LD A,01H
    LD BC,0ABCDH
    OUT (81H),A
    POP BC
    POP AF
    EI
    RETI
)IRQ",16,1,true,false,false},
    {"IRQ14_NESTED.asm","NMI dans une INT","NMI inside INT","Arrêter dans ISR, demander NMI et observer deux retours empilés.","Stop in ISR, request NMI and observe two stacked return addresses.",R"IRQ(; IRQ14_NESTED
; SCM 1.8 | RAM 2000H | stack 3E00H
; Stop in ISR, request NMI and observe two stacked return addresses.
ORG 2000H
DI
LD SP,3E00H
XOR A
LD (3000H),A
LD (3001H),A
LD HL,ISR
LD (3110H),HL
LD A,31H
LD I,A
LD HL,ALERT
LD (3F5DH),HL
IM 2
EI
LOOP:
    JP LOOP
ISR:
    PUSH AF
    LD A,01H
    OUT (81H),A
    NOP
    NOP
    POP AF
    EI
    RETI
ALERT:
    POP HL
    PUSH AF
    LD A,80H
    OUT (81H),A
    POP AF
    RETN
)IRQ",16,1,true,false,false},
    {"IRQ15_TWO_TASKS.asm","Calcul et événement","Work and event","Le calcul BC continue pendant que INT modifie les relais.","BC calculation continues while INT changes relays.",R"IRQ(; IRQ15_TWO_TASKS
; SCM 1.8 | RAM 2000H | stack 3E00H
; BC calculation continues while INT changes relays.
ORG 2000H
DI
LD SP,3E00H
XOR A
LD (3000H),A
LD (3001H),A
LD HL,ISR
LD (3110H),HL
LD A,31H
LD I,A
IM 2
EI
LD BC,0
LOOP:
    INC BC
    JP LOOP
ISR:
    PUSH AF
    LD A,(3000H)
    INC A
    LD (3000H),A
    OUT (81H),A
    POP AF
    EI
    RETI
)IRQ",16,10,true,false,false},
    {"IRQ16_LATENCY.asm","Latence en cycles","Cycle latency","Générer INT et lire les cycles entre demande et prise.","Request INT and read cycles from request to acknowledge.",R"IRQ(; IRQ16_LATENCY
; SCM 1.8 | RAM 2000H | stack 3E00H
; Request INT and read cycles from request to acknowledge.
ORG 2000H
DI
LD SP,3E00H
XOR A
LD (3000H),A
LD (3001H),A
LD HL,ISR
LD (3110H),HL
LD A,31H
LD I,A
IM 2
EI
LOOP:
    LD BC,0FFFFH
    ADD HL,BC
    JP LOOP
ISR:
    PUSH AF
    LD A,(3000H)
    INC A
    LD (3000H),A
    OUT (81H),A
    POP AF
    EI
    RETI
)IRQ",16,10,true,false,false},
    {"IRQ17_POLLING.asm","Interrogation entrée","Polling input","Basculer entrée SC3 bit 0; BC compte les interrogations.","Toggle SC3 input bit 0; BC counts polls.",R"IRQ(; IRQ17_POLLING
; SCM 1.8 | RAM 2000H | stack 3E00H
; Toggle SC3 input bit 0; BC counts polls.
ORG 2000H
DI
LD SP,3E00H
XOR A
LD (3000H),A
LD (3001H),A
LD BC,0
LOOP:
    INC BC
    IN A,(83H)
    AND 01H
    OUT (81H),A
    JP LOOP
)IRQ",255,1,true,false,false},
    {"IRQ18_IRQ_INPUT.asm","Traitement événement","Event processing","INT lit entrée SC3; BC compte les calculs entre événements.","INT reads SC3 input; BC counts work between events.",R"IRQ(; IRQ18_IRQ_INPUT
; SCM 1.8 | RAM 2000H | stack 3E00H
; INT reads SC3 input; BC counts work between events.
ORG 2000H
DI
LD SP,3E00H
XOR A
LD (3000H),A
LD (3001H),A
LD HL,ISR
LD (3110H),HL
LD A,31H
LD I,A
IM 2
EI
LD BC,0
LOOP:
    INC BC
    JP LOOP
ISR:
    PUSH AF
    IN A,(83H)
    AND 01H
    OUT (81H),A
    POP AF
    EI
    RETI
)IRQ",16,1,true,false,false},
    {"SCNEO_IRQ19_ACIA.asm","ACIA : réception","ACIA receive","SCNEO : envoyer un caractère série; observer A et la RAM 3000h.","SCNEO: send serial character; inspect A and RAM 3000h.",R"IRQ(; SCNEO_IRQ19_ACIA
; SCM 1.8 | RAM 2000H | stack 3E00H
; SCNEO: send serial character; inspect A and RAM 3000h.
ORG 2000H
DI
LD SP,37F0H
LD HL,ISR
LD (31FFH),HL
LD A,31H
LD I,A
IM 2
LD A,03H
OUT (4EH),A
LD A,95H
OUT (4EH),A
EI
LOOP:
    HALT
    JP LOOP
ISR:
    PUSH AF
    IN A,(4EH)
    AND 01H
    JR Z,EXIT
    IN A,(4FH)
    LD (3000H),A
EXIT:
    POP AF
    EI
    RETI
)IRQ",255,1,false,false,true},
    {"BUG01_NO_SAVE.asm","Bug : AF écrasé","Bug: AF clobbered","Comparer A avant/après INT; ajouter PUSH/POP AF.","Compare A before/after INT; add PUSH/POP AF.",R"IRQ(; BUG01_NO_SAVE
; SCM 1.8 | RAM 2000H | stack 3E00H
; Compare A before/after INT; add PUSH/POP AF.
ORG 2000H
DI
LD SP,3E00H
XOR A
LD (3000H),A
LD (3001H),A
LD HL,ISR
LD (3110H),HL
LD A,31H
LD I,A
IM 2
EI
LD A,12H
LOOP:
    JP LOOP
ISR:
    LD A,01H
    OUT (81H),A
    EI
    RETI
)IRQ",16,1,true,true,false},
    {"BUG02_NO_POP.asm","Bug : POP oublié","Bug: missing POP","Pas à pas seulement : corriger POP AF avant RETI.","Step only: restore POP AF before RETI.",R"IRQ(; BUG02_NO_POP
; SCM 1.8 | RAM 2000H | stack 3E00H
; Step only: restore POP AF before RETI.
ORG 2000H
DI
LD SP,3E00H
XOR A
LD (3000H),A
LD (3001H),A
LD HL,ISR
LD (3110H),HL
LD A,31H
LD I,A
IM 2
EI
LD A,20H
LOOP:
    JP LOOP
ISR:
    PUSH AF
    LD A,01H
    OUT (81H),A
    EI
    RETI
)IRQ",16,1,true,true,false},
    {"BUG03_STACK.asm","Bug : SP trop bas","Bug: SP too low","SP=3002h : observer écrasement du compteur 3000h.","SP=3002h: observe overwrite of counter at 3000h.",R"IRQ(; BUG03_STACK
; SCM 1.8 | RAM 2000H | stack 3E00H
; SP=3002h: observe overwrite of counter at 3000h.
ORG 2000H
DI
LD SP,3002H
XOR A
LD (3000H),A
LD (3001H),A
LD HL,ISR
LD (3110H),HL
LD A,31H
LD I,A
IM 2
EI
LOOP:
    JP LOOP
ISR:
    PUSH AF
    LD A,(3000H)
    INC A
    LD (3000H),A
    OUT (81H),A
    POP AF
    EI
    RETI
)IRQ",16,1,true,true,false},
    {"BUG04_NO_EI.asm","Bug : EI oublié","Bug: missing EI","Deux INT : seule la première est acceptée.","Two INT requests: only first accepted.",R"IRQ(; BUG04_NO_EI
; SCM 1.8 | RAM 2000H | stack 3E00H
; Two INT requests: only first accepted.
ORG 2000H
DI
LD SP,3E00H
XOR A
LD (3000H),A
LD (3001H),A
LD HL,ISR
LD (3110H),HL
LD A,31H
LD I,A
IM 2
EI
LOOP:
    CALL DISPLAY
    JP LOOP
ISR:
    PUSH AF
    LD A,(3000H)
    INC A
    LD (3000H),A
    POP AF
    RETI
DISPLAY:
    PUSH AF
    PUSH HL
    LD A,(3000H)
    AND 0FH
    LD HL,TABLE
    ADD A,L
    LD L,A
    JR NC,SEGOK
    INC H
SEGOK:
    LD A,(HL)
    OUT (84H),A
    LD A,41H
    OUT (85H),A
    POP HL
    POP AF
    RET
TABLE:
    DEFB 3FH,06H,5BH,4FH,66H,6DH,7DH,07H,7FH,6FH,77H,7CH,39H,5EH,79H,71H
)IRQ",16,1,false,true,false},
    {"BUG05_DI.asm","Bug : DI permanent","Bug: permanent DI","INT en attente; corriger DI final.","INT pending; fix final DI.",R"IRQ(; BUG05_DI
; SCM 1.8 | RAM 2000H | stack 3E00H
; INT pending; fix final DI.
ORG 2000H
DI
LD SP,3E00H
XOR A
LD (3000H),A
LD (3001H),A
LD HL,ISR
LD (3110H),HL
LD A,31H
LD I,A
IM 2
DI
LOOP:
    CALL DISPLAY
    JP LOOP
ISR:
    PUSH AF
    LD A,(3000H)
    INC A
    LD (3000H),A
    POP AF
    EI
    RETI
DISPLAY:
    PUSH AF
    PUSH HL
    LD A,(3000H)
    AND 0FH
    LD HL,TABLE
    ADD A,L
    LD L,A
    JR NC,SEGOK
    INC H
SEGOK:
    LD A,(HL)
    OUT (84H),A
    LD A,41H
    OUT (85H),A
    POP HL
    POP AF
    RET
TABLE:
    DEFB 3FH,06H,5BH,4FH,66H,6DH,7DH,07H,7FH,6FH,77H,7CH,39H,5EH,79H,71H
)IRQ",16,1,false,true,false},
    {"BUG06_VECTOR.asm","Bug : vecteur erroné","Bug: wrong vector","Vecteur 10h mène au piège HALT; corriger table.","Vector 10h leads to trap HALT; fix table.",R"IRQ(; BUG06_VECTOR
; SCM 1.8 | RAM 2000H | stack 3E00H
; Vector 10h leads to trap HALT; fix table.
ORG 2000H
DI
LD SP,3E00H
XOR A
LD (3000H),A
LD (3001H),A
LD HL,TRAP
LD (3110H),HL
LD A,31H
LD I,A
IM 2
EI
LOOP:
    CALL DISPLAY
    JP LOOP
ISR:
    PUSH AF
    LD A,(3000H)
    INC A
    LD (3000H),A
    POP AF
    EI
    RETI
TRAP:
    DI
    HALT
DISPLAY:
    PUSH AF
    PUSH HL
    LD A,(3000H)
    AND 0FH
    LD HL,TABLE
    ADD A,L
    LD L,A
    JR NC,SEGOK
    INC H
SEGOK:
    LD A,(HL)
    OUT (84H),A
    LD A,41H
    OUT (85H),A
    POP HL
    POP AF
    RET
TABLE:
    DEFB 3FH,06H,5BH,4FH,66H,6DH,7DH,07H,7FH,6FH,77H,7CH,39H,5EH,79H,71H
)IRQ",16,1,false,true,false},
    {"BUG07_NEST.asm","Bug : réentrée","Bug: reentry","EI dans ISR : demander une seconde INT avant POP.","EI inside ISR: request second INT before POP.",R"IRQ(; BUG07_NEST
; SCM 1.8 | RAM 2000H | stack 3E00H
; EI inside ISR: request second INT before POP.
ORG 2000H
DI
LD SP,3E00H
XOR A
LD (3000H),A
LD (3001H),A
LD HL,ISR
LD (3110H),HL
LD A,31H
LD I,A
IM 2
EI
LOOP:
    JP LOOP
ISR:
    PUSH AF
    EI
    NOP
    NOP
    LD A,01H
    OUT (81H),A
    POP AF
    RETI
)IRQ",16,1,true,true,false},
};
static constexpr unsigned irqExerciseCount=sizeof(irqExercises)/sizeof(irqExercises[0]);
