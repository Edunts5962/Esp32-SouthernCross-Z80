; New educational program for Southern Cross, not historical software.
        ORG 2100h
START:
        LD A,001h
        LD C,A
NEXT:
        LD A,C
        OUT (81h),A
        LD DE,0FFFFh
WAIT:
        DEC DE
        LD A,D
        OR E
        JR NZ,WAIT
        RLC C
        JR NEXT
