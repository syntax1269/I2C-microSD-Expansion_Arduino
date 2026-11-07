#ifndef I2C_SDBRIDGE_H
#define I2C_SDBRIDGE_H
// I2C_SDBridge.h — public header. M0: stub (headers only, no logic).
// M1+ implements transport/STATUS/open/write/close/read per PHASE3.md §4-§5.
#include <Arduino.h>
#include "protocol.h"
#include "I2C_SDBridge_Config.h"

#if defined(Tinyi2cStorage)
#include <TinyWireM.h>
#else
#include <Wire.h>
#endif

// Bridge error enum (normalized Wire codes land here in M2; see PHASE3.md §3.3).
typedef enum {
  BRIDGE_OK = 0,
  BRIDGE_NO_BRIDGE,
  BRIDGE_NO_FILE,
  BRIDGE_OPEN_FAIL,
  BRIDGE_CARD_ERR,
  BRIDGE_QUEUE_FULL,
  BRIDGE_INVALID,
  BRIDGE_OVERFLOW,
  BRIDGE_TIMEOUT
} BridgeError;

class I2CSDBridge {
 public:
  // M1: bool begin(uint8_t address = I2CSDBRIDGE_DEFAULT_ADDRESS, uint32_t clockHz = 400000);
  // M2: mkdir/rmdir/remove/exists/isDirectory/fileSize/listDir/version/temperatureK/adcPA5/cardInfo/setClockTime/reboot/format
  // M0: stub only — no methods yet.
};

// Plain state — no vtable, no Stream (library rule §4).
struct BridgeFile {
  uint8_t  open;
  uint8_t  error;
  uint16_t len;
  int8_t   dummy;  // alignment padding to keep layout stable
};
typedef BridgeFile File;

#endif  // I2C_SDBRIDGE_H
