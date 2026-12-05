; IRQ17_POLLING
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
