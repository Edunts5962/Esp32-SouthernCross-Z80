; New educational program for Southern Cross, not historical software.
        ORG 2100h
LOOP:
        IN A,(83h)
        CPL
        OUT (81h),A
        JR LOOP
