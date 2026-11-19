// SweepEsp8266.ino — ESP8266 I2C host sweep for the I²C microSD Expansion module.
// Uses the zero-heap host library (same as ESP32 tiers). For each I2C clock
// (100 kHz Sm, 400 kHz Fm, 1 MHz Fm+) x size (256/2048/10240/262144) it runs a
// streamed write+read round-trip: pattern b[i]=(i*7+3)&0xFF, verified on the
// fly. Prints one machine-readable line per cell + legacy battery:
//   === SPEED PASS size=... clockHz=... Wms=... Rms=... W=... R=... KB/s ===
//   === LEGACY PASS 17/17 clockHz=... ===
// CPU clock is set by board_build.f_cpu (80000000L / 160000000L). ESP-01S
// storage adaptor: SDA GPIO0 / SCL GPIO2 — set explicitly in setup() below.
// Other ESP8266 dev boards (D1/D2 mini, ESP-12E, ...) use their own
// Wire defaults or set Wire.begin(sda,scl) in the sketch.
#include <I2C_microSD_Expansion.h>
#include <Wire.h>

I2CmicroSD microSDexp;
static uint32_t gCrcTable[256];
static bool gCrcReady = false;
static void crcInit() {
  if (gCrcReady) return;
  for (uint32_t n = 0; n < 256; n++) {
    uint32_t c = n;
    for (uint8_t k = 0; k < 8; k++) c = (c & 1) ? (0xEDB88320UL ^ (c >> 1)) : (c >> 1);
    gCrcTable[n] = c;
  }
  gCrcReady = true;
}
static uint32_t crcUpd(uint32_t crc, const uint8_t *d, size_t n) {
  crcInit();
  for (size_t i = 0; i < n; i++) crc = gCrcTable[(crc ^ d[i]) & 0xFF] ^ (crc >> 8);
  return crc;
}

static int gLegacyFails = 0;
static void lcheck(bool ok, const char *what) {
  Serial.print("  "); Serial.print(what); Serial.println(ok ? ": OK" : ": FAIL");
  if (!ok) gLegacyFails++;
}

// One streamed write+read round-trip at kLen/hz. Returns true on full match.
static bool sweepOne(uint32_t kLen, uint32_t hz) {
  if (!microSDexp.begin(0x6E, hz)) {
    Serial.print("begin FAILED clock="); Serial.println((unsigned long)hz);
    return false;
  }
  char fname[12];
  snprintf(fname, sizeof(fname), "V%u.BIN", (unsigned)((millis() / 1000) % 10000));
  uint32_t t0 = millis();
  MicroSDExpFile *w = openFile(&microSDexp, fname, "w");
  if (!w) return false;
  uint8_t chunk[64];
  uint32_t sent = 0;
  while (sent < kLen) {
    size_t n = (kLen - sent) > sizeof(chunk) ? sizeof(chunk) : (kLen - sent);
    for (size_t i = 0; i < n; i++) chunk[i] = (uint8_t)(((sent + i) * 7 + 3) & 0xFF);
    if (fileWrite(w, chunk, n) != n) { fileClose(w); return false; }
    sent += (uint32_t)n;
  }
  bool wok = fileClose(w);
  uint32_t writeMs = millis() - t0;
  if (!wok) return false;

  t0 = millis();
  MicroSDExpFile *r = openFile(&microSDexp, fname, "r");
  if (!r) return false;
  uint32_t got = 0, mism = 0;
  uint32_t c = 0xFFFFFFFFUL;
  uint8_t buf[128];
  while (got < kLen) {
    size_t want = (kLen - got) > sizeof(buf) ? sizeof(buf) : (kLen - got);
    size_t n = fileRead(r, buf, want);
    if (n == 0) break;
    for (size_t i = 0; i < n; i++) {
      if (buf[i] != (uint8_t)(((got + i) * 7 + 3) & 0xFF)) mism++;
    }
    c = crcUpd(c, buf, n);
    got += (uint32_t)n;
  }
  fileClose(r);
  uint32_t readMs = millis() - t0;
  uint32_t hash = c ^ 0xFFFFFFFFUL;
  bool pass = (got == kLen && mism == 0);
  if (kLen == 65536 && hash != 0xD660AF09UL) pass = false;
  uint32_t wms = writeMs ? writeMs : 1, rms = readMs ? readMs : 1;
  float wkb = (kLen * 1000.0f) / wms / 1024.0f;
  float rkb = (kLen * 1000.0f) / rms / 1024.0f;
  char line[128];
  snprintf(line, sizeof(line), "=== SPEED %s size=%lu clockHz=%lu Wms=%lu Rms=%lu W=%.1f R=%.1f KB/s got=%lu mism=%lu hash=%08lX ===",
           pass ? "PASS" : "FAIL", (unsigned long)kLen, (unsigned long)hz,
           (unsigned long)writeMs, (unsigned long)readMs, wkb, rkb,
           (unsigned long)got, (unsigned long)mism, (unsigned long)hash);
  Serial.println(line);
  if (got == kLen) microSDexp.remove(fname);
  return pass;
}

// Legacy battery (derived from tests/LegacyOps 17 checks, parameterized clock).
static int legacyBattery(uint32_t hz) {
  if (!microSDexp.begin(0x6E, hz)) return 0;
  gLegacyFails = 0;
  uint32_t id = (millis() / 1000) % 10000;
  char dirC[32]; snprintf(dirC, sizeof(dirC), "LD_%lu", (unsigned long)id);
  char fileC[48]; snprintf(fileC, sizeof(fileC), "LF_%lu.BIN", (unsigned long)id);
  char filePath[80]; snprintf(filePath, sizeof(filePath), "%s/%s", dirC, fileC);
  char missing[96]; snprintf(missing, sizeof(missing), "%s/NoSuch.BIN", dirC);
  bool okMk = microSDexp.mkdir(dirC);
  lcheck(okMk || microSDexp.isDirectory(dirC), "MAKE_DIR");
  if (microSDexp.exists(filePath)) microSDexp.remove(filePath);
  lcheck(microSDexp.isDirectory(dirC), "IS_DIRECTORY(dir)==1");
  static DirEntry ent[4];
  uint8_t n0 = microSDexp.listDir(dirC, ent, 4);
  lcheck(n0 == 0 && microSDexp.lastError() == MICROSDEXP_OK, "LIST_DIR(empty)==0");
  const uint8_t p1[] = {'H','E','L','L','O','-','L','E','G','A','C','Y','-','1','2','3','4'};
  { MicroSDExpFile *f = openFile(&microSDexp, filePath, "w"); bool ok = f && fileWrite(f, p1, sizeof(p1)) == sizeof(p1) && fileClose(f); lcheck(ok, "WRITE_FILE"); }
  lcheck(microSDexp.exists(filePath), "FILE_EXISTS(file)==1");
  lcheck(!microSDexp.exists(missing), "FILE_EXISTS(missing)==0");
  lcheck(microSDexp.fileSize(filePath) == sizeof(p1), "FILE_SIZE==sizeof(P1)");
  lcheck(!microSDexp.isDirectory(filePath), "IS_DIRECTORY(file)==0");
  const uint8_t p2[] = {'+','A','P','P','E','N','D','-','A','B','C','D'};
  { MicroSDExpFile *f = openFile(&microSDexp, filePath, "a"); bool ok = f && fileWrite(f, p2, sizeof(p2)) == sizeof(p2) && fileClose(f); lcheck(ok, "APPEND_FILE"); }
  lcheck(microSDexp.fileSize(filePath) == sizeof(p1) + sizeof(p2), "FILE_SIZE after append");
  lcheck(microSDexp.fileSize(filePath) == sizeof(p1) + sizeof(p2), "FILE_SIZE before read");
  {
    MicroSDExpFile *f = openFile(&microSDexp, filePath, "r"); bool ok = (f != nullptr);
    lcheck(ok, "READ_FILE open");
    if (f) {
      uint8_t recv[64]; size_t got = fileRead(f, recv, sizeof(p1) + sizeof(p2));
      bool v = got == sizeof(p1) + sizeof(p2);
      if (v) for (size_t i = 0; i < sizeof(p1); i++) if (recv[i] != p1[i]) v = false;
      if (v) for (size_t i = 0; i < sizeof(p2); i++) if (recv[sizeof(p1)+i] != p2[i]) v = false;
      lcheck(v, "READ_FILE content P1+P2"); fileClose(f);
    } else lcheck(false, "READ_FILE content P1+P2");
  }
  microSDexp.setClockTime(26, 11, 8, 12, 0, 0);
  lcheck(microSDexp.lastError() == MICROSDEXP_OK, "CLOCK_SET ACK");
  lcheck(microSDexp.remove(filePath), "REMOVE_FILE");
  lcheck(!microSDexp.exists(filePath), "FILE_EXISTS after remove==0");
  lcheck(microSDexp.rmdir(dirC), "REMOVE_DIR (empty)");
  char line[64];
  snprintf(line, sizeof(line), "=== LEGACY %s %d/17 clockHz=%lu ===", gLegacyFails == 0 ? "PASS" : "FAIL", 17 - gLegacyFails, (unsigned long)hz);
  Serial.println(line);
  return 17 - gLegacyFails;
}

void setup() {
  Serial.begin(115200);
  delay(500);
  Serial.println("=== ESP8266 Sweep (host library) ===");
  // Pin ownership: the sketch sets Wire pins; the library must not hardcode
  // a dev board. ESP-01S adaptor = SDA GPIO0 / SCL GPIO2. Other boards use
  // their core defaults (D1/D2 mini GPIO4/5, ESP-12E, ...) or their own
  // Wire.begin(sda,scl) here before microSDexp.begin().
  Wire.begin(0, 2);
  Serial.print("CPU freq MHz="); Serial.println(ESP.getCpuFreqMHz());
#if defined(F_CPU)
  Serial.print("F_CPU="); Serial.println(F_CPU);
#endif
  if (!microSDexp.begin(0x6E, 100000)) {
    Serial.println("begin FAILED @100k — module absent?");
  } else {
    char v[24]; microSDexp.version(v, sizeof(v));
    Serial.print("microSD version: "); Serial.println(v);
    CardInfo ci;
    if (microSDexp.cardInfo(&ci)) {
      char b[96];
      snprintf(b, sizeof(b), "cardInfo mounted=%u fat=%u card=%u sectors=%lu freeCl=%lu sck=%lu", (unsigned)ci.mounted, (unsigned)ci.fatType, (unsigned)ci.cardType, (unsigned long)ci.sectorCount, (unsigned long)ci.freeClusters, (unsigned long)ci.sckHz);
      Serial.println(b);
    }
  }
  const uint32_t sizes[] = {256, 2048, 10240, 262144};
  const uint32_t clocks[] = {100000, 400000, 1000000};
  for (size_t c = 0; c < 3; c++) for (size_t s = 0; s < 4; s++) sweepOne(sizes[s], clocks[c]);
  // 64 KB CRC oracle at 400k + 1M (DoD hash D660AF09)
  sweepOne(65536, 400000);
  sweepOne(65536, 1000000);
  legacyBattery(100000);
  legacyBattery(400000);
  legacyBattery(1000000);
  Serial.println("=== SWEEP DONE ===");
  Serial.println("ESP.getFreeHeap="); Serial.print(ESP.getFreeHeap());
}

void loop() {}




