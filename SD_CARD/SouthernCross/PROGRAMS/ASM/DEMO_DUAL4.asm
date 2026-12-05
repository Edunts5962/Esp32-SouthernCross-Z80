; educational example, model ports not historically certified.
; 170
ORG 2100h
LD A,0AAh
OUT (080h),A
LD A,080h
OUT (082h),A
LD A,055h
OUT (081h),A
LD A,080h
OUT (083h),A

HALT
