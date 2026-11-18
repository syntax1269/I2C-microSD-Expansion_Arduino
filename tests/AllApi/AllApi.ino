// AllApi.ino — kitchen-sink that references every library API for size comparison.
#include <I2C_microSD_Expansion.h>
#include <Wire.h>
I2CmicroSD microSDexp;
static DirEntry ent[8];
void setup() {
  Serial.begin(115200);
  Wire.begin();
  microSDexp.begin(0x6E, 400000);
  char v[24]; microSDexp.version(v, 24);
  microSDexp.temperatureK();
  microSDexp.adcPA5();
  CardInfo ci; microSDexp.cardInfo(&ci);
  microSDexp.setClockTime(26, 1, 1, 0, 0, 0);
  microSDexp.mkdir("/A"); microSDexp.rmdir("/A");
  microSDexp.remove("/A");
  microSDexp.listDir("/", ent, 8);
  microSDexp.reboot();
  microSDexp.format(0);
  microSDexp.exists("/A");
  microSDexp.fileSize("/A");
  microSDexp.isDirectory("/A");
  microSDexp.setPollInterval(10);
  StatusFrame st; microSDexp.readStatus(st);
  microSDexp.waitForOpComplete(0, 1000);
  microSDexp.waitForCommitted(0, 1000);
}
void loop() {}




