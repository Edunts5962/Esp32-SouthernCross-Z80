; educational example, model ports not historically certified.
; 255
ORG 2100h
LD A,0FFh
LD (4000h),A
LD A,(4000h)
LD (2180h),A
HALT
