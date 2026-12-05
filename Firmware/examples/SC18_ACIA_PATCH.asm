; Derived patch, not an original 1.8 ACIA release.
; Apply to byte-identical SC 1.8 ROM only; source origin: SCM18.asm MIT.
; Preserve existing jump table and ABI. Port selection from SCM18_ACIA.asm.
        ORG 0811h
        LD A,03h
        OUT (80h),A
        LD A,12h
        OUT (80h),A
        RET
        ORG 082Bh
        PUSH AF
TXWAIT: IN A,(80h)
        BIT 1,A
        JR Z,TXWAIT
        POP AF
        OUT (81h),A
        RET
        ORG 0856h
RXWAIT: IN A,(80h)
        BIT 0,A
        JR Z,RXWAIT
        IN A,(81h)
        OR A
        RET
