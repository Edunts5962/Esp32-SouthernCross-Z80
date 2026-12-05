; educational example, model ports not historically certified.
; 96
ORG 2100h
LD A,00Ch
OUT (040h),A
LD A,000h
OUT (040h),A
LD A,008h
OUT (040h),A
LD A,000h
OUT (040h),A
LD A,06Eh
OUT (041h),A
IN A,(40h)
LD (2181h),A
IN A,(40h)
LD (2180h),A
HALT
