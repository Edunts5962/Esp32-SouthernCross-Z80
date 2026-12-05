; educational example, model ports not historically certified.
; 57
ORG 2100h
LD A,001h
OUT (044h),A
LD A,00Ch
OUT (044h),A
LD A,006h
OUT (044h),A
LD A,039h
OUT (045h),A

HALT
