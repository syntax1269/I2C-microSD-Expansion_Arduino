// QuickStart — write a file, read it back. Nothing else.
// Wire: SDA, SCL, GND, and 3.3 V or 5 V to the module.

#include <Wire.h>
#include <I2C_microSD_Expansion.h>

I2CmicroSD microSDexp;

void setup() {
  Serial.begin(115200);
  Wire.begin();
  if (!microSDexp.begin()) {              // finds the module automatically
    Serial.println(F("module not found"));
    return;
  }

  MicroSDExpFile *f = openFile(&microSDexp, "HELLO.TXT", "w");
  if (f) {
    const char msg[] = "Hello from I2C microSD Expansion!";
    fileWrite(f, (const uint8_t *)msg, sizeof(msg) - 1);
    fileClose(f);
  }

  f = openFile(&microSDexp, "HELLO.TXT", "r");
  if (f) {
    uint8_t buf[64];
    size_t n = fileRead(f, buf, sizeof(buf) - 1);
    buf[n] = 0;
    Serial.println((char *)buf);
    fileClose(f);
  }
}

void loop() {}
