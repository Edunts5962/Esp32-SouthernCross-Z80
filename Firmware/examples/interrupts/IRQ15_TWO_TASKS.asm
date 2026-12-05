; IRQ15_TWO_TASKS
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
