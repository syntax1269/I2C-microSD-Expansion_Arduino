// TinyCompile.ino — M4 compile gate (with-library, Tinyi2cStorage).
// Kept minimal so the flash/RAM delta vs the no-library baseline is the
// library cost alone. 16 B chunk, one 64 B file, size check only.
#if !defined(Tinyi2cStorage)
#error "TinyCompile needs #define Tinyi2cStorage"
#endif
#include <ATtiny3224_I2C_SD_Bridge.h>

static I2CSDBridge bridge;

void setup() {
  pinMode(1, OUTPUT);
  if (!bridge.begin(0x6E, 100000)) return;
  static uint8_t buf[16];
  File *w = openFile(&bridge, "T.BIN", "w");
  if (!w) return;
  for (uint8_t i = 0; i < 16; i++) buf[i] = (uint8_t)(0x40 + i);
  fileWrite(w, buf, 16);
  fileWrite(w, buf, 16);
  fileWrite(w, buf, 16);
  fileWrite(w, buf, 16);
  fileClose(w);
  uint32_t sz = bridge.fileSize("T.BIN");
  digitalWrite(1, (sz == 64) ? HIGH : LOW);
}

void loop() {}
