// TinyCompile.ino — M4 compile gate (with-library, Tinyi2cStorage).
// Kept minimal so the flash/RAM delta vs the no-library baseline is the
// library cost alone. 16 B chunk, one 64 B file, size check only.
#if !defined(Tinyi2cStorage)
#error "TinyCompile needs #define Tinyi2cStorage"
#endif
#include <I2C_microSD_Expansion.h>

static I2CmicroSD microSDexp;

void setup() {
  pinMode(1, OUTPUT);
  if (!microSDexp.begin(0x6E, 100000)) return;
  static uint8_t buf[16];
  MicroSDExpFile *w = openFile(&microSDexp, "T.BIN", "w");
  if (!w) return;
  for (uint8_t i = 0; i < 16; i++) buf[i] = (uint8_t)(0x40 + i);
  fileWrite(w, buf, 16);
  fileWrite(w, buf, 16);
  fileWrite(w, buf, 16);
  fileWrite(w, buf, 16);
  fileClose(w);
  uint32_t sz = microSDexp.fileSize("T.BIN");
  digitalWrite(1, (sz == 64) ? HIGH : LOW);
}

void loop() {}




