#pragma once
#include <stdint.h>
#include <stddef.h>
#include <string.h>

// Byte-level virtual serial link. Only enabled for the verified SC 1.8 ROM.
// TXDATA/RXDATA entry addresses from SCM18-SC.lst (not a ROM modification).
// All calls are serialized by the owning CPU mutex on ESP32.
class SerialBridge {
public:
    static constexpr uint16_t Tx = 0x082B, Rx = 0x0856;
    static constexpr size_t Capacity = 4096;
    bool enabled = false;
    bool waiting = false;
    uint32_t received = 0, transmitted = 0, discarded = 0;
    bool enqueue(const char *data, size_t count) {
        if (!enabled || count > Capacity - inCount) return false;
        for (size_t i = 0; i < count; ++i) {
            input[(inHead + inCount) % Capacity] = uint8_t(data[i]);
            ++inCount;
        }
        return true;
    }
    bool inputEmpty() const { return inCount == 0; }
    bool pop(uint8_t &value) {
        if (!inCount) return false;
        value = input[inHead];
        inHead = (inHead + 1) % Capacity;
        --inCount;
        ++received;
        return true;
    }
    void push(uint8_t value) {
        if (outCount == Capacity) {
            outHead = (outHead + 1) % Capacity;
            --outCount;
            ++discarded;
        }
        output[(outHead + outCount) % Capacity] = value;
        ++outCount;
        ++transmitted;
    }
    size_t read(char *dest, size_t max) {
        size_t n = 0;
        while (n < max && outCount) {
            dest[n++] = char(output[outHead]);
            outHead = (outHead + 1) % Capacity;
            --outCount;
        }
        return n;
    }
    void reset() {
        inHead = inCount = outHead = outCount = 0;
        received = transmitted = discarded = 0;
        waiting = false;
    }
private:
    uint8_t input[Capacity]{}, output[Capacity]{};
    size_t inHead = 0, inCount = 0, outHead = 0, outCount = 0;
};
