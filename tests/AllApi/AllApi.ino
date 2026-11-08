// AllApi.ino — kitchen-sink that references every library API for size comparison.
#include <ATtiny3224_I2C_SD_Bridge.h>
#include <Wire.h>
I2CSDBridge bridge;
static DirEntry ent[8];
void setup() {
  Serial.begin(115200);
  Wire.begin();
  bridge.begin(0x6E, 400000);
  char v[24]; bridge.version(v, 24);
  bridge.temperatureK();
  bridge.adcPA5();
  CardInfo ci; bridge.cardInfo(&ci);
  bridge.setClockTime(26, 1, 1, 0, 0, 0);
  bridge.mkdir("/A"); bridge.rmdir("/A");
  bridge.remove("/A");
  bridge.listDir("/", ent, 8);
  bridge.reboot();
  bridge.format(0);
  bridge.exists("/A");
  bridge.fileSize("/A");
  bridge.isDirectory("/A");
  bridge.setPollInterval(10);
  StatusFrame st; bridge.readStatus(st);
  bridge.waitForOpComplete(0, 1000);
  bridge.waitForCommitted(0, 1000);
}
void loop() {}
