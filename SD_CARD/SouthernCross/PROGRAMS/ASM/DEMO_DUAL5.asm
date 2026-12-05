; educational example, model ports not historically certified.
; 255
ORG 2100h
LD A,0FFh
OUT (080h),A
LD A,080h
OUT (082h),A
LD A,000h
OUT (081h),A
LD A,080h
OUT (083h),A

HALT
