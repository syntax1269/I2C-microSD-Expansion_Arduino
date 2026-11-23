// NanoSweep.ino — Arduino Nano (ATmega328P, the serial port) sustained-write sweep.
// Host-library streaming only (no whole-file RAM): pattern b[i]=(i*7+3)&0xFF,
// written once, read back and verified chunk-by-chunk against the same
// pattern. Writes/reads are single-pass streams; a 512 B fill never proves
// wrong content back the way a blind write would. AVR caps apply:
// CHUNK 16 B, reads 32 B per CMD_READ (I2C_microSD_Expansion_Config.h __AVR__ arm),
// so 512 KB takes ~54 s per direction at 400 kHz.
#include <I2C_microSD_Expansion.h>
#include <Wire.h>

I2CmicroSD microSDexp;
static uint8_t chunk[64];
static uint8_t buf[128];

static uint32_t crcUpd(uint32_t c, const uint8_t *d, size_t n) {
  for (size_t i = 0; i < n; i++) { c ^= d[i]; for (int k = 0; k < 8; k++) c = (c & 1) ? (0xEDB88320UL ^ (c >> 1)) : (c >> 1); }
  return c;
}

static bool sweepOne(uint32_t bytes, uint32_t hz) {
  if (!microSDexp.begin(0x6E, hz)) return false;
  MicroSDExpFile *w = openFile(&microSDexp, "NANO_SWEEP.BIN", "w");
  if (!w) return false;
  uint32_t t0 = millis();
  uint32_t sent = 0;
  while (sent < bytes) {
    size_t n = (bytes - sent) > sizeof(chunk) ? sizeof(chunk) : (bytes - sent);
    for (size_t i = 0; i < n; i++) chunk[i] = (uint8_t)(((sent + i) * 7 + 3) & 0xFF);
    if (fileWrite(w, chunk, n) != n) { fileClose(w); return false; }
    sent += (uint32_t)n;
  }
  uint32_t wms = millis() - t0;
  if (!fileClose(w)) return false;
  MicroSDExpFile *r = openFile(&microSDexp, "NANO_SWEEP.BIN", "r");
  if (!r) return false;
  uint32_t t1 = millis();
  uint32_t got = 0, mism = 0;
  uint32_t c = 0xFFFFFFFFUL;
  while (got < bytes) {
    size_t want = (bytes - got) > sizeof(buf) ? sizeof(buf) : (bytes - got);
    size_t n = fileRead(r, buf, want);
    if (n == 0) break;
    for (size_t i = 0; i < n; i++) if (buf[i] != (uint8_t)(((got + i) * 7 + 3) & 0xFF)) mism++;
    c = crcUpd(c, buf, n);
    got += (uint32_t)n;
  }
  uint32_t rms = millis() - t1;
  fileClose(r);
  uint32_t hash = c ^ 0xFFFFFFFFUL;
  uint32_t wkb10 = (uint32_t)((uint64_t)bytes * 10000ULL / (wms ? wms : 1) / 1024); // KB/s *10
  uint32_t rkb10 = (uint32_t)((uint64_t)bytes * 10000ULL / (rms ? rms : 1) / 1024);
  char line[128];
  snprintf(line, sizeof(line), "NANO %lu hz=%lu Wms=%lu Rms=%lu W=%lu.%lu R=%lu.%lu KB/s got=%lu mism=%lu hash=%08lX %s",
    (unsigned long)bytes, (unsigned long)hz,
    (unsigned long)wms, (unsigned long)rms,
    (unsigned long)(wkb10 / 10), (unsigned long)(wkb10 % 10),
    (unsigned long)(rkb10 / 10), (unsigned long)(rkb10 % 10),
    (unsigned long)got, (unsigned long)mism, (unsigned long)hash,
    (got == bytes && mism == 0) ? "PASS" : "FAIL");
  Serial.println(line);
  microSDexp.remove("NANO_SWEEP.BIN");
  return got == bytes && mism == 0;
}

void setup() {
  Serial.begin(115200);
  delay(300);
  Wire.begin();
  Serial.println("=== Nano sweep ===");
  if (!microSDexp.begin(0x6E, 400000)) { Serial.println("begin FAILED"); return; }
  delay(8000);
  // 400 kHz (Fm stable) + 100 kHz (Sm stable) sweep: 128/256/512 KB
  sweepOne(131072, 400000);
  sweepOne(262144, 400000);
  sweepOne(524288, 400000);
  sweepOne(131072, 100000);
  sweepOne(262144, 100000);
  sweepOne(524288, 100000);
  Serial.println("=== Nano sweep done ===");
}

void loop() {
  static uint32_t last = 0;
  if (millis() - last > 5000) { last = millis(); Serial.println("heartbeat Nano"); }
  delay(100);
}




