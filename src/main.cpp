// main.cpp — weak empty-library build target (PlatformIO needs a main to link).
// Sketches (tests/examples) define their own strong setup()/loop() which
// override these weak symbols, so Arduino library builds never duplicate them.
#include <Arduino.h>
#include <ATtiny3224_I2C_SD_Bridge.h>

__attribute__((weak)) void setup() {
  // M1: smoke — header linkage only (real flow in tests/ sketches).
}

__attribute__((weak)) void loop() {
}
