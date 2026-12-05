; New educational program for Southern Cross, not historical software.
        ORG 2100h
LOOP:
        IN A,(83h)
        ADD A,A
        OUT (81h),A
        JR LOOP
