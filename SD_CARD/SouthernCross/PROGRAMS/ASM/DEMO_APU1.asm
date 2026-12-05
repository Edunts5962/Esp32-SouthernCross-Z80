; educational example, model ports not historically certified.
; 12
ORG 2100h
LD A,005h
OUT (040h),A
LD A,000h
OUT (040h),A
LD A,007h
OUT (040h),A
LD A,000h
OUT (040h),A
LD A,06Ch
OUT (041h),A
IN A,(40h)
LD (2181h),A
IN A,(40h)
LD (2180h),A
HALT
