#ifndef I2C_MICROSD_EXPANSION_H
#define I2C_MICROSD_EXPANSION_H
// I2C_microSD_Expansion.h — public header for the I²C microSD Expansion
// Arduino host library. Zero heap, fixed buffers, no String, no Serial.
// One open file at a time by design.
#include <Arduino.h>
#include "protocol.h"
#include "I2C_microSD_Expansion_Config.h"

#if defined(Tinyi2cStorage)
#include <TinyWireM.h>
#else
#include <Wire.h>
#endif

// Card/volume snapshot returned by cardInfo().
typedef CardInfoFrame CardInfo;

// Normalized error codes returned by lastError().
typedef enum {
  MODULE_OK = 0,          // No error
  MODULE_NO_MODULE,       // module not responding on I2C
  MODULE_NO_FILE,         // No file open for read/write
  MODULE_OPEN_FAIL,       // File open was rejected
  MODULE_CARD_ERR,        // SD card or filesystem error
  MODULE_QUEUE_FULL,      // module request queue full
  MODULE_INVALID,         // Invalid argument (bad path, etc.)
  MODULE_OVERFLOW,        // module RX buffers full
  MODULE_TIMEOUT          // Operation timed out
} ModuleError;

// Main host class. One instance per module on the I2C bus.
class I2CmicroSD {
 public:
  I2CmicroSD();

  // Probe the module at the given I2C address and clock speed.
  // Returns true when the module answers STATUS.
  bool begin(uint8_t address = I2CMICROSD_DEFAULT_ADDRESS, uint32_t clockHz = 400000);
  void setPollInterval(uint16_t ms);

  // ---- Low-level transport (advanced use) ----
  bool readStatus(StatusFrame &out);
  int waitForOpComplete(uint8_t doneBefore, uint32_t timeoutMs = I2CMICROSD_OP_TIMEOUT_MS);
  bool waitForCommitted(uint32_t target, uint32_t timeoutMs = I2CMICROSD_COMMIT_TIMEOUT_MS);

  // ---- Async file core ----
  bool openWrite(const char *path);   // create/truncate and open for write
  bool openRead(const char *path);    // open for read
  bool openAppend(const char *path);  // open for append (atomic per chunk)
  size_t write(const uint8_t *buf, size_t len);
  size_t read(uint8_t *buf, size_t len);
  bool sync();                        // wait until all writes are committed to card
  bool close();                       // close the open file

  // ---- Directory and query operations ----
#ifndef I2CSDMODULE_MINIMAL
  bool mkdir(const char *path);       // create directory
  bool rmdir(const char *path);       // remove empty directory
  bool remove(const char *path);      // delete file
#endif
  bool exists(const char *path);      // true if path exists
  uint32_t fileSize(const char *path); // size in bytes, 0 if not found

#if !defined(Tinyi2cStorage) && !defined(I2CSDMODULE_MINIMAL)
  bool isDirectory(const char *path);                 // true if path is a dir
  uint8_t listDir(const char *path, DirEntry *out, uint8_t outCap); // list dir
  uint8_t version(char *buf, uint8_t buflen);         // module version string
  uint16_t temperatureK();                            // die temperature raw
  uint16_t adcPA5();                                  // PA5 ADC raw (0xFFFF = n/a)
  bool cardInfo(CardInfo *out);                       // card/volume snapshot
  void setClockTime(uint8_t y, uint8_t mo, uint8_t d, uint8_t h, uint8_t mi, uint8_t s);
  void reboot();                                      // reboot the module
  bool format(uint8_t mode = 0);                      // format card (destructive)
#elif defined(I2CSDMODULE_MINIMAL)
  bool isDirectory(const char *path);
#endif

  // ---- NeoPixel (WS2812B) output ----
  // The module bit-bangs a data pin to drive a WS2812B strip. Frames are
  // pushed as raw GRB bytes (one byte per channel, green first).
  bool bitbangSetMode(uint8_t pin);                                  // CMD_BITBANG_SET_MODE
  bool bitbangBuffer(uint16_t offset, const uint8_t *data, uint8_t len); // CMD_BITBANG_BUFFER
  bool bitbangExecute(uint8_t profile);                              // CMD_BITBANG_EXECUTE
  void bitbangClear();                                               // CMD_BITBANG_CLEAR
  // Convenience: push a whole GRB frame and latch it in one call.
  bool showNeoPixels(uint8_t pin, const uint8_t *grb, uint16_t pixelCount);
  // Expansion-pin control (digital out / PWM on the module's spare pins).
  bool setPinMode(uint8_t pin, uint8_t mode);
  bool writePin(uint8_t pin, uint8_t value);

  ModuleError lastError() const;
  bool fileOpen() const;

 private:
  uint8_t  _addr;
  uint32_t _sclHz;
  uint16_t _pollMs;
  uint16_t _flowPollMs;
  ModuleError _lastError;
  bool _fileOpen;
  bool _appendMode;
  bool _readStarted;
  bool _wireBegun;
  uint8_t _wireErrLast;
  uint32_t _baseWritten;
  uint32_t _written;
  uint32_t _lastActiveMs;
  char _appendPath[I2CMICROSD_PATH_MAX];

  uint8_t sendCmd(uint8_t cmd, const uint8_t *data, size_t len, bool stop);
  size_t receiveBytes(uint8_t *buf, size_t len);
  uint32_t scaleTimeout(uint32_t base) const;
  ModuleError normalizeWire(uint8_t wireErr) const;
  bool barrierCloseFlush();
  void barrierIfGap();
  bool pushWriteBlock(const uint8_t *data, size_t len);
  bool submitFilename(const char *path);
  int legacyOp(uint8_t cmd, const char *path, uint32_t *resultOut);
  bool validPath(const char *path);
  bool appendChunk(const uint8_t *data, size_t len);
};

// File handle returned by openFile(). One open file at a time.
struct ModuleFile {
  uint8_t  open;
  uint8_t  error;
  uint8_t  mode;  // 0 = "r", 1 = "w", 2 = "a"
  uint8_t  _pad;
  uint16_t len;
  int8_t   dummy;  // alignment padding
  I2CmicroSD *module;
};
typedef ModuleFile File;

// C-style file API (mirrors Arduino File pattern).
extern "C" {
File *openFile(I2CmicroSD *b, const char *path, const char *mode);  // "r" | "w" | "a"
size_t fileWrite(File *f, const uint8_t *buf, size_t len);
size_t fileRead(File *f, uint8_t *buf, size_t len);
bool fileSync(File *f);
bool fileClose(File *f);
}

#endif  // I2C_MICROSD_EXPANSION_H


