; New educational program for Southern Cross, not historical software.
        ORG 2100h
        LD A,003h
        LD (3000h),A
        LD A,001h
        LD (3001h),A
        LD A,001h
        LD (3002h),A
        LD A,001h
        LD (3003h),A
        LD A,002h
        LD (3004h),A
        LD A,000h
        LD (3005h),A
        LD A,000h
        LD (3006h),A
FRAME:
        LD B,220
REFRESH:
        PUSH BC
        CALL READKEY
        CALL DRAW
        POP BC
        DJNZ REFRESH
        LD A,(3000h)
        CP 000h
        JR NZ,RIGHT_EDGE
        LD A,001h
        LD (3002h),A
        JR MOVE_X
RIGHT_EDGE:
        CP 007h
        JR NZ,MOVE_X
        LD A,0FFh
        LD (3002h),A
MOVE_X:
        LD A,(3000h)
        LD B,A
        LD A,(3002h)
        ADD A,B
        LD (3000h),A
        LD A,(3001h)
        CP 000h
        JR NZ,BOTTOM
        LD A,001h
        LD (3003h),A
        JR MOVE_Y
BOTTOM:
        CP 006h
        JR NZ,MOVE_Y
        LD A,(3003h)
        CP 001h
        JR NZ,MOVE_Y
        LD A,(3004h)
        LD B,A
        LD A,(3000h)
        SUB B
        CP 003h
        JR NC,MISS
        LD A,(3005h)
        INC A
        LD (3005h),A
        LD A,0FFh
        LD (3003h),A
        JR MOVE_Y
MISS:
        LD A,000h
        LD (3005h),A
        LD A,003h
        LD (3000h),A
        LD A,001h
        LD (3003h),A
        LD (3001h),A
        JP FRAME
MOVE_Y:
        LD A,(3001h)
        LD B,A
        LD A,(3003h)
        ADD A,B
        LD (3001h),A
        JP FRAME
READKEY:
        IN A,(86h)
        BIT 5,A
        JR NZ,DOWN
        XOR A
        LD (3006h),A
        RET
DOWN:
        AND 0Fh
        LD D,A
        LD A,(3006h)
        OR A
        RET NZ
        LD A,001h
        LD (3006h),A
        LD A,D
        CP 004h
        JR NZ,TRY_RIGHT
        LD A,(3004h)
        OR A
        RET Z
        DEC A
        LD (3004h),A
        RET
TRY_RIGHT:
        CP 006h
        RET NZ
        LD A,(3004h)
        CP 005h
        RET Z
        INC A
        LD (3004h),A
        RET
DRAW:
        LD HL,3010h
        LD B,8
CLEAR:
        LD (HL),0
        INC HL
        DJNZ CLEAR
        LD A,(3004h)
        LD E,A
        LD D,0
        LD HL,PADDLES
        ADD HL,DE
        LD A,(HL)
        LD (3017h),A
        LD A,(3000h)
        LD E,A
        LD HL,BALLS
        ADD HL,DE
        LD C,(HL)
        LD A,(3001h)
        LD E,A
        LD HL,3010h
        ADD HL,DE
        LD (HL),C
        LD HL,3010h
        JP SCAN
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
PADDLES:
        DB 0E0h,070h,038h,01Ch,00Eh,007h
BALLS:
        DB 080h,040h,020h,010h,008h,004h,002h,001h
