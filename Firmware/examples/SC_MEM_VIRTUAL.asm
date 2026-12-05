; Southern Cross - virtual experimental hardware
; Start at 2100h, end with HALT. Install corresponding module.
    ORG 2100h
    LD A,0A5h
    LD (4000h),A
    LD A,5Ah
    LD (8000h),A
    LD A,(4000h)
    LD (2180h),A
    LD A,(8000h)
    LD (2181h),A
    HALT
