; Southern Cross - virtual experimental hardware
; Start at 2100h, end with HALT. Install corresponding module.
    ORG 2100h
    XOR A
    OUT (43h),A
    OUT (42h),A
    LD A,0FFh
    OUT (42h),A
    XOR A
    OUT (42h),A
    LD A,0FFh
    OUT (42h),A
    XOR A
    OUT (42h),A
    OUT (42h),A
    OUT (42h),A
    OUT (42h),A
    LD A,0FFh
    OUT (42h),A
    LD A,01h
    OUT (43h),A
    HALT
