; New educational program for Southern Cross, not historical software.
        ORG 2100h
START:
        LD HL,FRAMES
        LD D,51
NEXT_FRAME:
        LD E,100
REPEAT:
        PUSH HL
        CALL SCAN
        POP HL
        DEC E
        JR NZ,REPEAT
        LD BC,8
        ADD HL,BC
        DEC D
        JR NZ,NEXT_FRAME
        JP START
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
FRAMES:
        DB 000h,000h,000h,000h,000h,000h,000h,000h,000h,001h,001h,000h
        DB 000h,001h,000h,000h,001h,002h,002h,001h,000h,002h,001h,000h
        DB 003h,004h,004h,003h,000h,004h,003h,000h,007h,008h,008h,007h
        DB 000h,008h,007h,000h,00Eh,011h,010h,00Eh,001h,011h,00Eh,000h
        DB 01Ch,022h,020h,01Ch,002h,022h,01Ch,000h,038h,045h,041h,039h
        DB 005h,045h,038h,000h,071h,08Ah,082h,072h,00Ah,08Ah,071h,000h
        DB 0E3h,014h,004h,0E4h,014h,014h,0E3h,000h,0C7h,028h,008h,0C8h
        DB 028h,028h,0C7h,000h,08Eh,051h,010h,090h,050h,051h,08Eh,000h
        DB 01Ch,0A2h,020h,020h,0A0h,0A2h,01Ch,000h,038h,044h,040h,040h
        DB 040h,044h,038h,000h,070h,088h,080h,080h,080h,088h,070h,000h
        DB 0E0h,010h,000h,000h,000h,010h,0E0h,000h,0C0h,020h,000h,000h
        DB 000h,020h,0C0h,000h,080h,040h,000h,000h,000h,040h,080h,000h
        DB 000h,080h,000h,000h,000h,080h,000h,000h,001h,000h,000h,000h
        DB 000h,001h,001h,000h,003h,000h,000h,000h,001h,002h,003h,000h
        DB 007h,000h,000h,001h,002h,004h,007h,000h,00Fh,000h,001h,002h
        DB 004h,008h,00Fh,000h,01Fh,001h,002h,004h,008h,010h,01Fh,000h
        DB 03Eh,002h,004h,008h,010h,020h,03Eh,000h,07Ch,005h,009h,010h
        DB 021h,041h,07Ch,000h,0F9h,00Ah,012h,021h,042h,082h,0F9h,000h
        DB 0F3h,014h,024h,043h,084h,004h,0F3h,000h,0E7h,028h,048h,087h
        DB 008h,008h,0E7h,000h,0CEh,051h,091h,00Eh,011h,011h,0CEh,000h
        DB 09Ch,0A2h,022h,01Ch,022h,022h,09Ch,000h,038h,045h,045h,039h
        DB 045h,045h,038h,000h,071h,08Ah,08Ah,072h,08Bh,08Ah,071h,000h
        DB 0E3h,014h,014h,0E5h,016h,014h,0E3h,000h,0C7h,028h,029h,0CAh
        DB 02Ch,028h,0C7h,000h,08Eh,051h,053h,095h,059h,051h,08Eh,000h
        DB 01Ch,0A2h,0A6h,02Ah,0B2h,0A2h,01Ch,000h,038h,044h,04Ch,054h
        DB 064h,044h,038h,000h,070h,088h,098h,0A8h,0C8h,088h,070h,000h
        DB 0E0h,010h,030h,050h,090h,010h,0E0h,000h,0C0h,020h,060h,0A0h
        DB 020h,020h,0C0h,000h,080h,040h,0C0h,040h,040h,040h,080h,000h
        DB 000h,080h,080h,080h,080h,080h,000h,000h,000h,000h,000h,000h
        DB 000h,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h
        DB 000h,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h
        DB 000h,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h
        DB 000h,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h
        DB 000h,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h
