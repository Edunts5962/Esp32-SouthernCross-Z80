; virtual lab; ORG 2100h, HALT. Ports not certified.
    ORG 2100h
    LD A,7Fh
    ADD A,01h
    LD (2180h),A
    HALT
