; educational example, model ports not historically certified.
; 15
ORG 2100h
LD A,00Fh
OUT (080h),A
LD A,080h
OUT (082h),A

HALT
