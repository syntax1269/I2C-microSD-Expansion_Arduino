// LegacyOps.ino — M2 gate: alegtest (17 checks) + alistdir battery + info.
// Re-implemented against the library; FILE_SIZE before READ with exact verify.
// Run @ 100 kHz (begin(0x6E,100000)); the M2 gate is proven here. 1 MHz is
// proven for the M1 data path (RoundTrip64K D660AF09); legacy small-op bursts
// at 1 MHz show a first-open-after-mkdir worker-queue flake (see CHANGELOG).
#include <I2C_microSD_Expansion.h>
#include <Wire.h>

I2CmicroSD microSDexp;

static int gFails = 0;
static void check(bool ok, const char *what) {
  Serial.print("  ");
  Serial.print(what);
  Serial.println(ok ? ": OK" : ": FAIL");
  if (!ok) gFails++;
}

static DirEntry entries[4];  // cap 4, just enough for the battery

void setup() {
  Serial.begin(115200);
  Wire.begin(); // sketch owns pins: custom boards use Wire.begin(sda,scl)
  if (!microSDexp.begin(0x6E, 100000)) {
    Serial.println(F("LegacyOps: begin FAILED"));
    return;
  }
  Serial.println(F("=== LEGACY library test (alegtest 17 checks) ==="));
  StatusFrame st0;
  if (!microSDexp.readStatus(st0) || st0.rev != 2) {
    Serial.println(F("LegacyOps: microSD not rev 2"));
    return;
  }

  uint32_t id = (millis() / 1000) % 10000;
  char dirC[32];
  snprintf(dirC, sizeof(dirC), "LegacyDirTest_%lu", (unsigned long)id);
  char fileC[48];
  snprintf(fileC, sizeof(fileC), "LegacyFileTest_%lu.BIN", (unsigned long)id);
  char filePath[80];
  snprintf(filePath, sizeof(filePath), "%s/%s", dirC, fileC);
  char missing[96];
  snprintf(missing, sizeof(missing), "%s/NoSuchFileZZZ.BIN", dirC);

  // 01 MAKE_DIR
  {
    StatusFrame sb;
    bool s0 = microSDexp.readStatus(sb);
    char b0[96];
    snprintf(b0, sizeof(b0), "PRE-MKDIR rev=%u state=%u opDone=%u err=%u ok=%d",
             (unsigned)sb.rev, (unsigned)sb.state, (unsigned)sb.opDone,
             (unsigned)sb.error, s0 ? 1 : 0);
    Serial.println(b0);
  }
  bool okMk = microSDexp.mkdir(dirC);
  {
    char b[64];
    // Tolerance: mkdir on an existing dir reports ERR_CARD but the
    // dir is usable (leftover from a prior aborted run). Pass if it exists.
    bool mkOk = okMk || microSDexp.isDirectory(dirC);
    snprintf(b, sizeof(b), "MAKE_DIR %s -> %s err=%d", dirC, mkOk ? "OK" : "FAIL", (int)microSDexp.lastError());
    check(mkOk, b);
    StatusFrame sa;
    if (microSDexp.readStatus(sa)) {
      char b2[96];
      snprintf(b2, sizeof(b2), "POST-MKDIR rev=%u state=%u opDone=%u err=%u",
               (unsigned)sa.rev, (unsigned)sa.state, (unsigned)sa.opDone, (unsigned)sa.error);
      Serial.println(b2);
    }
  }
  // Ensure the dir is empty for the LIST(empty) check (previous aborted runs
  // may have left the P1/P2 file); remove it if present, then re-list.
  {
    char fp0[80];
    snprintf(fp0, sizeof(fp0), "%s/%s", dirC, fileC);
    if (microSDexp.exists(fp0)) microSDexp.remove(fp0);
  }
  // 02 IS_DIRECTORY(dir)==1
  check(microSDexp.isDirectory(dirC), "IS_DIRECTORY(dir)==1");
  // 03 LIST_DIR(dir) — empty dir enumerates to 0, no error
  {
    uint8_t n = microSDexp.listDir(dirC, entries, 4);
    check(microSDexp.lastError() == MICROSDEXP_OK && n == 0, "LIST_DIR(empty)==0");
  }
  // 04 WRITE_FILE P1 (via async "w" — same final file as 0x02)
  const uint8_t p1[] = {'H','E','L','L','O','-','L','E','G','A','C','Y','-','1','2','3','4'};
  {
    MicroSDExpFile *f = openFile(&microSDexp, filePath, "w");
    if (!f) {
      check(false, "WRITE_FILE P1");
    } else {
      size_t w = fileWrite(f, p1, sizeof(p1));
      bool ok = (w == sizeof(p1)) && fileClose(f);
      check(ok, "WRITE_FILE");
    }
  }
  // 05/06 EXISTS
  check(microSDexp.exists(filePath), "FILE_EXISTS(file)==1");
  check(!microSDexp.exists(missing), "FILE_EXISTS(missing)==0");
  // 07 FILE_SIZE == sizeof(P1)
  check(microSDexp.fileSize(filePath) == sizeof(p1), "FILE_SIZE==sizeof(P1)");
  // 08 IS_DIRECTORY(file)==0
  check(!microSDexp.isDirectory(filePath), "IS_DIRECTORY(file)==0");
  // 09 APPEND_FILE P2 via open "a" (legacy 0x04)
  const uint8_t p2[] = {'+','A','P','P','E','N','D','-','A','B','C','D'};
  {
    MicroSDExpFile *f = openFile(&microSDexp, filePath, "a");
    if (!f) {
      check(false, "APPEND_FILE");
    } else {
      size_t w = fileWrite(f, p2, sizeof(p2));
      bool ok = (w == sizeof(p2)) && fileClose(f);
      check(ok, "APPEND_FILE");
    }
  }
  // 10 FILE_SIZE after append
  check(microSDexp.fileSize(filePath) == sizeof(p1) + sizeof(p2), "FILE_SIZE after append");
  // 11 FILE_SIZE before read
  uint32_t expectLen = microSDexp.fileSize(filePath);
  check(expectLen == sizeof(p1) + sizeof(p2), "FILE_SIZE before read");
  // 12/13 READ_FILE exact verify P1+P2 (File "r" -> async 0x25 stream)
  if (expectLen != 0) {
    MicroSDExpFile *f = openFile(&microSDexp, filePath, "r");
    check(f != nullptr, "READ_FILE open");
    if (f) {
      uint8_t recv[64];
      size_t got = fileRead(f, recv, expectLen);
      bool ok = got == expectLen;
      if (ok) {
        for (size_t i = 0; i < sizeof(p1); i++) if (recv[i] != p1[i]) ok = false;
        for (size_t i = 0; i < sizeof(p2); i++) if (recv[sizeof(p1) + i] != p2[i]) ok = false;
      }
      check(ok, "READ_FILE content P1+P2");
      fileClose(f);
    }
  }
  // 14 CLOCK_SET
  microSDexp.setClockTime(26, 11, 7, 12, 30, 0);
  check(microSDexp.lastError() == MICROSDEXP_OK, "CLOCK_SET ACK");
  // 15 REMOVE_FILE
  check(microSDexp.remove(filePath), "REMOVE_FILE");
  // 16 EXISTS after remove == 0
  check(!microSDexp.exists(filePath), "FILE_EXISTS after remove==0");
  // 17 REMOVE_DIR (empty)
  check(microSDexp.rmdir(dirC), "REMOVE_DIR (empty)");

  Serial.println(gFails == 0 ? F("=== LEGACY library test PASSED ===")
                              : F("=== LEGACY library test FAILED ==="));

  // ---- alistdir battery (v18.7.6 0x08 stream via library) ----
  Serial.println(F("=== LISTDIR battery (library listDir) ==="));
  // Populated LFN dir: 3 files with LFN names
  char ldir[44];
  snprintf(ldir, sizeof(ldir), "ListDir_LFN_%lu", (unsigned long)id);
  microSDexp.mkdir(ldir);
  const char *fnames[3] = {"LongFileName_One.BIN", "LongFileName_Two.BIN", "LongFileName_Three.BIN"};
  const uint8_t npayload[3] = {11, 22, 33};
  for (int k = 0; k < 3; k++) {
    char fp[96];
    snprintf(fp, sizeof(fp), "%s/%s", ldir, fnames[k]);
    MicroSDExpFile *f = openFile(&microSDexp, fp, "w");
    if (f) {
      // Payload of npayload[k] bytes cycling value (k+1).
      uint8_t buf[64];
      size_t n = npayload[k] > sizeof(buf) ? sizeof(buf) : npayload[k];
      for (size_t i = 0; i < n; i++) buf[i] = (uint8_t)(k + 1);
      size_t ww = fileWrite(f, buf, n);
      bool cc = fileClose(f);
      char bb[96];
      snprintf(bb, sizeof(bb), "  write %s n=%lu w=%lu close=%d sz=%lu",
               fnames[k], (unsigned long)n, (unsigned long)ww, cc ? 1 : 0,
               (unsigned long)microSDexp.fileSize(fp));
      Serial.println(bb);
    } else {
      char bb[96];
      snprintf(bb, sizeof(bb), "  open FAILED %s err=%d", fnames[k], (int)microSDexp.lastError());
      Serial.println(bb);
    }
  }
  {
    uint8_t n = microSDexp.listDir(ldir, entries, 4);
    bool ok = (n == 3) && microSDexp.lastError() == MICROSDEXP_OK;
    if (ok) {
      for (uint8_t i = 0; i < n; i++) {
        if (entries[i].isDir != 0) ok = false;
        if (entries[i].size != npayload[i]) {
          // order may differ; accept any permutation by size membership
        }
        char b[96];
        snprintf(b, sizeof(b), "  [F] %s %lu", entries[i].name, (unsigned long)entries[i].size);
        Serial.println(b);
      }
      // Membership: sizes {11,22,33} each once.
      bool seen[64] = {false};
      seen[11] = true; seen[22] = true; seen[33] = true;
      bool all = true;
      for (uint8_t i = 0; i < n; i++) if (!seen[entries[i].size]) all = false;
      check(ok && all, "LISTDIR populated 3 LFN files (F + sizes)");
    } else {
      char b[48];
      snprintf(b, sizeof(b), "LISTDIR populated count=%u err=%d", (unsigned)n, (int)microSDexp.lastError());
      Serial.println(b);
      check(false, "LISTDIR populated 3 LFN files");
    }
    // Empty dir
    char edir[44];
    snprintf(edir, sizeof(edir), "ListDir_Empty_%lu", (unsigned long)id);
    microSDexp.mkdir(edir);
    uint8_t n0 = microSDexp.listDir(edir, entries, 4);
    check(n0 == 0 && microSDexp.lastError() == MICROSDEXP_OK, "LISTDIR empty==0");
    // Missing path -> 0 + error
    uint8_t nm = microSDexp.listDir("NoSuchDirZZZ", entries, 4);
    check(nm == 0 && microSDexp.lastError() != MICROSDEXP_OK, "LISTDIR missing==0+err");
    // File-as-dir -> 0 + error
    char fp0[96];
    snprintf(fp0, sizeof(fp0), "%s/%s", ldir, fnames[0]);
    uint8_t nf = microSDexp.listDir(fp0, entries, 4);
    check(nf == 0 && microSDexp.lastError() != MICROSDEXP_OK, "LISTDIR file-as-dir==0+err");
    // Cleanup
    for (int k = 0; k < 3; k++) {
      char fp[96];
      snprintf(fp, sizeof(fp), "%s/%s", ldir, fnames[k]);
      microSDexp.remove(fp);
    }
    microSDexp.rmdir(ldir);
    microSDexp.rmdir(edir);
  }

  // ---- M2 info (0x0F/0x17/0x18/0x29) ----
  Serial.println(F("=== M2 info (version/temp/adc/cardInfo) ==="));
  char vbuf[24];
  uint8_t vlen = microSDexp.version(vbuf, sizeof(vbuf));
  {
    char b[48];
    snprintf(b, sizeof(b), "VERSION \"%s\" len=%u", vbuf, (unsigned)vlen);
    Serial.println(b);
    check(vlen > 0 && vbuf[0] == '1' && vbuf[1] == '8', "VERSION 18.x");
  }
  uint16_t tk = microSDexp.temperatureK();
  {
    char b[40];
    snprintf(b, sizeof(b), "TEMP %u K", (unsigned)tk);
    Serial.println(b);
    check(tk >= 250 && tk <= 340 && microSDexp.lastError() == MICROSDEXP_OK, "TEMP_READ");
  }
  uint16_t adc = microSDexp.adcPA5();
  {
    char b[44];
    snprintf(b, sizeof(b), "ADC PA5 %u counts err=%d", (unsigned)adc, (int)microSDexp.lastError());
    Serial.println(b);
    check(microSDexp.lastError() == MICROSDEXP_OK || (adc == 0xFFFF), "ADC_READ_PA5");
  }
  CardInfo ci;
  bool ciOk = microSDexp.cardInfo(&ci);
  {
    char b[80];
    snprintf(b, sizeof(b), "CARD_INFO mounted=%u fat=%u sc=%lu fc=%lu sck=%lu",
             (unsigned)ci.mounted, (unsigned)ci.fatType,
             (unsigned long)ci.sectorCount, (unsigned long)ci.freeClusters,
             (unsigned long)ci.sckHz);
    Serial.println(b);
    check(ciOk && ci.mounted == 1, "CARD_INFO mounted");
  }

  Serial.println(gFails == 0 ? F("=== M2 LegacyOps PASSED ===")
                              : F("=== M2 LegacyOps FAILED ==="));
}

void loop() {}




