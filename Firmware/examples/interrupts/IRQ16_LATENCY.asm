; IRQ16_LATENCY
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
