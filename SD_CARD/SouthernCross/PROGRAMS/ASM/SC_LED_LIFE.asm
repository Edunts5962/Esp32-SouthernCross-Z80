; New educational program for Southern Cross, not historical software.
        ORG 2100h
; Conway B3/S23, finite 8x8, dead edges.
; 3000-303F current, 3040 dead sentinel, 3050-308F next, 3100-3107 rows.
; Starts with a blinker and a glider. Every generation computed by Z80.
        LD HL,SEED
        LD DE,3000h
        LD BC,65
        LDIR
GEN:
        CALL PACK
        LD B,230
REFRESH:
        PUSH BC
        LD HL,3100h
        CALL SCAN
        POP BC
        DJNZ REFRESH
        LD IX,NEIGHBORS
        LD IY,3050h
        LD A,000h
        LD (3090h),A
CELL:
        LD C,0
        LD B,8
NEIGHBOR:
        LD E,(IX+0)
        INC IX
        LD D,0
        LD HL,3000h
        ADD HL,DE
        LD A,(HL)
        ADD A,C
        LD C,A
        DJNZ NEIGHBOR
        LD A,C
        CP 003h
        JR Z,ALIVE
        CP 002h
        JR NZ,DEAD
        LD A,(3090h)
        LD E,A
        LD D,0
        LD HL,3000h
        ADD HL,DE
        LD A,(HL)
        JR SAVE
ALIVE:
        LD A,001h
        JR SAVE
DEAD:
        LD A,000h
SAVE:
        LD (IY+0),A
        INC IY
        LD A,(3090h)
        INC A
        LD (3090h),A
        CP 040h
        JR NZ,CELL
        LD HL,3050h
        LD DE,3000h
        LD BC,64
        LDIR
        JP GEN
PACK:
        LD HL,3000h
        LD DE,3100h
        LD B,8
PACKROW:
        LD C,8
        XOR A
PACKBIT:
        ADD A,A
        OR (HL)
        INC HL
        DEC C
        JR NZ,PACKBIT
        LD (DE),A
        INC DE
        DJNZ PACKROW
        RET
SCAN:
        LD B,8
        LD C,80h
ROW:
        XOR A
        OUT (82h),A
        LD A,(HL)
        OUT (80h),A
        LD A,C
        OUT (82h),A
        PUSH BC
        LD B,2
ROW_ON:
        DJNZ ROW_ON
        XOR A
        OUT (82h),A
        OUT (80h),A
        LD B,24
ROW_OFF:
        DJNZ ROW_OFF
        POP BC
        INC HL
        RRC C
        DJNZ ROW
        RET
SEED:
        DB 000h,000h,000h,000h,000h,000h,000h,000h,000h,001h,001h,001h
        DB 000h,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h
        DB 000h,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h
        DB 000h,001h,000h,000h,000h,000h,000h,000h,000h,000h,001h,000h
        DB 000h,000h,000h,000h,001h,001h,001h,000h,000h,000h,000h,000h
        DB 000h,000h,000h,000h,000h
NEIGHBORS:
        DB 040h,040h,040h,040h,001h,040h,008h,009h,040h,040h,040h,000h
        DB 002h,008h,009h,00Ah,040h,040h,040h,001h,003h,009h,00Ah,00Bh
        DB 040h,040h,040h,002h,004h,00Ah,00Bh,00Ch,040h,040h,040h,003h
        DB 005h,00Bh,00Ch,00Dh,040h,040h,040h,004h,006h,00Ch,00Dh,00Eh
        DB 040h,040h,040h,005h,007h,00Dh,00Eh,00Fh,040h,040h,040h,006h
        DB 040h,00Eh,00Fh,040h,040h,000h,001h,040h,009h,040h,010h,011h
        DB 000h,001h,002h,008h,00Ah,010h,011h,012h,001h,002h,003h,009h
        DB 00Bh,011h,012h,013h,002h,003h,004h,00Ah,00Ch,012h,013h,014h
        DB 003h,004h,005h,00Bh,00Dh,013h,014h,015h,004h,005h,006h,00Ch
        DB 00Eh,014h,015h,016h,005h,006h,007h,00Dh,00Fh,015h,016h,017h
        DB 006h,007h,040h,00Eh,040h,016h,017h,040h,040h,008h,009h,040h
        DB 011h,040h,018h,019h,008h,009h,00Ah,010h,012h,018h,019h,01Ah
        DB 009h,00Ah,00Bh,011h,013h,019h,01Ah,01Bh,00Ah,00Bh,00Ch,012h
        DB 014h,01Ah,01Bh,01Ch,00Bh,00Ch,00Dh,013h,015h,01Bh,01Ch,01Dh
        DB 00Ch,00Dh,00Eh,014h,016h,01Ch,01Dh,01Eh,00Dh,00Eh,00Fh,015h
        DB 017h,01Dh,01Eh,01Fh,00Eh,00Fh,040h,016h,040h,01Eh,01Fh,040h
        DB 040h,010h,011h,040h,019h,040h,020h,021h,010h,011h,012h,018h
        DB 01Ah,020h,021h,022h,011h,012h,013h,019h,01Bh,021h,022h,023h
        DB 012h,013h,014h,01Ah,01Ch,022h,023h,024h,013h,014h,015h,01Bh
        DB 01Dh,023h,024h,025h,014h,015h,016h,01Ch,01Eh,024h,025h,026h
        DB 015h,016h,017h,01Dh,01Fh,025h,026h,027h,016h,017h,040h,01Eh
        DB 040h,026h,027h,040h,040h,018h,019h,040h,021h,040h,028h,029h
        DB 018h,019h,01Ah,020h,022h,028h,029h,02Ah,019h,01Ah,01Bh,021h
        DB 023h,029h,02Ah,02Bh,01Ah,01Bh,01Ch,022h,024h,02Ah,02Bh,02Ch
        DB 01Bh,01Ch,01Dh,023h,025h,02Bh,02Ch,02Dh,01Ch,01Dh,01Eh,024h
        DB 026h,02Ch,02Dh,02Eh,01Dh,01Eh,01Fh,025h,027h,02Dh,02Eh,02Fh
        DB 01Eh,01Fh,040h,026h,040h,02Eh,02Fh,040h,040h,020h,021h,040h
        DB 029h,040h,030h,031h,020h,021h,022h,028h,02Ah,030h,031h,032h
        DB 021h,022h,023h,029h,02Bh,031h,032h,033h,022h,023h,024h,02Ah
        DB 02Ch,032h,033h,034h,023h,024h,025h,02Bh,02Dh,033h,034h,035h
        DB 024h,025h,026h,02Ch,02Eh,034h,035h,036h,025h,026h,027h,02Dh
        DB 02Fh,035h,036h,037h,026h,027h,040h,02Eh,040h,036h,037h,040h
        DB 040h,028h,029h,040h,031h,040h,038h,039h,028h,029h,02Ah,030h
        DB 032h,038h,039h,03Ah,029h,02Ah,02Bh,031h,033h,039h,03Ah,03Bh
        DB 02Ah,02Bh,02Ch,032h,034h,03Ah,03Bh,03Ch,02Bh,02Ch,02Dh,033h
        DB 035h,03Bh,03Ch,03Dh,02Ch,02Dh,02Eh,034h,036h,03Ch,03Dh,03Eh
        DB 02Dh,02Eh,02Fh,035h,037h,03Dh,03Eh,03Fh,02Eh,02Fh,040h,036h
        DB 040h,03Eh,03Fh,040h,040h,030h,031h,040h,039h,040h,040h,040h
        DB 030h,031h,032h,038h,03Ah,040h,040h,040h,031h,032h,033h,039h
        DB 03Bh,040h,040h,040h,032h,033h,034h,03Ah,03Ch,040h,040h,040h
        DB 033h,034h,035h,03Bh,03Dh,040h,040h,040h,034h,035h,036h,03Ch
        DB 03Eh,040h,040h,040h,035h,036h,037h,03Dh,03Fh,040h,040h,040h
        DB 036h,037h,040h,03Eh,040h,040h,040h,040h
