// StatusProbe.ino — M1 test: STATUS byte-for-byte vs harness astatus.
// Prints rev/state/opDone/result matching ESP32 harness `astatus` format.
#include <I2C_microSD_Expansion.h>
#include <Wire.h>

I2CmicroSD module;

void setup() {
  Serial.begin(115200);
  // Library begin() owns Wire.begin() (+ setClock). ESP32 defaults to SDA21/SCL22.
  Wire.begin(); // sketch owns pins: custom boards use Wire.begin(sda,scl)
  if (!module.begin(0x6E, 1000000)) {
    Serial.println(F("StatusProbe: begin FAILED (no module @0x6E)"));
    return;
  }
  Serial.println(F("StatusProbe: begin OK @ 1 MHz"));
}

void loop() {
  StatusFrame st;
  if (module.readStatus(st)) {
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




