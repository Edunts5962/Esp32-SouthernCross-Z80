; IRQ14_NESTED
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
