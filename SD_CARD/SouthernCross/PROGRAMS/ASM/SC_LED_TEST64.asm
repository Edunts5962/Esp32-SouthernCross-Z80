; New educational program for Southern Cross, not historical software.
        ORG 2100h
START:
        LD HL,FRAMES
        LD D,30
NEXT_FRAME:
        LD E,200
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
        DB 0FFh,0FFh,0FFh,0FFh,0FFh,0FFh,0FFh,0FFh,0FFh,0FFh,0FFh,0FFh
        DB 0FFh,0FFh,0FFh,0FFh,0FFh,0FFh,0FFh,0FFh,0FFh,0FFh,0FFh,0FFh
        DB 000h,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h
        DB 000h,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h
        DB 0FFh,000h,000h,000h,000h,000h,000h,000h,0FFh,000h,000h,000h
        DB 000h,000h,000h,000h,0FFh,000h,000h,000h,000h,000h,000h,000h
        DB 000h,0FFh,000h,000h,000h,000h,000h,000h,000h,0FFh,000h,000h
        DB 000h,000h,000h,000h,000h,0FFh,000h,000h,000h,000h,000h,000h
        DB 000h,000h,0FFh,000h,000h,000h,000h,000h,000h,000h,0FFh,000h
        DB 000h,000h,000h,000h,000h,000h,0FFh,000h,000h,000h,000h,000h
        DB 000h,000h,000h,0FFh,000h,000h,000h,000h,000h,000h,000h,0FFh
        DB 000h,000h,000h,000h,000h,000h,000h,0FFh,000h,000h,000h,000h
        DB 000h,000h,000h,000h,0FFh,000h,000h,000h,000h,000h,000h,000h
        DB 0FFh,000h,000h,000h,000h,000h,000h,000h,0FFh,000h,000h,000h
        DB 000h,000h,000h,000h,000h,0FFh,000h,000h,000h,000h,000h,000h
        DB 000h,0FFh,000h,000h,000h,000h,000h,000h,000h,0FFh,000h,000h
        DB 000h,000h,000h,000h,000h,000h,0FFh,000h,000h,000h,000h,000h
        DB 000h,000h,0FFh,000h,000h,000h,000h,000h,000h,000h,0FFh,000h
        DB 000h,000h,000h,000h,000h,000h,000h,0FFh,000h,000h,000h,000h
        DB 000h,000h,000h,0FFh,000h,000h,000h,000h,000h,000h,000h,0FFh
