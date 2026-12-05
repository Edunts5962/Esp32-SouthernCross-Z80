; SCBUG serial demo: return to the original monitor with RET
    ORG 2100h
    LD A,05h
    ADD A,07h
    LD (2110h),A
    RET
