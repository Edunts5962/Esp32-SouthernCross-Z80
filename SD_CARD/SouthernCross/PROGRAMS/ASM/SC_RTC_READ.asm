; SC 1.8 / 1.8-ACIA + enabled DS1216B.
; Original RWATCH reads registers 3F19h..3F20h; copy to 2120h.
        ORG 2100h
        CALL 0E4Bh
        LD HL,3F19h
        LD DE,2120h
        LD BC,0008h
        LDIR
        RET
