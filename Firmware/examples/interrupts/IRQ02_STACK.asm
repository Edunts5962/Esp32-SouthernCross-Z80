; IRQ02_STACK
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
