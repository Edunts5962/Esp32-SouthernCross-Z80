; FR : lire la fiche ATA sans modifier le disque.
; EN: read ATA IDENTIFY without changing the disk.
; Mount CF first. 512 bytes -> 2200-23FFh, final status -> 2180h.
    ORG 2100h
    LD A,0ECh
    OUT (4Fh),A
    LD HL,2200h
    LD BC,0200h
NEXT_BYTE: IN A,(48h)
    LD (HL),A
    INC HL
    DEC BC
    LD A,B
    OR C
    JR NZ,NEXT_BYTE
    IN A,(4Fh)
    LD (2180h),A
    HALT
