#pragma once
#include <stdlib.h>
#include <memory>
#if defined(ARDUINO_ARCH_ESP32)
#include <esp_heap_caps.h>
#endif

// Temporary byte buffers: prefer external RAM, never consume task stack.
struct ScratchFree {
    void operator()(void *p) const { free(p); }
};
template<class T>
using ScratchBuffer = std::unique_ptr<T[], ScratchFree>;
template<class T>
ScratchBuffer<T> makeScratch(size_t count) {
    void *p = nullptr;
#if defined(ARDUINO_ARCH_ESP32)
    p = heap_caps_malloc(count * sizeof(T), MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
    if (!p) p = heap_caps_malloc(count * sizeof(T), MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
#else
    p = malloc(count * sizeof(T));
#endif
    return ScratchBuffer<T>(static_cast<T *>(p));
}
