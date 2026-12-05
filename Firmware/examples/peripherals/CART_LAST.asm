; FR : selectionner la derniere banque d'une cartouche montee.
; EN: select last bank of a mounted cartridge.
; Count at 2180h, first byte of last bank at 2181h.
    ORG 2100h
    IN A,(51h)
    LD (2180h),A
    OR A
    JR Z,FINISH
    DEC A
    OUT (50h),A
    LD A,(6000h)
    LD (2181h),A
FINISH: HALT
