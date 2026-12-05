; New educational program for Southern Cross, not historical software.
        ORG 2100h
; 2 up, 5 down, 4 left, 6 right. 0 restarts.
; 3000h current cell; 3002h win flag; 3010h display rows.
START:
        LD A,009h
        LD (3000h),A
        LD A,001h
        LD (3001h),A
        LD A,000h
        LD (3002h),A
LOOP:
        CALL DRAW
        IN A,(86h)
        BIT 5,A
        JR NZ,PRESSED
        LD A,000h
        LD (3001h),A
        JP LOOP
PRESSED:
        AND 0Fh
        LD D,A
        LD A,(3001h)
        OR A
        JR NZ,LOOP
        LD A,001h
        LD (3001h),A
        LD A,D
        CP 000h
        JR Z,START
        LD D,A
        LD A,(3002h)
        OR A
        JR NZ,LOOP
        LD A,D
        CP 002h
        JR NZ,DOWN
        LD A,(3000h)
        SUB 8
        JR TRY
DOWN:
        CP 005h
        JR NZ,LEFT
        LD A,(3000h)
        ADD A,8
        JR TRY
LEFT:
        CP 004h
        JR NZ,RIGHT
        LD A,(3000h)
        DEC A
        JR TRY
RIGHT:
        CP 006h
        JR NZ,LOOP
        LD A,(3000h)
        INC A
TRY:
        CP 040h
        JR NC,LOOP
        LD E,A
        LD D,0
        LD HL,OPEN
        ADD HL,DE
        LD A,(HL)
        OR A
        JR Z,LOOP
        LD A,E
        LD (3000h),A
        CP 036h
        JR NZ,LOOP
        LD A,001h
        LD (3002h),A
        JP LOOP
DRAW:
        LD HL,WALLS
        LD DE,3010h
        LD BC,8
        LDIR
        LD A,(3000h)
        AND 7
        LD E,A
        LD D,0
        LD HL,MASKS
        ADD HL,DE
        LD C,(HL)
        LD A,(3000h)
        SRL A
        SRL A
        SRL A
        LD E,A
        LD HL,3010h
        ADD HL,DE
        LD A,(HL)
        OR C
        LD (HL),A
        LD A,(3002h)
        OR A
        JR Z,SHOW
        LD HL,WIN
        JP SCAN
SHOW:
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
WALLS:
        DB 0FFh,081h,0BDh,0A1h,0AFh,081h,081h,0FFh
MASKS:
        DB 080h,040h,020h,010h,008h,004h,002h,001h
OPEN:
        DB 000h,000h,000h,000h,000h,000h,000h,000h,000h,001h,001h,001h
        DB 001h,001h,001h,000h,000h,001h,000h,000h,000h,000h,001h,000h
        DB 000h,001h,000h,001h,001h,001h,001h,000h,000h,001h,000h,001h
        DB 000h,000h,000h,000h,000h,001h,001h,001h,001h,001h,001h,000h
        DB 000h,001h,001h,001h,001h,001h,001h,000h,000h,000h,000h,000h
        DB 000h,000h,000h,000h
WIN:
        DB 03Ch,042h,0A5h,081h,0A5h,099h,042h,03Ch
