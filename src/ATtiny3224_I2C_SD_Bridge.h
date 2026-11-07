#ifndef I2C_SDBRIDGE_H
#define I2C_SDBRIDGE_H
// I2C_SDBridge.h — public header. M1: protocol core (normal build).
// Transport + STATUS, open/write/close/read, flow-paced (PACE_FLOW) write.
// Legacy queries + dirs + listDir + timeout/error-table/bus-recovery land in M2.
#include <Arduino.h>
#include "protocol.h"
#include "I2C_SDBridge_Config.h"

#if defined(Tinyi2cStorage)
#include <TinyWireM.h>
#else
#include <Wire.h>
#endif

// Bridge error enum (M1: Wire codes normalized to these; see PHASE3.md §3.3).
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
  I2CSDBridge();
  bool begin(uint8_t address = I2CSDBRIDGE_DEFAULT_ADDRESS, uint32_t clockHz = 400000);
  void setPollInterval(uint16_t ms);

  // Transport (M1, used by tests/advanced use).
  bool readStatus(StatusFrame &out);
  int waitForOpComplete(uint8_t doneBefore, uint32_t timeoutMs = I2CSDBRIDGE_OP_TIMEOUT_MS);
  bool waitForCommitted(uint32_t target, uint32_t timeoutMs = I2CSDBRIDGE_COMMIT_TIMEOUT_MS);

  // Async file core (M1).
  bool openWrite(const char *path);
  bool openRead(const char *path);
  size_t write(const uint8_t *buf, size_t len);
  size_t read(uint8_t *buf, size_t len);
  bool sync();
  bool close();

  BridgeError lastError() const;
  bool fileOpen() const;

 private:
  uint8_t  _addr;
  uint32_t _sclHz;
  uint16_t _pollMs;
  uint16_t _flowPollMs;
  BridgeError _lastError;
  bool _fileOpen;
  bool _readStarted;
  bool _wireBegun;
  uint8_t _wireErrLast;
  uint32_t _baseWritten;
  uint32_t _written;

  uint8_t sendCmd(uint8_t cmd, const uint8_t *data, size_t len, bool stop);
  size_t receiveBytes(uint8_t *buf, size_t len);
  uint32_t scaleTimeout(uint32_t base) const;
  BridgeError normalizeWire(uint8_t wireErr) const;
  bool barrierCloseFlush();
  bool pushWriteBlock(const uint8_t *data, size_t len);
};

// Plain state — no vtable, no Stream (library rule §4).
// Single-file bridge: openFile() returns this handle (one open file at a time).
struct BridgeFile {
  uint8_t  open;
  uint8_t  error;
  uint16_t len;
  int8_t   dummy;  // alignment padding to keep layout stable
  I2CSDBridge *bridge;
};
typedef BridgeFile File;

extern "C" {
File *openFile(I2CSDBridge *b, const char *path, const char *mode);  // "r" | "w"
size_t fileWrite(File *f, const uint8_t *buf, size_t len);
size_t fileRead(File *f, uint8_t *buf, size_t len);
bool fileSync(File *f);
bool fileClose(File *f);
}

#endif  // I2C_SDBRIDGE_H
