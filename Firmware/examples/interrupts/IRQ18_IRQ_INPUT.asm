; IRQ18_IRQ_INPUT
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
