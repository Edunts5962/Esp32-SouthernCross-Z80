; virtual lab; ORG 2100h, HALT. Ports not certified.
    ORG 2100h
    XOR A
    OUT (50h),A
    LD A,(6000h)
    LD (2180h),A
    LD A,01h
    OUT (50h),A
    LD A,(6000h)
    LD (2181h),A
    HALT
