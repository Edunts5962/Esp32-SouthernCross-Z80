; virtual lab; ORG 2100h, HALT. Ports not certified.
    ORG 2100h
    LD A,0A5h
    LD (2180h),A
    OUT (87h),A
    LD A,(2180h)
    HALT
