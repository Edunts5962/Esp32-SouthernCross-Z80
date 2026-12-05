#pragma once
#include <stdint.h>

struct TraceEntry {
    uint16_t pc, next, sp;
    uint8_t bytes[6], a, f, event;
    uint32_t ticks;
};
class DebugTrace {
public:
    static constexpr unsigned Capacity = 128;
    bool enabled = false;
    unsigned count = 0;
    void clear() { head = count = 0; }
    void append(const TraceEntry &entry) {
        entries[head] = entry;
        head = (head + 1) % Capacity;
        if (count < Capacity) ++count;
    }
    TraceEntry latest(unsigned offset) const {
        if (offset >= count) return {};
        return entries[(head + Capacity - 1 - offset) % Capacity];
    }
private:
    TraceEntry entries[Capacity]{};
    unsigned head = 0;
};
