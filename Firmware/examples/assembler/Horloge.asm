; Southern Cross Z80 - Horloge HH.MM.SS sur les 6 afficheurs
; Profil Classic, ROM historique, CPU 4 MHz, sans extension.
; ORG 2000H. Heure initiale modifiable ci-dessous (BCD).
; Donnees: 2100H..2102H = HH MM SS; 2110H..2115H = chiffres.
; Horloge logicielle: STOP ou changement de frequence fausse l'heure.
; RESET rend la main au moniteur. Pas de directive END.

RAM_START EQU 2000H
STACK_TOP EQU 2FFFH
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

            ORG RAM_START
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

MAIN_LOOP:
            CALL FORMAT_CLOCK
            LD C,SCAN_COUNT
SEC_SCAN_LOOP:
            CALL SHOW_DIGITS
            DEC C
            JR NZ,SEC_SCAN_LOOP
            CALL TICK_SECOND
            JP MAIN_LOOP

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
