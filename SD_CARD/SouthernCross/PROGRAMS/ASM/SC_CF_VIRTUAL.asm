; virtual lab; ORG 2100h, HALT. Ports not certified.
    ORG 2100h
    LD A,01h
    OUT (4Ah),A
    OUT (4Bh),A
    XOR A
    OUT (4Ch),A
    OUT (4Dh),A
    OUT (4Eh),A
    LD A,30h
    OUT (4Fh),A
    LD A,5Ah
    LD B,00h
W0: OUT (48h),A
    DJNZ W0
    LD B,00h
W1: OUT (48h),A
    DJNZ W1
    LD A,20h
    OUT (4Fh),A
    IN A,(48h)
    LD (2180h),A
    LD B,0FFh
R0: IN A,(48h)
    DJNZ R0
    LD B,00h
R1: IN A,(48h)
    DJNZ R1
    IN A,(4Fh)
    LD (2181h),A
    HALT
