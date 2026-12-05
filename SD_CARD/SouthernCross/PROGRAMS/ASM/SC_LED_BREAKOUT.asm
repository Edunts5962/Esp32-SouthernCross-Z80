; New educational program for Southern Cross, not historical software.
        ORG 2100h
; Breakout reimplementation: 16 bricks, 3 lives.
; 3000/01 X/Y, 3002/03 DX/DY, 3004 paddle, 3005 score.
; 3006 key latch, 3007 lives, 3008 state (0/1/2), 3009/0A bricks.
; 3010-3017 framebuffer. Ports 80/82 matrix, 86 keyboard, 84/85 digits.
START:
        LD A,003h
        LD (3000h),A
        LD A,004h
        LD (3001h),A
        LD A,001h
        LD (3002h),A
        LD A,0FFh
        LD (3003h),A
        LD A,002h
        LD (3004h),A
        LD A,000h
        LD (3005h),A
        LD A,001h
        LD (3006h),A
        LD A,003h
        LD (3007h),A
        LD A,000h
        LD (3008h),A
        LD A,0FFh
        LD (3009h),A
        LD A,0FFh
        LD (300Ah),A
FRAME:
        LD B,160
REFRESH:
        PUSH BC
        CALL READKEY
        CALL DRAW
        CALL DISPLAY
        POP BC
        DJNZ REFRESH
        LD A,(3008h)
        OR A
        JR NZ,FRAME
; Bounce at the horizontal walls and advance X.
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
; Top wall, paddle hit or missed ball (lose a life).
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
        LD A,0FFh
        LD (3003h),A
        JR MOVE_Y
MISS:
        LD A,(3007h)
        DEC A
        LD (3007h),A
        JR NZ,SERVE
        LD A,002h
        LD (3008h),A
        JP FRAME
SERVE:
        LD A,003h
        LD (3000h),A
        LD A,004h
        LD (3001h),A
        LD A,0FFh
        LD (3003h),A
        JP FRAME
; Candidate Y in B: test brick bit, clear it, increment score and bounce.
MOVE_Y:
        LD A,(3001h)
        LD B,A
        LD A,(3003h)
        ADD A,B
        LD B,A
        CP 002h
        JR NC,COMMIT_Y
        LD A,(3000h)
        LD E,A
        LD D,0
        LD HL,BALLS
        ADD HL,DE
        LD C,(HL)
        LD E,B
        LD HL,3009h
        ADD HL,DE
        LD A,(HL)
        AND C
        JR Z,COMMIT_Y
        LD A,(HL)
        XOR C
        LD (HL),A
        LD A,(3005h)
        INC A
        LD (3005h),A
        CP 010h
        JR NZ,BOUNCE
        LD A,001h
        LD (3008h),A
        JP FRAME
BOUNCE:
        LD A,(3003h)
        NEG
        LD (3003h),A
        JP FRAME
COMMIT_Y:
        LD A,B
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
        CP 000h
        JR NZ,NOT_RESTART
        LD A,(3008h)
        OR A
        RET Z
        LD SP,3F00h
        JP START
NOT_RESTART:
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
        LD A,(3009h)
        LD (3010h),A
        LD A,(300Ah)
        LD (3011h),A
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
        LD A,(HL)
        OR C
        LD (HL),A
        LD HL,3010h
        JP SCAN
; Multiplex the motherboard display: lives at left, decimal score at right.
DISPLAY:
        LD A,(3007h)
        LD C,20h
        CALL DIGIT
        LD A,(3005h)
        CP 00Ah
        JR C,UNITS
        SUB 10
        PUSH AF
        LD A,001h
        JR TENS
UNITS:
        PUSH AF
        XOR A
TENS:
        LD C,02h
        CALL DIGIT
        POP AF
        LD C,01h
        CALL DIGIT
        RET
DIGIT:
        LD E,A
        LD D,0
        LD HL,SEGMENTS
        ADD HL,DE
        XOR A
        OUT (85h),A
        LD A,(HL)
        OUT (84h),A
        LD A,C
        OUT (85h),A
        NOP
        XOR A
        OUT (85h),A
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
PADDLES:
        DB 0E0h,070h,038h,01Ch,00Eh,007h
BALLS:
        DB 080h,040h,020h,010h,008h,004h,002h,001h
SEGMENTS:
        DB 03Fh,006h,05Bh,04Fh,066h,06Dh,07Dh,007h,07Fh,06Fh
