// SetClock.ino - set the module's date/time and read it back.
//
// The host can both write and read CMD_CLOCK (0x0E) on the current firmware.
// The module uses that value for FAT file timestamps, so setting it at startup
// makes newly created files show the correct date/time on a PC. It keeps
// advancing once set; call setClock() at boot (e.g. from a host RTC).
// On boot the module defaults to 2026-11-01 00:00:00.
//
// Full build only — setClock()/readClock() are compiled out in minimal and
// Tinyi2cStorage builds. Wire: SDA, SCL, GND, and 3.3 V or 5 V to the module.

#include <Wire.h>
#include <I2C_microSD_Expansion.h>

I2CmicroSD microSDexp;

// Fixed two-digit print, no String and no snprintf in the sketch.
static void print2(uint8_t v) {
  if (v < 10) Serial.print('0');
  Serial.print((unsigned int)v);
}

void setup() {
  Serial.begin(115200);
  while (!Serial) { delay(10); }
  Wire.begin();

  if (!microSDexp.begin(0x6E, 400000)) {
    Serial.println(F("SetClock: module not found"));
    return;
  }

  // A realistic date/time. Replace these constants with values from your
  // own RTC (or compile-time __DATE__/__TIME__) in a real application.
  const uint16_t year = 2026;
  const uint8_t month = 11, day = 22;
  const uint8_t hour = 9, minute = 30, second = 0;

  if (!microSDexp.setClock(year, month, day, hour, minute, second)) {
    Serial.print(F("SetClock: setClock() FAILED, error "));
    Serial.println((int)microSDexp.lastError());
    return;
  }
  Serial.println(F("SetClock: date/time written"));

  // Read back the same six bytes to verify them (year-2000 -> full year).
  uint16_t ry = 0;
  uint8_t rmo = 0, rd = 0, rh = 0, rmi = 0, rs = 0;
  if (microSDexp.readClock(&ry, &rmo, &rd, &rh, &rmi, &rs)) {
    Serial.print(F("SetClock: readClock() -> "));
    Serial.print(ry);
    Serial.print('-'); print2(rmo);
    Serial.print('-'); print2(rd);
    Serial.print(' '); print2(rh);
    Serial.print(':'); print2(rmi);
    Serial.print(':'); print2(rs);
    Serial.println();
  } else {
    Serial.print(F("SetClock: readClock() FAILED, error "));
    Serial.println((int)microSDexp.lastError());
  }

  // Create a file now: its FAT timestamp comes from the clock set above.
  if (microSDexp.openWrite("CLOCK.TXT")) {
    const char msg[] = "Written with the module's date/time\r\n";
    microSDexp.write((const uint8_t *)msg, sizeof(msg) - 1);
    microSDexp.close();
    Serial.println(F("SetClock: wrote CLOCK.TXT"));
  } else {
    Serial.println(F("SetClock: could not write CLOCK.TXT"));
  }

  // diagnostics() also prints a "Current Date/Time" row after "Module detected".
  microSDexp.diagnostics(Serial);
}

void loop() {}
