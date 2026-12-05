; Original diagnostic example for the Southern Cross, not original ROM code.
; ORG 2000h; show one digit. Reset returns to monitor if installed.
    ORG 2000h
    LD A,3Fh
    OUT (84h),A
    LD A,01h
    OUT (85h),A
loop:
    JP loop
