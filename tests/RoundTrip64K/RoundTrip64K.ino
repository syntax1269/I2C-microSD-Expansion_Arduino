// RoundTrip64K.ino — M1 gate: 64 KB deterministic round-trip, CRC32 must equal D660AF09.
// Image: b[i] = (i*7+3)&0xFF (reference pattern). Streamed in 64 B chunks (no 64 KB buffer).
#include <I2C_microSD_Expansion.h>
#include <Wire.h>

I2CmicroSD microSDexp;

static uint32_t crc32_begin() {
  return 0xFFFFFFFFUL;
}

static uint32_t crc32_update(uint32_t crc, const uint8_t *data, size_t len) {
  // Bitwise IEEE-754 CRC32 (no 1 KB table): keeps the Uno under the RAM budget.
  for (size_t i = 0; i < len; i++) {
    crc ^= (uint32_t)data[i];
    for (int k = 0; k < 8; k++) {
      crc = (crc & 1) ? (0xEDB88320UL ^ (crc >> 1)) : (crc >> 1);
    }
  }
  return crc;
}

static uint32_t crc32_end(uint32_t crc) {
  return crc ^ 0xFFFFFFFFUL;
}

void setup() {
  Serial.begin(115200);
  // Library begin() owns Wire.begin() (+ setClock). ESP32 defaults to SDA21/SCL22.
  Wire.begin(); // sketch owns pins: custom boards use Wire.begin(sda,scl)
  if (!microSDexp.begin(0x6E, 1000000)) {
    Serial.println(F("RoundTrip64K: begin FAILED"));
    return;
  }

  const uint32_t kBytes = 65536;
  const char *path = "LibRT64K.BIN";

  // ---- WRITE ----
  if (!microSDexp.openWrite(path)) {
    Serial.println(F("RoundTrip64K: OPEN_WRITE FAILED"));
    return;
  }
  uint32_t sent = 0;
  uint32_t t0 = millis();
  uint8_t chunk[64];
  while (sent < kBytes) {
    size_t n = (kBytes - sent) > sizeof(chunk) ? sizeof(chunk) : (kBytes - sent);
    for (size_t i = 0; i < n; i++) chunk[i] = (uint8_t)(((sent + i) * 7 + 3) & 0xFF);
    size_t w = microSDexp.write(chunk, n);
    if (w != n) {
      char b[72];
      snprintf(b, sizeof(b), "RoundTrip64K: WRITE short at %lu (%lu/%lu)",
               (unsigned long)sent, (unsigned long)w, (unsigned long)n);
      Serial.println(b);
      return;
    }
    sent += (uint32_t)n;
  }
  uint32_t acceptMs = millis() - t0;
  // Wait for the 64 KB to be committed (result latch), then close.
  // microSDexp.sync() polls commit progress; timeout is clock-scaled.
  if (!microSDexp.sync()) {
    Serial.println(F("RoundTrip64K: sync/commit FAILED"));
    return;
  }
  if (!microSDexp.close()) {
    Serial.println(F("RoundTrip64K: CLOSE FAILED"));
    return;
  }
  {
    char b[56];
    snprintf(b, sizeof(b), "RoundTrip64K: wrote %lu B in %lums",
             (unsigned long)kBytes, (unsigned long)acceptMs);
    Serial.println(b);
  }

  // ---- READ + CRC ----
  if (!microSDexp.openRead(path)) {
    Serial.println(F("RoundTrip64K: OPEN_READ FAILED"));
    return;
  }
  uint32_t c = crc32_begin();
  uint32_t received = 0;
  uint32_t mismatches = 0;
  uint32_t firstBad = 0xFFFFFFFFUL;
  uint8_t buf[128];
  uint32_t t1 = millis();
  bool sawEof = false;
  // Read until we have kBytes or the module says COMPLETE.
  while (received < kBytes && (millis() - t1) < 60000) {
    size_t want = (kBytes - received) > sizeof(buf) ? sizeof(buf) : (kBytes - received);
    size_t n = microSDexp.read(buf, want);
    if (n == 0) {
      StatusFrame st;
      if (microSDexp.readStatus(st) && st.state == MICROSDEXP_ST_COMPLETE) {
        sawEof = true;
        break;
      }
      delay(10);
      continue;
    }
    for (size_t i = 0; i < n; i++) {
      uint8_t expect = (uint8_t)(((received + i) * 7 + 3) & 0xFF);
      if (buf[i] != expect) {
        mismatches++;
        if (firstBad == 0xFFFFFFFFUL) firstBad = received + (uint32_t)i;
      }
    }
    c = crc32_update(c, buf, n);
    received += (uint32_t)n;
  }
  uint32_t actualHash = crc32_end(c);
  microSDexp.close();

  {
    char b[96];
    snprintf(b, sizeof(b), "RoundTrip64K: received=%lu mismatches=%lu firstBad=%lu eof=%d",
             (unsigned long)received, (unsigned long)mismatches,
             (unsigned long)firstBad, sawEof ? 1 : 0);
    Serial.println(b);
    snprintf(b, sizeof(b), "RoundTrip64K: hash=%08lX expected=D660AF09", (unsigned long)actualHash);
    Serial.println(b);
  }
  if (received == kBytes && mismatches == 0 && actualHash == 0xD660AF09UL) {
    Serial.println(F("RoundTrip64K: PASS"));
  } else {
    Serial.println(F("RoundTrip64K: FAIL"));
  }
}

void loop() {
  delay(100);
}




