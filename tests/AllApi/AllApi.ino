// AllApi.ino — kitchen-sink that references every library API for size comparison.
#include <I2C_microSD_Expansion.h>
#include <Wire.h>
I2CmicroSD module;
static DirEntry ent[8];
void setup() {
  Serial.begin(115200);
  Wire.begin();
  module.begin(0x6E, 400000);
  char v[24]; module.version(v, 24);
  module.temperatureK();
  module.adcPA5();
  CardInfo ci; module.cardInfo(&ci);
  module.setClockTime(26, 1, 1, 0, 0, 0);
  module.mkdir("/A"); module.rmdir("/A");
  module.remove("/A");
  module.listDir("/", ent, 8);
  module.reboot();
  module.format(0);
  module.exists("/A");
  module.fileSize("/A");
  module.isDirectory("/A");
  module.setPollInterval(10);
  StatusFrame st; module.readStatus(st);
  module.waitForOpComplete(0, 1000);
  module.waitForCommitted(0, 1000);
}
void loop() {}




