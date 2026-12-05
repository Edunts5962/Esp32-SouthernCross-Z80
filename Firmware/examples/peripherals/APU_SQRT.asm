; FR : racine(81) = 9. EN: sqrt(81) = 9.
; Extended, SC-APU installed. Result 0009h at 2180h.
    ORG 2100h
    LD A,81
    OUT (40h),A
    XOR A
    OUT (40h),A
    LD A,1Dh
    OUT (41h),A
    LD A,01h
    OUT (41h),A
    LD A,1Fh
    OUT (41h),A
    IN A,(41h)
    LD (2182h),A
    IN A,(40h)
    LD (2181h),A
    IN A,(40h)
    LD (2180h),A
    HALT
