; New educational program for Southern Cross, not historical software.
        ORG 2100h
; Q4.4: c = [-2, 0.9375] x [-1, 0.9375].
; CALL 082Bh: TXDATA of original SCBUG 1.8. HALT at end.
; Scratch RAM 3100h-310Bh.
        DI
        LD A,0F0h
        LD (3101h),A
ROW:
        LD A,0E0h
        LD (3100h),A
PIXEL:
        XOR A
        LD (3102h),A
        LD (3103h),A
        LD (3104h),A
ITER:
        LD A,(3102h)
        LD B,A
        CALL MUL
        LD (3105h),HL
        LD A,(3103h)
        LD B,A
        CALL MUL
        LD (3107h),HL
        LD HL,(3105h)
        LD DE,(3107h)
        ADD HL,DE
        LD DE,1025
        OR A
        SBC HL,DE
        JP NC,ESCAPED
        LD HL,(3105h)
        LD DE,(3107h)
        OR A
        SBC HL,DE
        SRA H
        RR L
        SRA H
        RR L
        SRA H
        RR L
        SRA H
        RR L
        LD A,(3100h)
        ADD A,L
        LD (3109h),A
        LD A,(3103h)
        LD B,A
        LD A,(3102h)
        CALL MUL
        SRA H
        RR L
        SRA H
        RR L
        SRA H
        RR L
        LD A,(3101h)
        ADD A,L
        LD (3103h),A
        LD A,(3109h)
        LD (3102h),A
        LD A,(3104h)
        INC A
        LD (3104h),A
        CP 010h
        JP NZ,ITER
        LD A,020h
        JR PRINT
ESCAPED:
        LD A,(3104h)
        AND 0Fh
        LD E,A
        LD D,0
        LD HL,PALETTE
        ADD HL,DE
        LD A,(HL)
PRINT:
        CALL 082Bh
        LD A,(3100h)
        INC A
        LD (3100h),A
        CP 010h
        JP NZ,PIXEL
        LD A,00Dh
        CALL 082Bh
        LD A,00Ah
        CALL 082Bh
        LD A,(3101h)
        INC A
        LD (3101h),A
        CP 010h
        JP NZ,ROW
        HALT
MUL:
        LD C,A
        XOR B
        PUSH AF
        LD A,C
        OR A
        JP P,ABS_A
        NEG
ABS_A:
        LD E,A
        LD D,0
        LD A,B
        OR A
        JP P,ABS_B
        NEG
ABS_B:
        LD B,A
        LD HL,0
        OR A
        JR Z,SIGN
ADD_LOOP:
        ADD HL,DE
        DJNZ ADD_LOOP
SIGN:
        POP AF
        RET P
        EX DE,HL
        LD HL,0
        OR A
        SBC HL,DE
        RET
PALETTE:
        DB 02Eh,02Ch,03Ah,03Bh,069h,072h,073h,058h,041h,032h,035h,033h
        DB 068h,04Dh,048h,023h
