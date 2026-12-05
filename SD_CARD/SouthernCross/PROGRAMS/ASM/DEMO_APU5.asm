; educational example, model ports not historically certified.
; 12
ORG 2100h
LD A,090h
OUT (040h),A
LD A,000h
OUT (040h),A
LD A,00Ch
OUT (040h),A
LD A,000h
OUT (040h),A
LD A,06Fh
OUT (041h),A
IN A,(40h)
LD (2181h),A
IN A,(40h)
LD (2180h),A
HALT
