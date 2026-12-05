; REQUIRES_ROM=SCNEO
; Serial I then G2100 ENTER. RET returns to SCBUG; observe RAM 2180h.
; Terminal I puis G2100 ENTREE. RET revient a SCBUG; RAM 2180h = 2Ah.
ORG 2100h
LD A,2Ah
LD (2180h),A
RET
