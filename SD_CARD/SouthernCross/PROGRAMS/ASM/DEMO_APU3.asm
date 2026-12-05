; educational example, model ports not historically certified.
; 65
ORG 2100h
LD A,064h
OUT (040h),A
LD A,000h
OUT (040h),A
LD A,023h
OUT (040h),A
LD A,000h
OUT (040h),A
LD A,06Dh
OUT (041h),A
IN A,(40h)
LD (2181h),A
IN A,(40h)
LD (2180h),A
HALT
