; SC 1.8-ACIA: execute from the serial monitor with G2100 CR.
; Send OK through the emulated 6850, then RET to SCBUG.
        ORG 2100h
        LD A,4Fh
        CALL SEND
        LD A,4Bh
        CALL SEND
        RET
SEND:   PUSH AF
WAITTX: IN A,(80h)
        BIT 1,A
        JR Z,WAITTX
        POP AF
        OUT (81h),A
        RET
