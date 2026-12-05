; Southern Cross - virtual experimental hardware
; Start at 2100h, end with HALT. Install corresponding module.
    ORG 2100h
    LD A,05h
    OUT (40h),A
    XOR A
    OUT (40h),A
    LD A,07h
    OUT (40h),A
    XOR A
    OUT (40h),A
    LD A,6Ch
    OUT (41h),A
    IN A,(40h)
    LD (2181h),A
    IN A,(40h)
    LD (2180h),A
    HALT
