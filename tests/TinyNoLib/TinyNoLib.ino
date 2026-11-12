// TinyNoLib.ino — M4 baseline (**without** the module library).
// Same pin/LED shape as TinyCompile, no #include of the library, no I2C.
#include <Arduino.h>
void setup() {
  pinMode(1, OUTPUT);
  digitalWrite(1, HIGH);
}

void loop() {}




