; educational example, model ports not historically certified.
; 128
ORG 2100h
LD A,080h
OUT (080h),A
LD A,080h
OUT (082h),A
LD A,07Fh
OUT (081h),A
LD A,080h
OUT (083h),A

HALT
