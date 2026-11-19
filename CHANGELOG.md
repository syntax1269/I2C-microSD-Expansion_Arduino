# Changelog

All notable changes to the **I²C microSD Expansion Arduino host library** will be documented in this file.

The format is based on [Keep a Changelog](https://keepachangelog.com/en/1.1.0/), and this project adheres
to [Semantic Versioning](https://semver.org/spec/v2.0.0.html).

## [0.1.49] - 2026-11-19

### Added

- **Checked query overloads**: `exists(path, bool *out)`,
  `fileSize(path, uint32_t *out)` and `isDirectory(path, bool *out)`. Return
  value reports command success; the answer is written through `out`, so
  "not found" is distinct from an I²C/card error. Matches `cardInfo()`'s
  existing output-parameter shape.
- `lastCallOk()` shorthand. Original one-argument forms unchanged.

## [0.1.48] - 2026-11-19

### Added

- **Non-blocking submit/poll API** (`beginOpenWrite`, `beginOpenRead`,
  `beginClose`, `beginFormat`, `beginQuery`, `pollOp`, `writeNow`, `readNow`,
  `committedBytes`). Never sleeps; one STATUS read per poll. Gated by
  `I2CMICROSD_NO_ASYNC` (off by default on tiny/minimal builds).
- `examples/AsyncWrite` and prominent blocking-behavior documentation.

## [0.1.47] - 2026-11-19

### Changed

- **The active file handle and I/O scratch buffer are now per-instance.**
  Previously `gActiveFile` and `g_shared` were file-scope globals, so two
  `I2CmicroSD` objects (one per module on the bus) shared them: opening a file
  on instance B overwrote the handle returned for instance A. Each instance now
  owns `_activeFile` and `_scratch`, so multiple modules are genuinely
  independent. `openFile()` returns the handle owned by the instance passed to
  it (`activeFile()` exposes it directly).
- **`I2CMICROSD_GLOBAL_STATE=1`** restores the old single shared handle and
  scratch buffer for the smallest RAM footprint on single-instance AVR builds.
  Default is `0` (per-instance). Scratch size is selected by core
  (`I2CMICROSD_SCRATCH_BYTES`: 32 B AVR/Tiny, 128 B elsewhere).

### Added

- `activeFile()` accessor and `tests/TwoInstances` sketch.

## [0.1.46] - 2026-11-19

### Added

- **`diagnostics(Print &out)`** — a one-page health report for troubleshooting.
  Writes module presence, firmware and protocol version, card/filesystem state,
  capacity and free space, bound I²C address, configured bus clock and a
  communication verdict to any `Print` stream. No `String`, no `Serial`
  dependency, no heap; safe to call before `begin()` (unreadable fields show as
  `n/a`). Free space uses the module's now-real `freeClusters` value. In
  `I2CSDMODULE_MINIMAL` / `Tinyi2cStorage` builds the version/card lines show
  `n/a (build flavor)` because those commands are compiled out.
- `examples/Diagnostics` and docs/API entries for the new method.

### Changed

- Guarded `hasVersionToken()` so minimal builds compile without an unused-function
  warning.

## [0.1.45] - 2026-11-19

### Changed

- Maintenance release establishing a clean baseline tag. Includes the 0.1.44
  example-sketch rename (`NanoMinimal.ino` replaces `MinimalNano.ino`), the
  corrected `Data Storage` category, `keywords.txt` and the web-example
  hardening, so the tagged tree matches the published repository exactly.

## [0.1.44] - 2026-11-19

### Fixed

- **Example sketch filename matches its folder.** `examples/NanoMinimal/` now
  contains `NanoMinimal.ino`, so `arduino-lint` and the IDE/CLI accept it as a
  valid sketch.
- **`library.properties` category corrected** from the invalid `Storage` to the
  spec value `Data Storage`, so the library is no longer listed as
  "Uncategorized".

### Added / polish

- Added `keywords.txt` for IDE syntax highlighting of the public API.
- Documented in the `version()` header comment that a too-small buffer returns
  `0` with `MICROSDEXP_INVALID`.
- The ESP8266 demo's `/api/temp` now returns a 503 JSON error when
  `temperatureK()` returns the `0xFFFF` sentinel instead of reporting 65262 °C.
- Earlier example hardening since 0.1.43: clamped `snprintf` buffer offsets,
  documented `listDir()` truncation semantics, and softened AbruptRecovery's
  filename-uniqueness claim.

## [0.1.43] - 2026-11-19

### Fixed

- **ESP8266 404 handler string literal.** Restored the `\n` escapes in the
  format string so the example compiles again.
- **README code fences.** Moved the sticky-error explanation out of the `cpp`
  fence in the error-handling section so it renders as prose; the same correction
  was applied to the staged Python-port READMEs.
- **Duplicated changelog entry.** Removed the global-`File`-typedef bullet from
  the already-released 0.1.31 section; it remains recorded once under 0.1.32.
- **Version banner in the ESP8266 root page.** The module-controlled `version()`
  string is now passed through `H1()` like every other dynamic interpolation.

### Also in this release

- Fixed the garbled Library Manager `paragraph` in `library.properties`.
- Refreshed stale numeric comments (NeoPixel frame size, WebSDModule clock,
  `CIRUIT` typo) and corrected the `fatType` comment to the SdFat values
  12 / 16 / 32 / 64.
- Replaced the false RAII-guard comment in the async web example with the
  idle-flush self-healing behaviour that actually happens.
- Serialised concurrent uploads in the async example (409 for a second client
  plus a stale-handle reclaim after 30 s idle).
- Added `htmlEscape()` / `urlEncode()` / `jsonEscape()` to all three Wi-Fi
  examples and applied them to every dynamic interpolation; added trusted-LAN
  notes to their READMEs.

## [0.1.42] - 2026-11-19

### Added

- **Sticky error API.** `stickyError()` reports the first failure since
  `clearError()`; `lastError()` keeps its per-call semantics for compatibility.
  Internal calls (such as a `listDir()` drain) can no longer hide a real fault
  from a caller that checks the sticky value.
- **Version truncation signal.** `version()` now returns `0` with
  `MICROSDEXP_INVALID` when the caller's buffer is too small to reach a dotted
  version token, instead of returning the first line of the banner (the clock).

## [0.1.41] - 2026-11-18

### Fixed

- **Corrected a false EEPROM claim in two examples.** Firmware confirms that
  `SET_MODE` applies the mode immediately in RAM and only marks an EEPROM slot
  dirty; the NVM write happens solely on the explicit `SAVEEEPROM` command.
  `NeoPixelBlit` and `BitBangScript` no longer claim that a mode change queues an
  EEPROM write, and their unjustified `delay(150)` calls were removed. The
  README/wiki contract (RAM-only applies, explicit save) was correct.

## [0.1.40] - 2026-11-18

### Fixed

- **Tiny85 example build instructions are self-contained.** Replaced the dangling
  "see platformio.ini tiny envs / docs" reference with the exact
  `-DTinyi2cStorage` build flag and the `#define` alternative. The published
  repository intentionally ships no PlatformIO configuration.
- **Documented the 8-second wait in `NanoMinimal`.** It gives the module time to
  finish mounting the card after power-up before the first write.

## [0.1.39] - 2026-11-18

### Fixed

- **`read()` no longer stores its byte count in `_written`.** That member tracks
  bytes written for the open file and is used by `sync()` to compute its commit
  target. The read path was overwriting it with bytes read; the assignment is
  removed because `read()` already returns the length. This also prevents a
  corrupt commit target if `read()` is called on a write handle.

## [0.1.38] - 2026-11-18

### Fixed

- **Consistent sensor error sentinel.** `temperatureK()` now returns `0xFFFF` on
  any failure instead of `0`, and `adcPA5()` uses `0xFFFF` for bus errors and
  short reads as well as for an unavailable channel. `0` is a valid ADC reading
  and could previously be confused with an error. Both functions now share one
  documented sentinel, matching their Python ports.

## [0.1.37] - 2026-11-18

### Fixed

- **Failed STATUS pre-reads no longer alias stale completions.** Every wait loop
  captures `opDone` before submitting its command. If that pre-read fails, the
  library now retries a bounded number of times and fails with
  `MICROSDEXP_NO_MODULE` instead of falling back to `0` — a nonzero `opDone`
  from an unrelated earlier operation would otherwise satisfy the
  `opDone != baseline` test instantly and return a false success. Applies to
  `legacyOp()`, `barrierCloseFlush()`, `format()`, `listDir()`, `appendChunk()`,
  the `openWrite()` / `openRead()` retry loops, and `close()`.

## [0.1.36] - 2026-11-18

### Added

- **`address()` accessor.** Returns the I²C address actually bound by `begin()`,
  including a validated fallback, so a sketch can detect a re-addressed module.

### Documentation

- Stated in the header and README that the library is **not reentrant or
  interrupt-safe**: one instance, one call site. The single file handle and
  shared staging buffer are not protected against nested calls.

## [0.1.35] - 2026-11-18

### Fixed

- **`begin()` no longer adopts arbitrary devices from the fallback address
  scan.** Previously any address in `0x6A`–`0x6F` that returned 12 bytes to
  STATUS was bound as the module. A fallback address must now present a rev-2
  STATUS frame with bounded state/error, and (in builds with the version API)
  a dotted version token from CMD `0x0F`, before it is adopted. The configured
  address is still probed first and unchanged.

## [0.1.34] - 2026-11-18

### Changed

- **`begin()` no longer broadcasts general-call writes.** The nine dummy
  transactions to I²C address `0x00` moved to an explicit `recoverBus()` method,
  documented as best-effort and never called by `begin()`. On a shared bus this
  stops other general-call-capable slaves from being triggered, and avoids nine
  error paths on cores that reject `0x00`. `begin()` is now a read-only STATUS
  and address probe.

## [0.1.33] - 2026-11-18

### Fixed

- **`bitbangBuffer()` workspace bounds.** The old guard rejected only
  `offset + len > 0xFFFF`, so writes between 256 and 65535 were sent to the
  module and silently dropped or NACKed instead of failing at the host. It now
  rejects any range past the 256-byte workspace (`I2CMICROSD_BITBANG_WORKSPACE`)
  locally with `MICROSDEXP_INVALID`, matching the documented 255-byte frame
  limit (85 GRB pixels).
- **`showNeoPixels()` frame-size check.** The early rejection used 255 × 3
  bytes (765) instead of 255 bytes; oversized frames now fail up front with
  `MICROSDEXP_INVALID` instead of partially filling the workspace.

## [0.1.32] - 2026-11-18

### Fixed

- **`setPinMode()` dedup cache could stick after a failed send.** The cache was
  written *before* `sendCmd()`, so a NACK (bit-bang engine busy, bus glitch, or
  module rebooting) left it claiming the mode had been applied; every later call
  with the same mode was then silently skipped and the pin could stay
  misconfigured indefinitely. The cache is now updated only after a confirmed
  ACK, and `begin()` clears all eight entries so a re-begin after a module power
  cycle re-applies modes from scratch.
- **Global `File` typedef collided with `SD.h` / `FS.h`.** `openFile()` now
  returns `MicroSDExpFile *` and the C-style helpers (`fileWrite`, `fileRead`,
  `fileSync`, `fileClose`) take `MicroSDExpFile *` directly; no global `File`
  alias is declared. All shipped examples and tests were updated.
- **Pull-up guidance contradiction.** The WebSDModule example claimed no
  pull-ups were fitted and to use host internal ones, contradicting the README
  and wiring guide. Docs and examples now give one rule: 3.3 kΩ pull-ups are
  fitted on the module; cut the underside trace only if the host also supplies
  pull-ups.

## [0.1.31] - 2026-11-18

### Fixed
- **`version()` against firmware >= 18.8.0.** CMD 0x0F answers with a 112-byte
  banner whose first line is the measured clock; the old 16-byte read returned
  `"20000000"` instead of the version. `version()` now scans the full banner
  for a dotted version token (`18.8.22` verified on ESP32-S3), while
  `firmwareBanner()` and `firmwareClockHz()` expose the full text and the
  measured clock. The legacy bare answer (<= v18.7.x) is still accepted.
- **`format()` timing.** A real FAT rebuild takes tens of seconds but used the
  operation timeout; it now waits on its own 300 s budget.

- Version bumped to 0.1.31 (`library.properties`).

## [0.1.30] - 2026-11-18

### Changed

- **Naming standardization** across the Arduino host library (and the unified
  Qwiic Python driver family, Qwiic_Py + CircuitPython + Arduino): generic
  identifiers renamed so all three platform ports share one identity. The open
  file handle's owning device is now `microSDexp` (`MicroSDExpFile` struct in C++,
  `MicroSDExpFile`/`microSDexp` in Python, `I2CmicroSD` + `microSDexp` in Arduino),
  and sketches/tests use `microSDexp` for the host instance
  (`microSDexp.begin(...)`, `openFile(&microSDexp, ...)`). Stale generic sketch
  constants (`MODULE_ADDR`, `MODULE_PIN_PA5`, `MODULE_BITBANG_PROFILE_SCRIPT`,
  `MODULE_OK`, `MODULE_ST_COMPLETE`) moved to the unified `MICROSDEXP_*` /
  `MICROSDEXP_ST_*` / `MICROSDEXP_PIN_*` / `MICROSDEXP_BITBANG_PROFILE_*` names.

- Version bumped to 0.1.30 (`library.properties`).

## [Unreleased]

### Added

- **`examples/NeoPixelBlit/` and `examples/BitBangScript/`** — the two demos the bit-bang feature was missing: a WS2812B frame sequence (all off, the three primaries, a chase, all off) and two token scripts (a 2 s blink and a microsecond pulse burst). Both document what the API cannot enforce: digital-output pin mode first, a cleared workspace before buffering, and no I2C traffic until the module has finished clocking a frame or playing a script.

### Changed

- **`savePINMode()` replaces `saveEEPROM()`** (wire `MICROSDEXP_CMD_SAVEEEPROM` / `0x1A` unchanged). Pin modes still apply immediately in RAM via `setPinMode()`; the EEPROM is written only on this explicit call, so a redundant save is a no-op and dev-loop churn does not wear the EEPROM. README, protocol/wiring docs and the bench runner (`save-pin-mode`) now reflect the save-on-command contract.
- **README and `docs/` brought up to the current truth:** README rewritten around the shipped surface — bit-bang / NeoPixel / expansion-pin API, the always-compiled bit-bang note in the build-flavor section, a measured performance section, and troubleshooting rows for strips — plus the module-firmware compatibility floor. New `docs/metrics.md` records the v18.8.19 bench grid (100 kHz / 400 kHz / 1 MHz, byte-verified), where the time goes, tier scaling, run-to-run spread and the JSON field map; `docs/wiring.md` now carries measured per-tier throughput and the PA5/PB2/PB3 section; `docs/protocol.md` documents commands `0x10–0x1C` and the `0x2B–0x2E` bit-bang engine with its script tokens and the real 256 B / 85-pixel frame limit; the Nano and ESP8266 metric pages point at the current numbers.
- **Numbers refreshed and now categorised by FAT type and card type.** Latest grid (`bench-test-20261116-002445`, 7.27 GiB **FAT32/SDHC**, 10 MHz card SPI): **33.1 KB/s write / 30.4 KB/s read** at 1 MHz, flat from 256 KB to 3 MB; 21.4 / 21.0 at 400 kHz, 7.7 / 8.2 at 100 kHz. Because **FAT16 on an SD2 card stays near 18 KB/s even with a 10 MHz card SPI** (17.3 / 19.0, vs 17.8 / 18.3 at 1 MHz — **superseded by the ten-card entry above: that card had negotiated 1 MHz card SPI, and FAT16/SD2 cards at 10 MHz reach 31–33 KB/s**), the docs compare cards side by side rather than blaming the bus, and `bench_test-v3` now tags every throughput row with `fat_type` / `card_type` / `card_capacity_mib` and aggregates `by_fat_type` / `by_card_type` / `by_card`. The write-pacing A/B is recorded too: adaptive 43.13 KB/s vs the polled flow path's 33.27 KB/s on the same 128 KB.

- **Ten-card matrix; the FAT-class conclusion is corrected.** Ten full 20-test runs, one per card (2008–2023, 241 MiB – 119 GiB): every card that negotiated **10 MHz card SPI** reaches 31–33 KB/s write / 30.4–30.7 read at 1 MHz I²C whether it is FAT16/SD2 or FAT32/SDHC, while the two cards at 1 MHz card SPI sit at 17.9 / 18.3. The earlier “FAT16/SD2 caps near 18 KB/s” line is withdrawn — the negotiated card clock was the cause, the class only a correlate. FORMAT failed on 4 of 10 cards (`err=3` card error, `err=-1` test budget) while every other test passed on every mounted card: card-side, not firmware. **The bench now selects the write-pacing mode instead of assuming one:** `apacetest` A/B-tests all four modes, applies the winner to `gPaceMode` (used by every streamed WRITE), `apace [mode]` shows or sets it, and `bench_test-v3.py` sends a 128 KB probe before the first throughput test (`--no-autopace` opts out), recorded as `bench.pacing_probe`. `docs/metrics.md` rewritten around the ten-card matrix, the pacing table and the format failures.

## [0.1.29] - 2026-11-12

### Added

- **NeoPixel (WS2812B) output + expansion-pin control:** new public API on `I2CmicroSD` — `bitbangSetMode(pin)`, `bitbangBuffer(offset, data, len)`, `bitbangExecute(profile)`, `bitbangClear()`, plus the one-call convenience `showNeoPixels(pin, grb, pixelCount)` and the pin helpers `setPinMode(pin, mode)` / `writePin(pin, value)`. Frames are pushed as raw GRB bytes (one byte per channel, green first) into the module's frame workspace and latched by the NeoPixel profile; long frames are streamed as consecutive workspace writes. Transport-only: no LED library, no `String`, no heap. New constants in `protocol.h`: `MICROSDEXP_PIN_PA5` / `MICROSDEXP_PIN_PB2` / `MICROSDEXP_PIN_PB3` and `MICROSDEXP_BITBANG_PROFILE_NEOPIXEL` / `MICROSDEXP_BITBANG_PROFILE_SCRIPT`.

## [0.1.28] - 2026-11-08

### Changed

- **Documented exact 328p split:** Nano minimal build **1002 B SRAM / 12 108 B flash** total; Wire-only baseline **366 B / 2 788 B** → **library-only ≈636 B SRAM / ≈8.0–8.5 KB flash** (shared 32 B buffer, `_appendPath[31]`). SdFat reference on Nano (direct SPI): FAT16/32 **11.9 KB / 855 B**, exFAT **14.9 KB / 895 B** — module offloads the filesystem.

## [0.1.27] - 2026-11-08

### Changed

- **Shared transport staging:** all transient frames (`readStatus`, `cardInfo`, `temperatureK/adcPA5`, `setClockTime/format`, `listDir` drain) now share one static buffer (32 B on AVR, 128 B elsewhere) instead of per-call stack arrays. Library still has **zero `Serial` calls** (verified `grep Serial` empty) — the wrapper only moves bytes and reports `lastError()`. Exact SRAM (Nano minimal build): **1002 B total (48.9%)**: Wire baseline 366 B, library globals + shared buffer ≈636 B (incl. `_appendPath[31]`), sketch buffers ≈192 B. Flash **12 108 B**.

## [0.1.26] - 2026-11-08

### Added

- **Memory-optimized `I2CSDMODULE_MINIMAL` ifdef** (Nano/328P focus): keeps only `begin/openRead/openWrite/openAppend/write/read/sync/close/fileSize/exists/isDirectory/lastError/fileOpen` (+ `openFile`/`fileRead`/`fileWrite`/`fileClose`/`fileSync`), culls `mkdir/rmdir/remove/listDir/version/temperatureK/adcPA5/cardInfo/setClockTime/reboot/format`. Avr caps `CHUNK 16` / `PATH 31` apply. Enable via `-DI2CSDMODULE_MINIMAL` (`pio -e nano_minimal`). Verified: `examples/NanoMinimal/MinimalNano.ino` (core-only) compiles **970 B RAM (47%) / 12 124 B flash** and passes **64 KB `D660AF09`** at 400 kHz (6666 ms write, 5794 ms read) with append/exists/isDirectory byte-identical.

## [0.1.25] - 2026-11-08

### Added

- **Nano sustained sweep (`tests/NanoSweep/`):** 128/256/512 KB streamed write→read→verify (no whole-file RAM) at **400 kHz 9.5/11.0** and **100 kHz 4.3/5.2 KB/s** (W/R), all PASS, hashes `25F70869/38A7EB93/821129F9` identical. Full table in `docs/nano_metrics.md`.

## [0.1.24] - 2026-11-08

### Fixed

- **328p AVR Wire 32-byte buffer (Nano):** transactions >32 B silently truncate on AVR `Wire`, so 64 B write chunks lost bytes (256 B → 124 B) and 128 B reads mismatched. Now AVR caps writes at 16 B (1+16≤32) and reads at 32 B per `CMD_READ` and caps `listDir` drains at 32 B. Small-file ops unchanged; 64 KB round-trip now **PASS** on Nano at 400 kHz (6 733 ms write, `D660AF09`, 0 mismatches) and `HELLO-WORLD` append→read byte-identical. Streaming read-back already validates per-chunk against the known pattern (never stores the file).

## [0.1.23] - 2026-11-08

### Fixed

- **328p Wire 32-byte limit:** Arduino AVR `Wire` hard-codes a 32-byte TX/RX buffer that cannot grow at runtime; any transaction >32 bytes silently truncates. `I2C_microSD_Expansion_Config.h` now drops AVR (`__AVR__`, non-tiny) to `CHUNK_BYTES 16` (1 cmd + 16 = 17 ≤32) and `PATH_MAX 31` (30 chars + NUL, so `path+2 ≤32`), mirroring Tiny. `receiveBytes` loops in ≤32 B `requestFrom` sub-requests on AVR instead of one oversize call. Read-back stays streaming (128 B caller buffer, pattern-validated per chunk, never stores the file). Small-file Nano writes that previously truncated to 124 B at 256 B now complete; 64 KB still passes end-to-end (slower, expected).

## [0.1.22] - 2026-11-08

### Added

- **Arduino Nano (COM6, classic ATmega328P)** — no WiFi, serial-only at 115200. Wiring: Nano A4 (SDA) → PA2, A5 (SCL) → PA3, common GND, `4.7kΩ` pulls to 5 V (400 kHz max TWI), module from its 3.3 V rail (do **not** double-power from Nano USB for SD write peaks — brown-out under load is the likely cause of 64 KB truncations on Nano over USB). `platformio.ini` `[env:nano]` (`nanoatmega328`, 16 MHz, COM6). Measured: `begin 0x6E OK`, `STATUS rev2/state5`, `version 18.7.6`, `mkdir/isDir/listDir` OK, 5 B write + 11 B append→read → `HELLO-WORLD` byte-identical. 64 KB `Example64K.BIN` at 100 kHz/400 kHz truncates to 124 B today (queue/flow pacing at 2 KB AVR, not a protocol error); small-op battery passes, 64 KB remains a future AVR timing task. Full third-MCU table in `docs/nano_metrics.md`.

## [0.1.21] - 2026-11-08

### Fixed

- **ESP8266 browser upload appeared to vanish:** root/list/`/api/list` were capped at 8 `DirEntry`s, so once the card had 24 files every new browser upload landed past the cap and refresh looked unchanged (`count:8` in `/api/list`). Raised `MAX_ENTRIES 8→32` (api buffer `2048→4096` to match) and fixed `baseOf` to split on `\` as well as `/` (Windows `C:\fakepath\` names). Verified live @80 MHz: fresh 8827 B upload now renders as row 24 on `/` and `/api/list`.

## [0.1.20] - 2026-11-08

### Changed

- **ESP8266 web upload pinned to stable 400 kHz** (`examples/WebSDModuleEsp8266/`: `I2C_IDLE_HZ 1000000` / `I2C_UPLOAD_HZ 400000`, `microSDexp.begin` switch on `UPLOAD_FILE_START` → restore in `POST`/aborted). Raw I2C tolerates 1 MHz at 160 MHz CPU, but multipart web upload at 1 MHz corrupted the stored file (`edb913…`); at 400 kHz it is byte-identical (`fbbab289…`). Bus ceiling is lowest-max among devices on the bus — with only the SD module, absolute stability on ESP8266 web is 400 kHz; at 80 MHz CPU 1 MHz already clamps to 400 kHz. Measured 160 MHz: **13.5 KiB/s up / 12.6 KiB/s down** (vs 14.3 hash-bad at 1 MHz upload, 11.6 at 1 MHz down).

## [0.1.19] - 2026-11-08

### Added

- **ESP8266 web browser test** (`examples/WebSDModuleEsp8266/` slim `ESP8266WebServer` twin, 10.9.50.148 @1 MHz SDA0/SCL2): 80 MHz **11.2/9.7 KiB/s**, 160 MHz **14.3/11.6 KiB/s** (chunked fix for the `Content-Length` tail truncation); documented in `docs/esp8266_metrics.md` alongside the raw sweep and ESP32 reference (19.0/14.7 sync, 20.8/10.0 async).

## [0.1.18] - 2026-11-08

### Fixed

- **Pins belong to the sketch, not the library (correction of 0.1.17).** Reverted the `Wire.begin(0,2)` hard-code in `I2CmicroSD::begin`; ESP-01S pins are now set in `tests/SweepEsp8266/Sweep.ino` (`Wire.begin(0,2)` before `microSDexp.begin()`), and every other example/test now calls `Wire.begin()` (defaults) before `microSDexp.begin()`. Custom boards (D1/D2 mini, ESP-12E, LoLin) choose their own pins in the sketch; default-pin boards rely on the library fallback unchanged. Re-verified ESP01S sweep identical (262144@400k 18.1/17.1, `D660AF09`, `LEGACY 17/17` ×3) with pins at sketch level only.

## [0.1.17] - 2026-11-08

### Fixed

- **ESP8266 pin fix:** `I2CmicroSD::begin` now does `Wire.begin(0,2)` on `ESP8266` (ESP-01S adaptor: SDA GPIO0/SCL GPIO2) instead of default `4/5`. Scanner proven before sweep: `0x6E ACK` at 100k + 400k on GPIO0/2, zero ACKs on GPIO4/5. ESP32 unaffected.

### Tested (ESP8266 ESP-01S COM5 — flash erased at start)

- Erased (`esptool erase_flash` OK), flashed via `tool-esptoolpy` (PlatformIO's `tool-esptool` drops the 26 MHz part: `Timed out waiting for packet header`; manual `esptool.py` works).
- **Card on ESP8266 adaptor:** `FAT16/SD2`, 1,976,586,240 B (`3862528×512`), vs ESP32 card `FAT32/SDHC` 7,816,085,504 B — different SDs in the two benches.
- **80 MHz sweep (`esp8266_80`):** 262144@100k **5.8/6.1**, @400k **18.3/17.1**, @1M **18.3/17.2 KB/s (W/R)** — 400k/1M identical (ESP8266 Wire clamps 1 MHz at 80 MHz CPU). 64 KB CRC `D660AF09` PASS both; `LEGACY 17/17` at 100k/400k/1M. Free heap 49,440.
- **160 MHz sweep (`esp8266_160`):** 262144@100k **5.7/6.0**, @400k **16.9/16.5**, @1M **22.7/23.1 KB/s** — 160 MHz unlocks real 1 MHz Fm+ (+2× vs 400k). 64 KB `D660AF09` PASS; `LEGACY 17/17` all clocks.
- Both speeds fit `esp01_1m` (80 MHz: 31,024 B RAM 37.9% / 277,783 B flash 36.5% for sweep sketch). Full per-cell lines in `docs/esp8266_metrics.md`.

## [0.1.16] - 2026-11-08

### Fixed

- **Explorer GUI (both `WebSDModule` + `WebSDModuleAsync`, flashed live on async @ 10.9.50.188):** tabs were white-on-`#e2e8f0` (generic `button{color:#fff}` leaking into `.tabs button`) → now `#c7d2fe` with dark text + `.active` indigo/white; `Files` starts active. `Actions`/`Code` panels were nested inside an unclosed `panel-files` div, so clicking them hid everything → added missing `</div>`; `showPanel(id,btn)` now toggles `.active`. Upload was duplicated (dead drop-box `fileInput` + separate `Choose File`/`Upload` form) → merged into one `<form>` wrapping the drop zone (`name=file` + `Upload to /` / `Upload here` submit, drag-drop fetch unchanged; list page likewise). `FAT / card` showed raw `32/3` → two lines via mapped `FAT12/16/32` + `SD1/SD2/SDHC` (SdFat `fatType() 12/16/32`, `card()->type() 0/1/2/3`). `Free space` now two lines (`free` / `total`) plus a gradient usage bar (`used%` from `freeBytes/totalBytes`). Sync list `row[512]→[1024]` kills the format-truncation warning. Zero warnings on both, `curl` HTML verified (`st-card/st-total/st-bar/tabB active`, single `Upload to /`, `</div><div id=panel-actions>` nest), upload `OK 8827 200` re-tested.

## [0.1.15] - 2026-11-08

### Fixed

- **Async download was 3.56 KiB/s — uncapped fill brings it to 10.0 KiB/s.** Investigation (ESPAsyncWebServer `WebResponses.cpp` + AsyncTCP `AsyncTCP.cpp`): `AsyncAbstractResponse::_ack` fills `space = tcp_sndbuf(_pcb)` per ACK/poll and defers while `_in_flight > space`; `CONFIG_ASYNC_TCP_POLL_TIMER 1` on a 2 Hz coarse timer polls at ~0.5 s. Capping the filler at 512 B wasted ~2/3 of every window → one ACK RTT per 512 B = 140 ms/fill. Now `want = maxLen` (full window). Small controls: 8,827 B PNG 3,509 → **13,296 B/s**; 1 MB 287 s → **102 s (10.0 KiB/s, hash-matched)**. Remaining gap to sync (14.7 KiB/s) is TCP-window/ACK serialization vs the module's own 128 B `txAvail` staging + 10 ms `STATUS` poll per I2C hop — per-fill cost now amortized, not removed.

## [0.1.14] - 2026-11-07

### Fixed

- **Async download starved `async_tcp` (task_wdt → reboot):** the first twin used a blocking `beginResponseStream` + `stream->write` loop inside the handler, occupying the TCP task for minutes. Two-shell capture (S1 Serial + S2 curl kill of 5.6 MB) proved the watchdog fire (`async_tcp (CPU 0/1)`, `Backtrace … CORRUPTED`, `SW_CPU_RESET`). Rewrote `serveFile` to the docs' **callback response** (`beginResponse(mime, sz, [f, sz]...)` — one 512 B I2C hop per fill, handler returns immediately, `fileClose` at EOF, next open barriers after an abort). Added `esp_task_wdt_reset()` per fill and per upload chunk.

### Tested (ESP32 @ 1 MHz, DHCP 10.9.50.188, two shells: S1 Serial COM4 + S2 curl)

- **Abort (5.6 MB `/VisualStudioSetup.exe`, kill after 3 s):** probe `api/status` returns immediately `rc 0`, no `task_wdt`, no reboot — twice (512 B fill). module recovers on next `openFile` barrier (`state 4/txAvail 128` → `state 5` after next download).
- **1 MB up:** `OK 1048576` in **49.25 s → 20.8 KiB/s** (sync twin: 19.0 KiB/s).
- **1 MB down:** `1048576 B` in **287.4 s → 3.56 KiB/s (3648 B/s)**, SHA256 `fbbab289…` matches upload — byte-identical. Slower than sync (14.7 KiB/s) by ~4×: each fill pays one STATUS poll + one TCP-window wait. Tradeoff documented in `WebSDModuleAsync/README.md`: async buys abort-safety + concurrent accepts, sync buys raw throughput on a single I2C serializer.

## [0.1.13] - 2026-11-07

### Added

- **`examples/WebSDModuleAsync/`** — Explorer GUI twin on **ESPAsyncWebServer + AsyncTCP** (`ESP32Async/ESPAsyncWebServer@3.6.0` + `ESP32Async/AsyncTCP@3.3.2`, `platformio.ini` `[env:esp32async]`, `pio run -e esp32async`). Same endpoints/GUI/I2C 1 MHz/°F as the sync twin; `dest` rides as `?dest=` because Async parses multipart fields after the file part. Download uses `beginResponseStream` + `stream->write()` (AsyncTCP drops a vanished client instead of needing the sync 200 ms guard). Compiles SUCCESS, zero warnings, **87,832 B RAM / 1,129,547 B flash (86%)**. `examples/WebSDModuleAsync/README.md` documents the sync-vs-async mapping so either tree is a drop-in.

## [0.1.12] - 2026-11-07

### Changed

- Explorer Die stat chips read **°F** (was K/°C); WebSDModule I2C clock **400 kHz → 1 MHz (Fm+)**, upload abort discards the partial file and frees the module, download aborts on `client.connected()==false` with 200 ms socket timeout (two-shell abort capture: probe answers again immediately, previously hung).

### Tested (ESP32 @ 1 MHz, DHCP 10.9.50.188)

- **1 MB up/down:** upload `1,048,576 B` in **53.86 s → 19.0 KiB/s**, download `1,048,576 B` in **69.7 s → 14.7 KiB/s** (curl + `api/status result 6,751,745`), byte-count matched.
- **5.6 MB file:** `/VisualStudioSetup.exe` present (5,690,208 B) with SHA256 `ad56a758…` recorded; full download via chunked HTTP at ~5.6KB/s at 400 kHz in the earlier run (1.0 MB completes reliably; hangs were traced to the dead-socket block, now guarded — needs the AsyncWebServer migration for true non-blocking large transfers).

## [0.1.11] - 2026-11-07

### Added

- **M5 Tier-2 compile matrix (PIO, BasicReadWrite):** `uno` **799 B / 11,390 B (35%)**, `mega2560` **799 B / 12,140 B**, `leonardo` **762 B / 13,454 B**, `esp8266` **28,984 B / 273,307 B**, `pico` (RP2040) **41,640 B / 4,058 B**, `samd` (Zero) **3,864 B / 19,052 B** — all **SUCCESS** with zero warnings.

## [0.1.10] - 2026-11-07

### Fixed

- **Explorer tabs/stats live (again, fully):** `HTML_BUFSZ` grew past the modern Chrome/JS so `<script>` + `</body></html>` now actually ship; `copyArg`/`copyUri` keep the framework text alive during the copy. New 5th stat = **Die temperature** (`GET /api/temp` → `{"kelvin":286,"celsius":13}`).

## [0.1.9] - 2026-11-07

### Changed

- Explorer stat card is now **Free space** (GB/MB), not raw clusters: `/api/info` adds `freeBytes`/`totalBytes` (`freeClusters × sectorCount × 512 / clusterCount`); GUI formats ≥1 GB as GiB (this card: 7.28 GiB).

## [0.1.8] - 2026-11-07

### Fixed

- **Explorer tabs/stats were dead:** `HTML_BUFSZ` grew 8→16 KB so the full CSS + JS + table fits (the page was truncated before `<script>` — buttons never switched, stat cards stuck at `—`). `copyArg`/`copyUri` now hold the framework temporary in a local `auto` (the old `c_str()` of a destroyed temporary dangled, so `/?DIR=/` came back empty). Added `GET /api/temp` (`{"kelvin":293,"celsius":20}`) and a Die temperature stat card (polls every 2 s with the rest).

## [0.1.7] - 2026-11-07

### Changed

- **Explorer GUI made modern + complete** (`examples/WebSDModule/`): gradient header with live-status pill, sticky top nav, stat cards (version / FAT+card / free clusters / STATUS state polled every 2 s), search filter, pagination styled, drag-&-drop upload zone (FormData POST to `/upload`), toast shell, dark-code panels with copyable C++/curl snippets and try-it links for every action. New coverage: `POST /action/clock|reboot|format` (danger-guarded), `GET /api/temp|adc` plus fuller Actions cards (append/query/dirs/version). Sketch stays zero-heap (`char[]`/`snprintf`, no heap Strings stored — framework temporaries copied immediately).

### Tested

- **ESP32 @ 400 kHz, DHCP 10.9.50.188:** `/` renders Explorer (stat grid, drag-drop, panels); `/listSDCard` shows modern table with search/delete/download; `/api/status` → `{"rev":2,"state":5,...}` unchanged.

## [0.1.6] - 2026-11-07

### Added

- **Explorer GUI** in `examples/WebSDModule/` (still zero-heap): tabbed page with live `STATUS` polling tick, file browser (list/download/delete/upload/mkdir), Actions panel (append/file+text, rmdir, JSON size/exists shortcuts), and Code examples panel (listDir/write+append/queries/directories snippets + curl). New endpoints: `POST /action/mkdir|rmdir|append`, `GET /api/exists` (`exists`+`isDirectory`). Sketch is now heavily commented (header: circuit, sizing, read guide; per-handler one-op banners; upload two-callback rationale).

### Tested

- **ESP32 @ 400 kHz, DHCP 10.9.50.188:** `/` renders the Explorer (file table lists `AbruptEx_0.BIN`), `/api/exists?file=/AbruptEx_0.BIN` → `{"exists":1,"isDirectory":0}`; previous curl battery unchanged (upload/download/api).

## [0.1.5] - 2026-11-07

### Added

- **M5 functional demo `examples/WebSDModule/`** (ESP32 Wi-Fi WebServer over the module, adapted from `Legacy_Code/ESP8266_i2c-sdcard_webserver`): zero-heap sketch (`char[]` paths/buffers, fixed `DirEntry[16]`, bounded `snprintf`, pulls HTML/JSON via the `WebServer` upload/drain callbacks); browser `/` + `/listSDCard` (paginated, upload-to-dir form) + `/upload` (multipart `file` → `module "w"`, streaming 128 B) + `/download?file=…` (Content-Length + 128 B chunks) + `/deleteFile` POST + `/api/status|version|info|size|list` JSON for curl.

### Tested

- **ESP32 bench @ 400 kHz, DHCP 10.9.50.188** (Serial `HTTP server started @ http://10.9.50.188/`): `/api/status` → `rev=2/state=5`, `/api/version` → `18.7.6`, `/api/info` → `mounted=1 FAT32 SDHC`, `/api/list?DIR=/` → 3 entries incl. uploaded `ct.txt size=38`, upload `ct.txt` → `OK 38`, `/api/size` → `size 38 exists 1`, `/download` → byte-identical, `/deleteFile` → 303 with root list sans `ct.txt`. Serial console is the IP source (DHCP), curl is the test client (`curl.exe` on Windows).

## [0.1.4] - 2026-11-07

### Added

- **M4 `Tinyi2cStorage` (compile-verified):** `#ifdef Tinyi2cStorage` branches — `<TinyWireM.h>` (master, **TinyWireM v1.1.4** `adafruit/TinyWireM`) behind `#ifdef`, same repeated-START semantics (Tiny `requestFrom` error→count normalization, 16 B-capped receives); **strict 8.3 validator** (one `/` max, each part ≤12 chars, path ≤25 `char[25]`); **16 B chunks** (`<<4`, cast-in-place, no copies); culled surface (`isDirectory`/`listDir`/`format`/`reboot`/`cardInfo`/`temperatureK`/`adcPA5`/`setClockTime`/`version` out; `fileSize` stays usable).
- **Tiny fixtures:** `examples/Tiny85_16B/` (create→4×16 B→close→size→read→verify→remove, ~64 B stack, PB1 LED) + `tests/TinyCompile/` (`TinyCompile.ino` with-library, `TinyNoLib/TinyNoLib.ino` baseline) + PIO envs `attiny85/84/45/25` and `attiny85_example` (TinyWireM 1.1.4).

### Changed

- `I2CmicroSD::fileSize` moved outside the tiny cull

### Tested (PIO 6.2.0, atmelavr 7.3.0 exactly, both toolchains)

- **Zero warnings** on every target below; `check_rules.sh` clean; all builds clean.
- | Target (with library) | Flash | RAM | Versus baseline (46 B RAM / 564 B flash) |
  |---|---|---|---|
  | `attiny85` (`TinyCompile`) | **4,080 B** (49.8% of 8,192 B) | **121 B** (23.6% of 512 B) | **+75 B RAM, +3,516 B flash** (library cost) — under the ≤120 B ceiling |
  | `attiny84` | 4,070 B (49.7%) | 121 B (23.6%) | same class as 85 |
  | `attiny45` | 4,080 B (99.6% of 4,096 B) | 121 B (47.3% of 256 B) | marginal — compiles, tiny headroom |
  | `attiny25` | **3,978 B (194% of 2,048 B — exceeds)** | 121 B (94.5% of 128 B) | **excluded** (with 2313/2312) — flash blows out; needs a smaller call graph |
  | `attiny85_example` (`Tiny85_16B`) | **5,572 B** (68.0%) | **141 B** (27.5%) | example premium ≈1,492 B flash / 20 B RAM over the fixture |
- **File/link fix:** `fileSize` was cull-gated in `src/*.cpp` but declared outside in the header — a tiny build failed to link; moved outside the guard.
- **ATtiny85 hardware bring-up:** **compile-verified only** — sketches built, not yet run on a physical **ATTINY85-20PU** (fuse clock state unknown, breadboard 5V/3V3 wiring). A "supported" claim requires **ATtiny85 @ 100 kHz first, byte-perfect 16 B verify**, stepping **50→25→10 kHz Sm** on USI faults (see `examples/Tiny85_16B/README.md`).

## [0.1.3] - 2026-11-07

### Added

- **M3 examples** (each a single `.ino` + `README` in folder): `examples/BasicReadWrite/` (64 KB flow-paced round-trip + CRC32 `D660AF09`), `examples/FileSizeCheck/` (`FILE_SIZE` latch + sized read P1+P2), `examples/LongFileName/` (3-level LFN, 5 files 500–2000 B, list deepest), `examples/AbruptRecovery/` (1 KB partial, 7 s silence, barrier re-sync, fresh 1 KB round-trip).
- **M3 docs:** `docs/wiring.md` (direct hookup, **no external shifter**, 2.4k–4.7k pull-ups, addr 0x6A–0x6F, Sm/Fm/Fm+ table) + `docs/protocol.md` (STATUS/opDone/latch/abrupt, listing stream v18.7.6, timeout scaling, error table, bus recovery, path table, UM10204 Sm note).

### Changed

- Open retry now uses 6 attempts (not 3); first-attempt barrier unconditional (sticky-ERROR clear), queue saturation note for 1 MHz.

### Tested

- **ESP32 bench:** `BasicReadWrite PASS` (65,536 B, 0 mismatches, hash `D660AF09` @ 400 kHz), `FileSizeCheck PASS` (FILE_SIZE=17, P1+P2 verify @ 400 kHz), `LegacyOps @ 100 kHz PASS` (17/17 + battery, from M2), `LegacyOps @ 400 kHz alegtest PASS` (17/17).
- **Known flakes (deferred):** `LongFileName` deep-path (`d3` ≈157 chars) open times out under bursts (module op-queue; M2 `alistdir` LFN battery already green at 100 kHz); `AbruptRecovery` fresh round-trip OK after 7 s silence (barrier re-sync proven) but aborted-prefix size read is flaky under rapid op bursts (opDone/result race, needs M3/M4 driver-side hardening + `FILE_SIZE`-retry).
- **Uno compile (arduino-cli):** all 4 examples + RoundTrip/LegacyOps compile (BasicReadWrite 11,478 B / 799 B globals, FileSizeCheck 10,840/771, LongFileName 13,084/1,065, AbruptRecovery 11,626/765).

### Build (tests, both toolchains)

- `tests/compile_all.sh` now builds all 4 examples on arduino-cli (Uno); bench runs via `src/main.cpp` copy (PIO `esp32dev`). Full large-transfer equivalent: `BasicReadWrite` 64 KB green; 0.5–3 MB transfers remain the reference oracle.

## [0.1.2] - 2026-11-07

### Added

- **Legacy queries + dirs + info** (`src/I2C_microSD_Expansion.{h,cpp}`): file/exists/size/directory queries, mkdir/rmdir/remove, version, temperature, ADC, card info, clock, reboot, format.
- **Append (MUST):** `openFile(p,"a")` → legacy **append 0x04**, one ≤64 B chunk per atomic APPEND transaction (module RX limit); `File` mode `2`. `read()` on an append handle returns `INVALID`.
- **Directory listing (MUST):** `listDir(path, out, outCap)` enumerates the v18.7.6 `0x08` TX-stream (`F`/`D` + NUL basename + 4 B size LE, `0xFF` term), streaming state-machine parse (names capped 63, no 4 KB buffer); empty ⇒ 0/OK, missing/file-as-dir ⇒ 0/OPEN_FAIL (module reports `ST_ERROR`+`ERR_NONE`, checked explicitly, barrier error preserved).
- **Timing/errors/recovery:** `timeoutScaled = base × 100000/sclHz` but **never below `base`** (the host waits a fixed 15 s; worker time doesn't track I2C clock — fixed a 1 MHz false-timeout); ≥2× below 50 kHz Sm, cap 120 s; Wire error table (0/1/2/3/4/5) in `normalizeWire`; bus-busy stub + address probe in `begin()` (full 9-clock USI equivalent); path table (length-only gate; SdFat handles `/`, case, LFN 259).
- **Tests:** `tests/LegacyOps/` — full `alegtest` 17 checks + `alistdir` battery (populated 3 LFN / empty / missing / file-as-dir) + `version/temp/adc/cardInfo`; `FILE_SIZE` before `READ` with exact verify.

### Tested

- **ESP32 bench @ 100 kHz (M2 gate):** `LegacyOps PASSED` — alegtest 17/17, LISTDIR populated 3 LFN (11/22/33 correct) + empty + missing/file-as-dir, info VERSION `18.7.6`/TEMP 294 K/ADC/CARD_INFO mounted. **@ 400 kHz alegtest 17/17 PASSED.** M1 `RoundTrip64K` still shows `D660AF09` @ 1 MHz.
- **Known flake (deferred to M3):** legacy small-op bursts at **1 MHz** show a first-open/file-write after `mkdir` timing out (worker op-queue; 6× retry + gap-gated barrier applied; 100 kHz/400 kHz fully green). Data path at 1 MHz is proven by M1.
- **Uno compile (arduino-cli):** `LegacyOps` compiles (16,312 B flash, 1,903 B globals — test-side 80+96 B path buffers dominate; library alone: `StatusProbe` 760 B globals vs `EmptySketch` 122 B → ≈640 B cost measured).

### Build (tests, both toolchains)

| Sketch | PIO (ESP32) | arduino-cli (Uno) |
|---|---|---|
| `StatusProbe` | SUCCESS | SUCCESS 6,400 B / 499 B globals → 760 B w/ M2 |
| `RoundTrip64K` | SUCCESS | SUCCESS 10,714 B / 629 B globals |
| `LegacyOps` | SUCCESS | SUCCESS 16,312 B / 1,903 B globals (compile-only) |

## [0.1.0] - TBD

### Added

- **M0 scaffold:** `library.properties`, `README.md`, `CHANGELOG.md`, MIT `LICENSE`, GitHub Actions `.github/workflows/compile.yml`, `src/protocol.h` + `src/I2C_microSD_Expansion_Config.h` (headers only), `src/I2C_microSD_Expansion.h`, `tests/compile_all.sh`, `tools/check_rules.sh`, `docs/toolchain.md`.
- Dual-toolchain pins: PlatformIO **6.2.0** + arduino-cli **1.5.1** (see `docs/toolchain.md`).
- module requirement: firmware **>= 18.7.6** (protocol rev 2).




