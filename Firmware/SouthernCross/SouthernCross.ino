#include <Arduino.h>

// ESP32 Arduino allocates loopTask before setup(). The UI and HTTP handlers
// share this task; reserve extra headroom for nested library calls.
#if defined(ARDUINO_ARCH_ESP32)
SET_LOOP_TASK_STACK_SIZE(16 * 1024);
#endif

// Arduino IDE entry point. The application is in Studio.cpp.
void scSetup();
void scLoop();

void setup() {
    scSetup();
}

void loop() {
    scLoop();
}
