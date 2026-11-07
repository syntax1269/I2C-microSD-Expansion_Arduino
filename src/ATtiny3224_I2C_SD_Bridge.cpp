// ATtiny3224_I2C_SD_Bridge.cpp — M1 protocol core.
// Transport mirrors the ESP32 harness verbatim: repeated-START reads
// (endTransmission(false) + requestFrom), ACK!=committed (opDone/result
// latch), flow-paced writes (rxFree-guided, 0 NACKs), CLOSE_FLUSH barrier
// on open() after any gap, 5 s idle-flush recovery behind it (aabrupt).
// Zero heap, fixed buffers, LE via shifts (PHASE3.md §4).
#include "ATtiny3224_I2C_SD_Bridge.h"

#if defined(Tinyi2cStorage)
#define I2C_BUS TinyWireM
#else
#define I2C_BUS Wire
#endif

// Single active file handle (bridge is single-file; no heap).
static BridgeFile gActiveFile;

I2CSDBridge::I2CSDBridge()
    : _addr(I2CSDBRIDGE_DEFAULT_ADDRESS),
      _sclHz(0),
      _pollMs(I2CSDBRIDGE_POLL_MS),
      _flowPollMs(I2CSDBRIDGE_FLOW_POLL_MS),
      _lastError(BRIDGE_OK),
      _fileOpen(false),
      _readStarted(false),
      _wireBegun(false),
      _wireErrLast(0),
      _baseWritten(0),
      _written(0) {
}

void I2CSDBridge::setPollInterval(uint16_t ms) {
  _pollMs = ms;
}

BridgeError I2CSDBridge::lastError() const {
  return _lastError;
}

bool I2CSDBridge::fileOpen() const {
  return _fileOpen;
}

// ---- Transport ----------

uint8_t I2CSDBridge::sendCmd(uint8_t cmd, const uint8_t *data, size_t len, bool stop) {
  I2C_BUS.beginTransmission(_addr);
  I2C_BUS.write(cmd);
  for (size_t i = 0; i < len; i++) {
    I2C_BUS.write(data[i]);
  }
  uint8_t err = I2C_BUS.endTransmission(stop);
  _wireErrLast = err;
  _lastError = normalizeWire(err);
  return err;
}

size_t I2CSDBridge::receiveBytes(uint8_t *buf, size_t len) {
  size_t got = I2C_BUS.requestFrom((int)_addr, (int)len);
  size_t n = 0;
  while (I2C_BUS.available() && n < len && n < got) {
    buf[n++] = (uint8_t)I2C_BUS.read();
  }
  return n;
}

// Wire error normalization (PHASE3.md §3.3). AVR/Pico/SAMD/esp core codes:
// 0=OK, 1=data too long, 2=NACK address, 3=NACK data, 4=other, 5=bus timeout.
BridgeError I2CSDBridge::normalizeWire(uint8_t wireErr) const {
  switch (wireErr) {
    case 0:
      return BRIDGE_OK;
    case 2:
      return BRIDGE_NO_BRIDGE;  // NACK on address
    case 3:
      return BRIDGE_INVALID;    // NACK on data (command rejected / no space)
    case 1:
      return BRIDGE_OVERFLOW;   // data too long
    case 5:
      return BRIDGE_TIMEOUT;    // bus timeout
    case 4:
      return BRIDGE_CARD_ERR;   // other bus error
    default:
      return BRIDGE_CARD_ERR;
  }
}

// Timeout scaling (§3.3): base x 100000/sclHz, >=2x below 50 kHz Sm, cap 120 s.
uint32_t I2CSDBridge::scaleTimeout(uint32_t base) const {
  if (_sclHz == 0) return base;
  uint64_t scaled = (uint64_t)base * 100000UL / (uint64_t)_sclHz;
  if (_sclHz < 50000UL) {
    uint64_t dbl = (uint64_t)base << 1;
    if (scaled < dbl) scaled = dbl;
  }
  if (scaled > 120000UL) scaled = 120000UL;
  return (uint32_t)scaled;
}

bool I2CSDBridge::begin(uint8_t address, uint32_t clockHz) {
  _addr = address;
  _sclHz = clockHz;

  if (!_wireBegun) {
    I2C_BUS.begin();
    _wireBegun = true;
  }
  // Tiny: TinyWireM has no setClock in v1.1.4 (USI fixed); normal: use it.
#if !defined(Tinyi2cStorage)
  if (clockHz != 0) {
    I2C_BUS.setClock(clockHz);
  }
#endif

  // Bus-busy recovery stub (M1): 9 x dummy transactions. Full 9-clock + STOP
  // (USI equivalent in M4, per §3.3) is not expressible via Wire alone; the
  // address probe below absorbs the realistic stuck-bus case on ESP32.
  for (uint8_t i = 0; i < 9; i++) {
    I2C_BUS.beginTransmission(0x00);
    I2C_BUS.endTransmission(true);
  }

  // Address scan probe: configured address first, then 0x6A-0x6F (I2C_SET_ADDR
  // live range per wiring doc). Keeps sketches honest about the default 0x6E.
  StatusFrame st;
  if (readStatus(st)) {
    _lastError = BRIDGE_OK;
    return true;
  }
  for (uint8_t addr = 0x6A; addr <= 0x6F; addr++) {
    if (addr == address) continue;
    uint8_t saved = _addr;
    _addr = addr;
    if (readStatus(st)) {
      _addr = addr;
      _lastError = BRIDGE_OK;
      return true;
    }
    _addr = saved;
  }
  _lastError = BRIDGE_NO_BRIDGE;
  return false;
}

bool I2CSDBridge::readStatus(StatusFrame &out) {
  // Repeated-START: endTransmission(false) then requestFrom (never STOP
  // between command and read — bridge discards command on STOP, see fw v17).
  uint8_t err = sendCmd(BRIDGE_CMD_STATUS, nullptr, 0, false);
  if (err != 0) return false;
  uint8_t buf[12];
  size_t n = receiveBytes(buf, sizeof(buf));
  if (n < sizeof(buf)) return false;
  out.rev = buf[0];
  out.state = buf[1];
  out.opDone = buf[2];
  out.error = buf[3];
  out.rxFree = (uint16_t)buf[4] | ((uint16_t)buf[5] << 8);
  out.txAvail = (uint16_t)buf[6] | ((uint16_t)buf[7] << 8);
  out.result = (uint32_t)buf[8] | ((uint32_t)buf[9] << 8) |
               ((uint32_t)buf[10] << 16) | ((uint32_t)buf[11] << 24);
  return true;
}

int I2CSDBridge::waitForOpComplete(uint8_t doneBefore, uint32_t timeoutMs) {
  uint32_t start = millis();
  uint32_t limit = scaleTimeout(timeoutMs);
  while ((millis() - start) < limit) {
    StatusFrame st;
    if (!readStatus(st)) {
      delay(_pollMs);
      continue;
    }
    if (st.opDone != doneBefore) {
      _lastError = BRIDGE_OK;
      return (int)st.error;  // 0 = COMPLETE
    }
    delay(_pollMs);
  }
  _lastError = BRIDGE_TIMEOUT;
  return -1;
}

bool I2CSDBridge::waitForCommitted(uint32_t target, uint32_t timeoutMs) {
  uint32_t start = millis();
  uint32_t limit = scaleTimeout(timeoutMs);
  while ((millis() - start) < limit) {
    StatusFrame st;
    if (readStatus(st)) {
      if (st.state == BRIDGE_ST_ERROR) {
        _lastError = BRIDGE_CARD_ERR;
        return false;
      }
      if (st.result >= target) {
        return true;
      }
    }
    delay(_pollMs);
  }
  _lastError = BRIDGE_TIMEOUT;
  return false;
}

// ---- Async file core ----------

bool I2CSDBridge::barrierCloseFlush() {
  StatusFrame st;
  uint8_t db = readStatus(st) ? st.opDone : 0;
  uint8_t err = sendCmd(BRIDGE_CMD_CLOSE_FLUSH, nullptr, 0, true);
  if (err != 0) return false;
  return waitForOpComplete(db, I2CSDBRIDGE_OP_TIMEOUT_MS) == 0;
}

bool I2CSDBridge::openWrite(const char *path) {
  if (!path || path[0] == '\0') {
    _lastError = BRIDGE_INVALID;
    return false;
  }
  // Barrier first (aabrupt re-sync), then submit.
  (void)barrierCloseFlush();
  StatusFrame before;
  uint8_t doneBefore = readStatus(before) ? before.opDone : 0;

  I2C_BUS.beginTransmission(_addr);
  I2C_BUS.write(BRIDGE_CMD_OPEN_WRITE);
  size_t i = 0;
  while (path[i] != '\0' && i < (size_t)(I2CSDBRIDGE_PATH_MAX - 1)) {
    I2C_BUS.write((uint8_t)path[i]);
    i++;
  }
  I2C_BUS.write((uint8_t)0);  // NUL-terminated (firmware also terminates at STOP)
  uint8_t err = I2C_BUS.endTransmission(true);
  _wireErrLast = err;
  _lastError = normalizeWire(err);
  if (err != 0) {
    _fileOpen = false;
    return false;
  }

  int opErr = waitForOpComplete(doneBefore, I2CSDBRIDGE_OP_TIMEOUT_MS);
  if (opErr != 0 || opErr == -1) {
    _fileOpen = false;
    if (opErr == -1) _lastError = BRIDGE_TIMEOUT;
    else _lastError = BRIDGE_OPEN_FAIL;
    return false;
  }

  StatusFrame st;
  (void)readStatus(st);
  _baseWritten = st.result;
  _written = 0;
  _fileOpen = true;
  _readStarted = false;
  _lastError = BRIDGE_OK;
  return true;
}

bool I2CSDBridge::openRead(const char *path) {
  if (!path || path[0] == '\0') {
    _lastError = BRIDGE_INVALID;
    return false;
  }
  (void)barrierCloseFlush();
  StatusFrame before;
  uint8_t doneBefore = readStatus(before) ? before.opDone : 0;

  I2C_BUS.beginTransmission(_addr);
  I2C_BUS.write(BRIDGE_CMD_OPEN_READ);
  size_t i = 0;
  while (path[i] != '\0' && i < (size_t)(I2CSDBRIDGE_PATH_MAX - 1)) {
    I2C_BUS.write((uint8_t)path[i]);
    i++;
  }
  I2C_BUS.write((uint8_t)0);
  uint8_t err = I2C_BUS.endTransmission(true);
  _wireErrLast = err;
  _lastError = normalizeWire(err);
  if (err != 0) {
    _fileOpen = false;
    return false;
  }

  int opErr = waitForOpComplete(doneBefore, I2CSDBRIDGE_OP_TIMEOUT_MS);
  if (opErr != 0 || opErr == -1) {
    _fileOpen = false;
    if (opErr == -1) _lastError = BRIDGE_TIMEOUT;
    else _lastError = BRIDGE_OPEN_FAIL;
    return false;
  }

  // Start the stream (0x23 STOP-enqueued request, harness behaviour).
  uint8_t rerr = sendCmd(BRIDGE_CMD_READ, nullptr, 0, true);
  if (rerr != 0) {
    _lastError = BRIDGE_NO_FILE;
  }
  _readStarted = true;
  _fileOpen = true;
  _written = 0;
  (void)readStatus(before);
  _baseWritten = before.result;  // totalRead baseline; unused for reads
  _lastError = BRIDGE_OK;
  return true;
}

// Flow-paced push (PACE_FLOW verbatim): only when rxFree >= len, poll 2 ms
// while waiting, 0 blind sleeps. Harness: 400 attempts, 1 ms NACK retry.
bool I2CSDBridge::pushWriteBlock(const uint8_t *data, size_t len) {
  uint16_t maxAttempts = (_sclHz != 0 && _sclHz < 50000UL) ? 1200 : 400;
  for (uint16_t attempt = 0; attempt < maxAttempts; attempt++) {
    StatusFrame st;
    if (!readStatus(st)) {
      delay(_flowPollMs);
      continue;
    }
    if (st.state == BRIDGE_ST_ERROR) {
      _lastError = BRIDGE_CARD_ERR;
      return false;
    }
    if (st.rxFree < (uint16_t)len) {
      delay(_flowPollMs);
      continue;
    }
    uint8_t err = sendCmd(BRIDGE_CMD_WRITE, data, len, true);
    if (err == 0) return true;
    // rxFree said space but NACKed (split across buffers / worker claimed one):
    // count and re-check flow control instead of sleeping blind.
    delay(1);
  }
  _lastError = BRIDGE_TIMEOUT;
  return false;
}

size_t I2CSDBridge::write(const uint8_t *buf, size_t len) {
  if (!buf || len == 0 || !_fileOpen) {
    _lastError = BRIDGE_NO_FILE;
    return 0;
  }
  size_t off = 0;
  while (off < len) {
    size_t chunk = (len - off) > I2CSDBRIDGE_CHUNK_BYTES ? I2CSDBRIDGE_CHUNK_BYTES : (len - off);
    if (!pushWriteBlock(buf + off, chunk)) {
      _written += (uint32_t)off;
      return off;  // partial accept reported; caller syncs/closes
    }
    off += chunk;
  }
  _written += (uint32_t)off;
  _lastError = BRIDGE_OK;
  return off;
}

// Drain loop (harness verbatim): STATUS -> txAvail -> repeated-START drain.
// Ends on requested length, COMPLETE (EOF), or ERROR.
size_t I2CSDBridge::read(uint8_t *buf, size_t len) {
  if (!buf || len == 0 || !_fileOpen) {
    if (!_fileOpen) _lastError = BRIDGE_NO_FILE;
    return 0;
  }
  size_t got = 0;
  uint32_t start = millis();
  uint32_t limit = scaleTimeout(I2CSDBRIDGE_COMMIT_TIMEOUT_MS);
  while (got < len) {
    if ((millis() - start) >= limit) {
      _lastError = BRIDGE_TIMEOUT;
      return got;
    }
    StatusFrame st;
    if (!readStatus(st)) {
      delay(_pollMs);
      continue;
    }
    if (st.state == BRIDGE_ST_ERROR) {
      _lastError = BRIDGE_CARD_ERR;
      return got;
    }
    if (st.txAvail > 0) {
      uint8_t err = sendCmd(BRIDGE_CMD_READ, nullptr, 0, false);
      if (err != 0) {
        _lastError = BRIDGE_CARD_ERR;
        return got;
      }
      size_t want = st.txAvail;
      size_t remain = len - got;
      if (want > remain) want = remain;
      if (want == 0) continue;
      size_t n = receiveBytes(buf + got, want);
      got += n;
      continue;
    }
    if (st.state == BRIDGE_ST_COMPLETE) {
      break;  // EOF
    }
    delay(_pollMs);
  }
  _lastError = BRIDGE_OK;
  _written = (uint32_t)got;
  return got;
}

bool I2CSDBridge::sync() {
  if (!_fileOpen) return true;  // nothing open
  if (_readStarted) return true;  // reads need no commit wait
  // Wait until every pushed byte is committed (result >= base + written).
  uint32_t target = _baseWritten + _written;
  bool ok = waitForCommitted(target, I2CSDBRIDGE_COMMIT_TIMEOUT_MS);
  _lastError = ok ? BRIDGE_OK : BRIDGE_TIMEOUT;
  return ok;
}

bool I2CSDBridge::close() {
  if (!_fileOpen) return true;  // idempotent
  bool ok = sync();
  StatusFrame st;
  uint8_t db = readStatus(st) ? st.opDone : 0;
  uint8_t err = sendCmd(BRIDGE_CMD_CLOSE_FLUSH, nullptr, 0, true);
  if (err != 0) {
    _lastError = BRIDGE_CARD_ERR;
    _fileOpen = false;
    _readStarted = false;
    return false;
  }
  int cw = waitForOpComplete(db, I2CSDBRIDGE_OP_TIMEOUT_MS);
  _fileOpen = false;
  _readStarted = false;
  if (cw != 0) {
    _lastError = (cw == -1) ? BRIDGE_TIMEOUT : BRIDGE_CARD_ERR;
    ok = false;
  } else {
    _lastError = BRIDGE_OK;
  }
  return ok;
}

// ---- File API (extern "C") ----------

extern "C" File *openFile(I2CSDBridge *b, const char *path, const char *mode) {
  if (!b || !path || !mode) return nullptr;
  bool forWrite = (mode[0] == 'w' || mode[0] == 'W');
  bool ok = forWrite ? b->openWrite(path) : b->openRead(path);
  if (!ok) return nullptr;
  gActiveFile.open = 1;
  gActiveFile.error = 0;
  gActiveFile.len = 0;
  gActiveFile.dummy = 0;
  gActiveFile.bridge = b;
  return &gActiveFile;
}

extern "C" size_t fileWrite(File *f, const uint8_t *buf, size_t len) {
  if (!f || !f->open || !f->bridge) return 0;
  size_t n = f->bridge->write(buf, len);
  f->error = (n == len) ? 0 : (uint8_t)f->bridge->lastError();
  return n;
}

extern "C" size_t fileRead(File *f, uint8_t *buf, size_t len) {
  if (!f || !f->open || !f->bridge) return 0;
  size_t n = f->bridge->read(buf, len);
  f->error = (uint8_t)f->bridge->lastError();
  return n;
}

extern "C" bool fileSync(File *f) {
  if (!f || !f->open || !f->bridge) return false;
  return f->bridge->sync();
}

extern "C" bool fileClose(File *f) {
  if (!f || !f->open || !f->bridge) return false;
  bool ok = f->bridge->close();
  f->open = 0;
  return ok;
}
