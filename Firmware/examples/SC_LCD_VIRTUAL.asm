; Southern Cross - virtual experimental hardware
; Start at 2100h, end with HALT. Install corresponding module.
    ORG 2100h
    LD A,01h
    OUT (44h),A
    LD A,0Ch
    OUT (44h),A
    LD A,06h
    OUT (44h),A
    LD A,5Ah
    OUT (45h),A
    LD A,38h
    OUT (45h),A
    LD A,30h
    OUT (45h),A
    LD A,0C0h
    OUT (44h),A
    LD A,4Fh
    OUT (45h),A
    LD A,4Bh
    OUT (45h),A
    HALT
