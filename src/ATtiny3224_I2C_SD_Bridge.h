#ifndef I2C_SDBRIDGE_H
#define I2C_SDBRIDGE_H
// I2C_SDBridge.h — public header. M2: legacy queries + dirs + append + listDir.
// Async file core (M1) plus legacy family on the latch pattern (0x01 + cmd,
// STATUS.result read after completion — v18.7.3). Requires firmware >= 18.7.6.
#include <Arduino.h>
#include "protocol.h"
#include "I2C_SDBridge_Config.h"

#if defined(Tinyi2cStorage)
#include <TinyWireM.h>
#else
#include <Wire.h>
#endif

// Spec alias (PHASE3.md §4): CardInfo == CardInfoFrame on the wire.
typedef CardInfoFrame CardInfo;

// Bridge error enum (normalized Wire codes + STATUS.error; §3.3).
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

  // Async file core (M1) + append (M2).
  bool openWrite(const char *path);
  bool openRead(const char *path);
  bool openAppend(const char *path);
  size_t write(const uint8_t *buf, size_t len);
  size_t read(uint8_t *buf, size_t len);
  bool sync();
  bool close();

  // Legacy queries + dirs (M2). BRIDGE_MINIMAL keeps only exists/fileSize/
  // isDirectory; mkdir/rmdir/remove are culled in that build (Tiny keeps them).
#ifndef BRIDGE_MINIMAL
  bool mkdir(const char *path);
  bool rmdir(const char *path);
  bool remove(const char *path);
#endif
  bool exists(const char *path);
  uint32_t fileSize(const char *path);
#if !defined(Tinyi2cStorage) && !defined(BRIDGE_MINIMAL)
  bool isDirectory(const char *path);
  uint8_t listDir(const char *path, DirEntry *out, uint8_t outCap);
  uint8_t version(char *buf, uint8_t buflen);
  uint16_t temperatureK();
  uint16_t adcPA5();
  bool cardInfo(CardInfo *out);
  void setClockTime(uint8_t y, uint8_t mo, uint8_t d, uint8_t h, uint8_t mi, uint8_t s);
  void reboot();
  bool format(uint8_t mode = 0);
#elif defined(BRIDGE_MINIMAL)
  bool isDirectory(const char *path);
#endif

  BridgeError lastError() const;
  bool fileOpen() const;

 private:
  uint8_t  _addr;
  uint32_t _sclHz;
  uint16_t _pollMs;
  uint16_t _flowPollMs;
  BridgeError _lastError;
  bool _fileOpen;
  bool _appendMode;
  bool _readStarted;
  bool _wireBegun;
  uint8_t _wireErrLast;
  uint32_t _baseWritten;
  uint32_t _written;
  uint32_t _lastActiveMs;
  char _appendPath[I2CSDBRIDGE_PATH_MAX];

  uint8_t sendCmd(uint8_t cmd, const uint8_t *data, size_t len, bool stop);
  size_t receiveBytes(uint8_t *buf, size_t len);
  uint32_t scaleTimeout(uint32_t base) const;
  BridgeError normalizeWire(uint8_t wireErr) const;
  bool barrierCloseFlush();
  void barrierIfGap();
  bool pushWriteBlock(const uint8_t *data, size_t len);
  bool submitFilename(const char *path);
  int legacyOp(uint8_t cmd, const char *path, uint32_t *resultOut);
  bool validPath(const char *path);
  bool appendChunk(const uint8_t *data, size_t len);
};

// Plain state — no vtable, no Stream (library rule §4).
// Single-file bridge: openFile() returns this handle (one open file at a time).
struct BridgeFile {
  uint8_t  open;
  uint8_t  error;
  uint8_t  mode;  // 0 = "r", 1 = "w", 2 = "a"
  uint8_t  _pad;
  uint16_t len;
  int8_t   dummy;  // alignment padding to keep layout stable
  I2CSDBridge *bridge;
};
typedef BridgeFile File;

extern "C" {
File *openFile(I2CSDBridge *b, const char *path, const char *mode);  // "r" | "w" | "a"
size_t fileWrite(File *f, const uint8_t *buf, size_t len);
size_t fileRead(File *f, uint8_t *buf, size_t len);
bool fileSync(File *f);
bool fileClose(File *f);
}

#endif  // I2C_SDBRIDGE_H
