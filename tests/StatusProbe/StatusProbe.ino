// StatusProbe.ino — M1 test: STATUS byte-for-byte vs harness astatus.
// Prints rev/state/opDone/result matching ESP32 harness `astatus` format.
#include <ATtiny3224_I2C_SD_Bridge.h>
#include <Wire.h>

I2CSDBridge bridge;

void setup() {
  Serial.begin(115200);
  // Library begin() owns Wire.begin() (+ setClock). ESP32 defaults to SDA21/SCL22.
  Wire.begin(); // sketch owns pins: custom boards use Wire.begin(sda,scl)
  if (!bridge.begin(0x6E, 1000000)) {
    Serial.println(F("StatusProbe: begin FAILED (no bridge @0x6E)"));
    return;
  }
  Serial.println(F("StatusProbe: begin OK @ 1 MHz"));
}

void loop() {
  StatusFrame st;
  if (bridge.readStatus(st)) {
    char b[96];
    snprintf(b, sizeof(b),
             "rev=%u state=%u opDone=%u error=%u rxFree=%u txAvail=%u result=%lu",
             (unsigned)st.rev, (unsigned)st.state, (unsigned)st.opDone,
             (unsigned)st.error, (unsigned)st.rxFree, (unsigned)st.txAvail,
             (unsigned long)st.result);
    Serial.println(b);
  } else {
    Serial.println(F("STATUS read FAILED"));
  }
  delay(500);
}
