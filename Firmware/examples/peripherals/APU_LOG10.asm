; FR : log10(100) = 2. EN: log10(100) = 2.
; Extended, SC-APU installed. Virtual data 40h, command 41h.
; Result as signed 16-bit integer at 2180h; status at 2182h.
    ORG 2100h
    LD A,100
    OUT (40h),A
    XOR A
    OUT (40h),A
    LD A,1Dh
    OUT (41h),A
    LD A,08h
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
