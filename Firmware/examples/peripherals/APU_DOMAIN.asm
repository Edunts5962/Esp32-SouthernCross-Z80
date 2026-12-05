; FR : log(0) interdit. EN: log(0) outside domain.
; Status 08h at 2180h; operand retained in lab stack.
    ORG 2100h
    XOR A
    OUT (40h),A
    OUT (40h),A
    OUT (40h),A
    OUT (40h),A
    LD A,09h
    OUT (41h),A
    IN A,(41h)
    LD (2180h),A
    HALT
