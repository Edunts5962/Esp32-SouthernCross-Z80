#pragma once
#include <stdint.h>

// Wall-clock credit in millionths of a T-state. Drop excessive backlog
// rather than freeze the UI after an SD operation or scheduling stall.
class ClockBudget {
    int64_t credit = 0;
public:
    void clear() { credit = 0; }
    void accrue(uint32_t us, uint32_t hz) {
        if (us > 20000) us = 20000;
        credit += int64_t(us) * hz;
        const int64_t limit = int64_t(hz) * 20000;
        if (credit > limit) credit = limit;
    }
    uint32_t due() const {
        if (credit < 1000000) return 0;
        uint32_t n = uint32_t(credit / 1000000);
        return n > 12000 ? 12000 : n;
    }
    void consume(uint32_t cycles) { credit -= int64_t(cycles) * 1000000; }
};
