# I²C microSD Expansion — Arduino Host Library

**SD-card storage for any Arduino board over just 2 wires (I²C).**

The I²C microSD Expansion module gives your microcontroller full FAT file
storage on a micro-SD card — create, append, list, and stream files — without
running a FAT stack, SPI driver, or level shifter on your host. The module
owns the card; your sketch speaks plain I²C.

The same board also exposes three spare expansion pins (PA5, PB2, PB3) for
digital output, PWM and one ADC input, plus a module-side bit-bang engine that
drives a WS2812B strip or plays a timed token script with no host involvement
at all.

## 1. What it does

| You want… | Without the module | With the module |
|---|---|---|
| Write a file | SdFat + SPI + 4+ pins + shifter | `open("log.csv", "a") → write() → close()` |
| Read a file | Same, plus RAM for buffers | `open("data.bin", "r") → read()` |
| List a directory | FAT directory parsing | `listDir("/")` returns entries |
| Check card info | Mount volume, read CSD | `cardInfo()` returns capacity + FAT type |
| Long filenames | LFN support adds code size | Works out of the box (259 char paths) |
| Drive a WS2812B strip | FastLED/Adafruit + RMT/SPI + extra pins | `showNeoPixels(pin, grb, count)` |
| Toggle or pulse a spare pin | One more GPIO + a timer | `setPinMode(pin, mode)` / `writePin(pin, v)` |

One file is open at a time (by design). `close()` waits until the data is
actually committed to the card — no surprises on power-off.

Not reentrant or interrupt-safe: use one instance from one call site. The single
file handle and shared staging buffer are not protected against nested calls.

## 2. Quick start

```cpp
#include <I2C_microSD_Expansion.h>
#include <Wire.h>

I2CmicroSD microSDexp;

void setup() {
  Serial.begin(115200);
  Wire.begin();        // sketch owns the bus pins
  if (!microSDexp.begin(0x6E, 400000)) {
    Serial.println(F("microSD expansion not found"));
    return;
  }

  // Write a file
  MicroSDExpFile *w = openFile(&microSDexp, "HELLO.TXT", "w");
  if (w) {
    fileWrite(w, (const uint8_t *)"HELLO-WORLD", 11);
    fileClose(w);
  }

  // Read it back
  MicroSDExpFile *r = openFile(&microSDexp, "HELLO.TXT", "r");
  if (r) {
    uint8_t buf[32] = {0};
    size_t n = fileRead(r, buf, sizeof(buf));
    Serial.print(F("read "));
    Serial.println((unsigned)n);
    Serial.println((const char *)buf);
    fileClose(r);
  }
}

void loop() {}
```

The module answers at I²C address `0x6E` by default. Use `begin(addr, speed)`
to set a different address or clock (100 kHz / 400 kHz / 1 MHz).

**Module firmware:** the file API needs v18.5.x or newer; the pin and bit-bang
API (`setPinMode` / `writePin` / `bitbang*` / `showNeoPixels`) needs **v18.5.2**
or newer, and sending only the buffered frame bytes (so a cleared workspace
really goes dark) needs **v18.8.0**. Every figure in §8 was measured on
**v18.8.19** — `version()` reports what the module is running.

## 3. Install

**Library Manager:** Arduino IDE → Library Manager → search
`I2C_microSD_Expansion` → Install.

**From this repo:** copy the `I2C_microSD_Expansion_Lib/` folder into
`Documents/Arduino/libraries/` (keep the folder name), then restart the IDE.

PlatformIO: add the library to `lib_deps` or drop it in `lib/`.

## 4. Wiring

Connect your host to the module with just 4 wires:

| Host | module |
|---|---|
| SDA | SDA |
| SCL | SCL |
| GND | GND |
| 3.3 V or 5 V | Power (one only, never both) |

- **No external level shifter** — the module handles 3.3 V / 5 V logic.
- **Pull-ups:** 3.3k fitted on module (disable via underside trace cut if host supplies its own); 3.3k chosen over 4.7k for FM+ (1 MHz) I2C.
- **Power: 5 V *or* 3.3 V, pick one** — never tie both to the same bus.
- **Expansion pins:** PA5 (pin 1, also the ADC input), PB2, PB3 — plain digital
  out via `writePin()`, or a WS2812B data line via `showNeoPixels()`. They are
  3.3 V logic; a 5 V strip needs a level shifter on its DIN.

Details and the pinout: `docs/wiring.md`.

## 5. API reference

### `begin(address, clockHz)`

Probe the module on the I²C bus. Returns `true` when the module responds.

```cpp
if (!microSDexp.begin(0x6E, 400000)) { /* handle error */ }
```

### `address()`

Returns the I²C address `begin()` actually bound — useful for detecting that a
configured address was replaced by a validated fallback:

```cpp
if (microSDexp.address() != 0x6E) { /* module is re-addressed */ }
```

### `setPollInterval(ms)`

Set the STATUS poll pause used while waiting for an operation (default 10 ms).

### `openWrite(path)` / `openRead(path)` / `openAppend(path)`

Open a file for write (create/truncate), read, or append. Returns `true` on
success. Only one file may be open at a time.

```cpp
microSDexp.openWrite("data.log");
microSDexp.openRead("config.txt");
microSDexp.openAppend("log.csv");   // each write() is atomic
```

### `write(buf, len)` / `read(buf, len)`

Read or write bytes to the open file. Writes are flow-paced automatically.
Returns the number of bytes transferred.

```cpp
uint8_t payload[] = {1, 2, 3, 4, 5};
microSDexp.write(payload, sizeof(payload));

uint8_t buf[64];
size_t got = microSDexp.read(buf, sizeof(buf));
```

### `sync()` / `close()`

`sync()` waits until all written bytes are committed to the card.
`close()` closes the file (and syncs if writing).

```cpp
microSDexp.sync();
microSDexp.close();
```

### `exists(path)` / `fileSize(path)` / `isDirectory(path)`

Query the card without opening a file.

```cpp
if (microSDexp.exists("data.bin")) {
  uint32_t sz = microSDexp.fileSize("data.bin");
  if (!microSDexp.isDirectory("data.bin")) { /* it's a file */ }
}
```

### `mkdir(path)` / `rmdir(path)` / `remove(path)`

Create directories, remove empty directories, or delete files.

```cpp
microSDexp.mkdir("logs");
microSDexp.remove("temp.tmp");
```

### `listDir(path, entries, maxEntries)`

List a directory. Fills an array of `DirEntry` (name, size, isDir).
`n == maxEntries` means **possibly truncated**, not an exact fit. The
listing may contain more entries than the array holds; the return value is
capped at `outCap`. Raise the cap or page through the directory when the
distinction matters.


```cpp
DirEntry entries[16];
uint8_t n = microSDexp.listDir("/", entries, 16);
for (uint8_t i = 0; i < n; i++) {
  Serial.print(entries[i].isDir ? F("D ") : F("F "));
  Serial.print(entries[i].name);
  Serial.print(F(" "));
  Serial.println(entries[i].size);
}
```

### `version()` / `temperatureK()` / `adcPA5()` / `cardInfo()`

Read module status and card information. Both `temperatureK()` and
`adcPA5()` return `0xFFFF` on any failure (bus error, short read, or an
unavailable ADC channel), so check for that before using the value.

```cpp
char ver[16];
microSDexp.version(ver, sizeof(ver));   // e.g. "18.8.19"

uint16_t temp = microSDexp.temperatureK();  // 0xFFFF on error
uint16_t adc  = microSDexp.adcPA5();    // 0xFFFF on error/unavailable

CardInfo info;
microSDexp.cardInfo(&info);   // mounted, FAT type, sectors, free clusters
```

### `setPinMode(pin, mode)` / `writePin(pin, value)`

Control one of the module's expansion pins: `MICROSDEXP_PIN_PA5` (pin 1),
`MICROSDEXP_PIN_PB2` or `MICROSDEXP_PIN_PB3`. Mode `0` is digital output; other mode
values are forwarded to the module unchanged. The mode takes effect immediately
in RAM only — the module never writes EEPROM on a mode change. Change modes as
much as you like and call `savePINMode()` once when the configuration is final.

```cpp
microSDexp.setPinMode(MICROSDEXP_PIN_PB2, 0);
microSDexp.writePin(MICROSDEXP_PIN_PB2, 1);
```

### `savePINMode()`

Persist the currently configured expansion-pin modes and the I²C address to the
module's EEPROM so they survive a reset or power loss. Sends
`MICROSDEXP_CMD_SAVEEEPROM` (`0x1A`, STOP only, no payload); each mode already took
effect in RAM via `setPinMode()`, so this is the one moment the config sticks.
It is **explicit only** — nothing auto-persists on a mode change, so a redundant
call (nothing changed since the last save) is a no-op on the module. When the
pin modes and address are final, call `savePINMode()` once at teardown:

```cpp
microSDexp.setPinMode(MICROSDEXP_PIN_PB2, 0);
microSDexp.writePin(MICROSDEXP_PIN_PB2, 1);
...
microSDexp.savePINMode();   // config is final: write it to EEPROM
```

### `showNeoPixels(pin, grb, pixelCount)`

Drive a WS2812B strip from one expansion pin. Pass raw GRB bytes — three per
pixel, green first — and the module bit-bangs them out with timing derived from
its measured clock.

```cpp
uint8_t strip[8 * 3] = {0};
strip[0] = 0;    // G
strip[1] = 40;   // R
strip[2] = 0;    // B

microSDexp.setPinMode(MICROSDEXP_PIN_PA5, 0);   // required: digital output
microSDexp.bitbangClear();                  // drop any longer earlier frame
microSDexp.showNeoPixels(MICROSDEXP_PIN_PA5, strip, 8);
delay(2 + (8 * 32) / 1000);             // frame is clocked out after the ACK
```

Three things the library cannot do for you:

1. the pin must already be a digital output;
2. `bitbangClear()` before a shorter frame — the module sends every buffered
   byte, so a stale longer frame would light extra pixels;
3. no I2C traffic until the frame is on the wire (~30 µs/pixel plus the latch
   reset), or a following command can split the frame and the tail pixels keep
   their old colour.

Frame limit: the module's workspace is 256 bytes, so a frame is at most
255 bytes (85 pixels). See `examples/NeoPixelBlit/`.

### `bitbangSetMode(pin)` / `bitbangBuffer(offset, data, len)` / `bitbangExecute(profile)` / `bitbangClear()`

The engine underneath `showNeoPixels`, for custom profiles and scripts.
`bitbangBuffer()` splits long payloads into bus-sized workspace writes
(`I2CMICROSD_BITBANG_MAX`: 12 B on TinyWireM, 26 B on AVR `Wire`, 120 B
elsewhere). Profiles: `MICROSDEXP_BITBANG_PROFILE_NEOPIXEL` (0x01) and
`MICROSDEXP_BITBANG_PROFILE_SCRIPT` (0x02). The script profile plays a token
program on the module itself (SET_HIGH, SET_LOW, DELAY_US, DELAY_MS,
LOOP_GOTO) with interrupts masked; see `examples/BitBangScript/` and
`docs/protocol.md`.

```cpp
static const uint8_t blink[] = {
  0x01, 0x04, 200,   // SET_HIGH, DELAY_MS 200
  0x02, 0x04, 200,   // SET_LOW,  DELAY_MS 200
  0x05, 0x00, 5,     // LOOP_GOTO target 0, five passes
};
microSDexp.bitbangSetMode(MICROSDEXP_PIN_PA5);
microSDexp.bitbangBuffer(0, blink, sizeof(blink));
microSDexp.bitbangExecute(MICROSDEXP_BITBANG_PROFILE_SCRIPT);
delay(2100);         // the module is playing it: keep the bus quiet
```

### `setClockTime(y, mo, d, h, mi, s)` / `reboot()` / `format(mode)`

Set the module clock, reboot the module, or format the card (destructive).

### `lastError()` / `stickyError()` / `clearError()` / `fileOpen()`

Check the last error code or whether a file is currently open.

```cpp
if (microSDexp.lastError() != MICROSDEXP_OK) { /* handle */ }
if (microSDexp.stickyError() != MICROSDEXP_OK) { /* a real fault occurred */ }
microSDexp.clearError();   // start a fresh error window
if (microSDexp.fileOpen()) { microSDexp.close(); }
```

`lastError()` is the result of the *most recent* call and may be overwritten by
internal calls (for example, a `listDir()` drain). Use `stickyError()` for the
first failure since `clearError()` when you need an error that internal traffic
cannot hide. `version()` returns `0` with `MICROSDEXP_INVALID` when the caller's
buffer is too small to reach the dotted version token in the banner.

### `readStatus(status)` / `waitForOpComplete(doneBefore, ms)` / `waitForCommitted(target, ms)`

Low-level transport for advanced use: read the raw 12-byte STATUS frame, or
wait on the module's `opDone` counter / committed byte total yourself.

### C-style file API

```cpp
MicroSDExpFile *f = openFile(&microSDexp, "TEST.TXT", "w");
fileWrite(f, buf, len);
fileClose(f);
```

## 6. Build flavors

| Flavor | Define | What you get |
|---|---|---|
| **Full** (default) | — | Everything above. 64 B chunks, 260 char paths. |
| **`I2CSDMODULE_MINIMAL`** | `-DI2CSDMODULE_MINIMAL` | Core I/O + exists/fileSize/isDirectory only. 16 B chunks, 31 char paths. Ideal for 328P (Nano/Uno). |
| **`Tinyi2cStorage`** | `#define Tinyi2cStorage` | ATtiny85/84: 8.3-only filenames, 16 B chunks, culled surface. Uses TinyWireM. |

The pin and bit-bang API (`setPinMode`, `writePin`, `bitbang*`,
`showNeoPixels`) is compiled in every flavor. Only the payload per workspace
write changes with the host's I²C buffer, via `I2CMICROSD_BITBANG_MAX`
(12 B TinyWireM / 26 B AVR `Wire` / 120 B elsewhere); the library splits a
long frame or script across as many writes as needed.

## 7. Error codes

| Code | Meaning |
|---|---|
| `MICROSDEXP_OK` | No error |
| `MICROSDEXP_NO_MODULE` | module not responding |
| `MICROSDEXP_NO_FILE` | No file open |
| `MICROSDEXP_OPEN_FAIL` | Open rejected |
| `MICROSDEXP_CARD_ERR` | Card/filesystem error |
| `MICROSDEXP_QUEUE_FULL` | module queue full |
| `MICROSDEXP_INVALID` | Bad argument |
| `MICROSDEXP_OVERFLOW` | module buffers full |
| `MICROSDEXP_TIMEOUT` | Operation timed out |

## 8. Performance (measured)

Measured with `Scripts/bench_test-v3.py` (JSON `schema_version` 4 (v4 adds `pacing_probe`)) against
module firmware v18.8.19: ATtiny3224 at 20 MHz (fuse `OSCCFG=0x7E`), ESP32 host
driving the raw bench protocol (no Wi-Fi stack in the path). Rates are KiB/s
over the whole operation, with the written data read back and compared byte for
byte.

### What decides the rate: the negotiated card SPI clock

Ten cards, 2008-2023, 241 MiB - 119 GiB, one 20-test run each

(`bench-test-20261116-*`), 256 KB at 1 MHz I2C, KiB/s:

| Negotiated card SPI | Cards | Write / read (KB/s) |

|---|---|---|

| **10 MHz** | 8 of 10 - 241 MiB (2008) to 119 GiB (2020), FAT16/SD2 and FAT32/SDHC | **30.4 - 33.2 / 30.4 - 30.7** |

| **1 MHz** | 2 of 10 - both FAT16/SD2, 1876 MiB | **17.8 - 17.9 / 18.3** |

| Card | Made | FS / class | Capacity | Card SPI | Write / read |

|---|---|---|---|---|---|

| SU256 | 10/2008 | FAT16 / SD2 | 241 MiB | 10 MHz | 30.9 / 30.7 |

| SU01G | 5/2009 | FAT16 / SD2 | 968 MiB | 10 MHz | 32.9 / 30.7 |

| SD02G | 10/2010 | FAT16 / SD2 | 1876 MiB | **1 MHz** | 17.9 / 18.3 |

| SD02G | 10/2010 | FAT16 / SD2 | 1876 MiB | **1 MHz** | 17.8 / 18.3 |

| SU02G | 1/2011 | FAT16 / SD2 | 1886 MiB | 10 MHz | 33.0 / 30.6 |

| (no product string) | 9/2020 | FAT32 / SDHC | 3810 MiB | 10 MHz | 33.2 / 30.7 |

| SD16G | 4/2022 | FAT32 / SDHC | 7454 MiB | 10 MHz | 33.1 / 30.4 |

| SD16G | 3/2023 | FAT32 / SDHC | 15270 MiB | 10 MHz | 33.2 / 30.7 |

| SR128 | 7/2020 | FAT32 / SDHC | 121942 MiB | 10 MHz | 32.7 / 30.5 |

| SD16G | 3/2021 | FAT32 / SDHC | 29818 MiB | 10 MHz | 33.1 / 30.7 |

- **Capacity and FAT type are not the axis.** A 241 MiB 2008 card and a 119 GiB

  2020 card land within 2 % of each other, and three FAT16/SD2 cards reach

  31-33 KB/s because they negotiated a 10 MHz card clock.

- **This retires the earlier "FAT16/SD2 caps near 18 KB/s" claim.** It came from

  two cards that had negotiated 1 MHz card SPI: the class was the correlate, the

  clock was the cause. Read the negotiated `sck` from `CARD_INFO` first.

- **Card-side failures are the card's, not the firmware's.** FORMAT failed on 4

  of 10 cards (`err=3` card error on two, `err=-1` test-budget timeout on two),

  while every speed, integrity, filesystem and recovery test passed on every

  card that mounted.

### Throughput per card and tier (write / read KB/s)

| Card | 100 kHz | 400 kHz | 1 MHz |

|---|---|---|---|

| SU256 241 MiB | 7.7 / 8.2 | 21.0 / 21.0 | 30.9 / 30.7 |

| SU01G 968 MiB | 7.7 / 8.2 | 21.4 / 21.0 | 32.9 / 30.7 |

| SD02G 1876 MiB | 6.7 / 8.1 | 13.9 / 14.2 | 17.9 / 18.3 |

| SD02G 1876 MiB | 6.8 / 8.1 | 14.0 / 14.2 | 17.8 / 18.3 |

| SU02G 1886 MiB | 7.7 / 8.2 | 21.0 / 21.0 | 33.0 / 30.6 |

| (no product string) 3810 MiB | 7.7 / 8.2 | 21.4 / 21.0 | 33.2 / 30.7 |

| SD16G 7454 MiB | 7.7 / 8.2 | 21.3 / 21.0 | 33.1 / 30.4 |

| SD16G 15270 MiB | 7.7 / 8.2 | 21.2 / 21.0 | 33.2 / 30.7 |

| SR128 121942 MiB | 7.6 / 8.2 | 21.2 / 21.0 | 32.7 / 30.5 |

| SD16G 29818 MiB | 7.7 / 8.2 | 21.4 / 21.0 | 33.1 / 30.7 |

At 10 MHz card SPI the 1 MHz tier is ~55 % faster than 400 kHz, so a fast bus

keeps paying; at 1 MHz card SPI the 400 kHz -> 1 MHz step adds only 29 %, and the

card is the limit rather than the bus.

### Write pacing (the best mode is chosen up front)

`apacetest` A/B-tests the four strategies on the card in the fixture (128 KB,

64 B chunks); from firmware v18.8.19 it also applies its winner, and the bench

runner sends a 128 KB probe before the first throughput test:

| Card | Best mode | Best rate (KB/s) | `fixed50` | `flow` (old path) |

|---|---|---|---|---|

| SU256 241 MiB | `adapt` | 38.39 | 20.83 | 31.25 |

| SU01G 968 MiB | `fixed5` | 42.98 | 38.46 | 33.12 |

| SD02G 1876 MiB | `fixed5` | 18.05 | 7.96 | 17.60 |

| SD02G 1876 MiB | `fixed5` | 18.08 | 7.96 | 18.01 |

| SU02G 1886 MiB | `adapt` | 42.75 | 38.46 | 31.50 |

| (no product string) 3810 MiB | `adapt` | 43.18 | 38.51 | 33.39 |

| SD16G 7454 MiB | `fixed5` | 43.11 | 38.51 | 33.31 |

| SD16G 15270 MiB | `adapt` | 43.18 | 38.51 | 33.38 |

| SR128 121942 MiB | `fixed5` | 42.40 | 38.28 | 32.90 |

| SD16G 29818 MiB | `adapt` | 43.16 | 38.50 | 33.27 |

- `adapt` and `fixed5` are within 0.5 % of each other on every 10 MHz-SPI card;
  on the two 1 MHz-SPI cards `fixed5` wins and `fixed50` **halves** the rate.
- The old polled `flow` path the library uses is the slowest mode on 8 of 10
  cards (77-81 % of best) and only competitive on the slow cards.
- **Measured on the bench:** with the probe applied, the 15270 MiB SD16G card
writes a 256 KB file at **43.1 KB/s** instead of 33.2 (+30 %), reads unchanged
at 30.7, and holds 43.1 / 43.2 / 43.2 / 43.2 KB/s at 512 KB / 1 MB / 2 MB /
3 MB. The write band in the card table above is a floor, not a ceiling.

### Read drains (v18.8.21, drain both TX buffers per command)

The module has two staggered 128 B TX buffers (128 B behind each other), so a
256 KB file has **1024 drains** — exactly two 128 B hops each — which is half
the v18.8.20 count (2048) at 256 B/drain. The read drain is still the slow,
STATUS-poll-bound part of a bulk read, so draining more per command cuts the
polling and latency in half.

`read(buf, len)` is the only read entry point: it does an uninterrupted drain
loop and returns once it has `len` bytes, hits EOF (COMPLETE), or errors. It
drains up to the configured chunk bytes per command, so it internally loops
fewer times at 256 than at 128.

To take advantage, call `setReadChunkBytes(256)` after enlarging the receive
buffer. By default the read chunk is 128 — the safe `Wire` receive-buffer size
on the Arduino side of the I2C bus (requestFrom clamps to bufferSize, default
128), which cannot grow; `setReadChunkBytes(256)` after
`Wire.setBufferSize(256)` enables the full drain at 256 B per command:

  - Read once, ask for up to `sizeof(buf)`; `read()` drains up to 256 of it per
    command when the chunk is 256 (fewer, longer drains instead of many short
    ones at 128).
  - `Wire.setBufferSize(256)` on ESP32 is required for a 256 B
    `requestFrom` to succeed — otherwise it returns 0 and `read()` retries the
    drain once at 128 instead of stalling.

Without `setReadChunkBytes(256)` (and `Wire.setBufferSize(256)` on ESP32) the
download stays at the default 128-byte chunk — still correct, just twice the
drains and about twice the STATUS polling.

### Per-size grid (SD16G 7454 MiB, 10 MHz card SPI)

| File | 100 kHz write / read | 400 kHz write / read | 1 MHz write / read |
|---|---|---|---|
| 256 B | 1.9 / 5.8 | 11.9 / 10.9 | 14.7 / 13.2 |
| 2 KB | 7.3 / 7.8 | 18.2 / 18.9 | 25.0 / 26.3 |
| 10 KB | 7.6 / 8.1 | 20.6 / 20.5 | 31.1 / 29.8 |
| 256 KB | 7.7 / 8.2 | 21.4 / 21.0 | **33.1 / 30.4** |

- **Peak sustained: 33.1 KB/s write, 30.4 KB/s read**, flat from 256 KB to
  3 MB — no degradation over a 3 MB round trip (193.9 s). A 256 KB file at
  1 MHz takes 7.7 s to write, 8.4 s to read, 16.2 s for the round trip.
- **Scaling:** 100 kHz → 1 MHz is ×4.30 on write and ×3.71 on read; 400 kHz →
  1 MHz still adds ~55 % write and ~45 % read. With a card that can keep up,
  the fast tiers pay off — unlike a slow card, which flattens the curve (see
  the card note below).
- **The bus is still the spare capacity at 1 MHz:** measured I²C bit-rate
  utilisation is 27.1 % for a 256 KB transfer (43.8 % at 400 kHz, 62.9 % at
  100 kHz). Draining staged read bytes is ~95 % of a bulk read; pushing write
  chunks is ~11.5 %.
- **Write pacing is now selected, not assumed:** the bench probes the four
  modes on the card up front and applies the winner (`gPaceMode`), then runs the
  throughput tests in it. On 10 MHz-SPI cards `adapt` and `fixed5` tie within
  0.5 % (42.4-43.2 KB/s on 128 KB); the polled `flow` path is 23 % behind them
  and `fixed50` halves the rate on the two 1 MHz-SPI cards. The library's own
  flow control is unchanged - this is measured headroom, not a library change.
- **Check the negotiated card SPI clock first.** `CARD_INFO` reports FAT type,
  card class and the negotiated card SPI clock; of the three, the clock is what
  moves the rate: eight cards across FAT16/SD2 and FAT32/SDHC reach 31-33 KB/s at
  10 MHz card SPI, while the two cards that negotiated 1 MHz card SPI sit at
  17.9/18.3 KB/s. Capacity from 241 MiB to 119 GiB changes nothing.
- **Small transfers are latency-bound:** a 256 B round trip is 36 ms at 1 MHz,
  44 ms at 400 kHz, 177 ms at 100 kHz.

Full grid, per-tier times, pacing detail and the JSON field map:
`docs/metrics.md`.

## 9. Examples

The library includes ready-to-run examples:

| Example | What it demonstrates |
|---|---|
| `BasicReadWrite` | 64 KB round-trip with CRC verification |
| `FileSizeCheck` | Query file size, sized read |
| `LongFileName` | Long filenames, nested directories |
| `AbruptRecovery` | Survive mid-write power loss |
| `NeoPixelBlit` | WS2812B strip over the bit-bang engine |
| `BitBangScript` | Token scripts for timed pin edges |
| `WebSDModule` | ESP32 Wi-Fi file explorer (sync) |
| `WebSDModuleAsync` | ESP32 Wi-Fi file explorer (async) |
| `WebSDModuleEsp8266` | ESP8266 slim web test |
| `NanoMinimal` | I2CSDMODULE_MINIMAL on Nano/Uno |
| `Tiny85_16B` | ATtiny85 with Tinyi2cStorage |

Each example folder contains a `.ino` sketch and a `README.md` with run
instructions.

## 10. Troubleshooting

| Symptom | Likely cause | Fix |
|---|---|---|
| `begin()` returns false | Wrong address, no common GND, mixed 3.3 V/5 V | Check `0x6E` with an I²C scanner; use 3.3 V *or* 5 V, not both |
| Small file OK, large file truncates | Power brown-out under SD write load | Power from 5 V *or* 3.3 V (one only); never double-power |
| `lastError() == MICROSDEXP_TIMEOUT` | Bus too slow for the operation | Lower speed to 100/400 kHz, or increase timeout |
| `MICROSDEXP_OVERFLOW` | Writes faster than the module can commit | Slow down; the library flow-paces automatically |
| Card not mounted | exFAT card, or card not formatted | Reformat to FAT16/FAT32 on a PC |
| Strip stays dark | Pin not a digital output, or wrong data pin | `setPinMode(pin, 0)` first; check the strip's DIN is on that pin |
| Last pixels show an old colour | A command reached the module mid-frame | Wait a frame time after `showNeoPixels()` before the next I²C call |

## Multiple modules / instance independence

Each `I2CmicroSD` object owns its active file handle and I/O scratch buffer, so
you can drive more than one module on the same bus without cross-talk:

```cpp
I2CmicroSD moduleA, moduleB;
moduleA.begin(0x6E, 400000);
moduleB.begin(0x6C, 400000);

MicroSDExpFile *fa = openFile(&moduleA, "A.TXT", "w");
MicroSDExpFile *fb = openFile(&moduleB, "B.TXT", "w");
// fa and fb are distinct; each stays bound to its own module.
```

`activeFile()` returns the handle owned by an instance. The C-style `openFile()`
and `fileWrite()`/`fileRead()`/`fileClose()` helpers are unchanged.

For memory-constrained single-instance AVR builds, define
`I2CMICROSD_GLOBAL_STATE=1` before including the library (or pass
`-DI2CMICROSD_GLOBAL_STATE=1`). That restores the legacy single shared handle
and scratch buffer. Only use it when your sketch has exactly one
`I2CmicroSD` instance.

## Blocking behavior (important)

Most high-level methods are **synchronous**: they poll the module's STATUS
frame in a `delay()` loop until the operation completes or a timeout expires.
They do not sleep the whole time (the I²C bus stays responsive at the protocol
level), but your sketch/application **is blocked** for the duration. Plan for
this with watchdogs, real-time loops, cooperative schedulers and ESP32 tasks.

Timeouts scale up on slow buses (`base × 100000 / I2C_Hz`, floor `base`, 2× below
50 kHz) and are **capped at 120 s** by the host. The ESP32 gateway's `cardinfo`
shows the configured bus clock.

| Method | Typical wait | Worst case |
|---|---|---|
| `begin()` | ~1.5 s | 10 mount attempts × 150 ms + STATUS probes |
| `readStatus()` | one I²C transaction | no loop |
| `waitForOpComplete()` | 15 s | 120 s cap |
| `waitForCommitted()` | 30 s | 120 s cap |
| `openWrite()` / `openRead()` | one op wait | up to 6 × (close-flush barrier + op wait + 200 ms) — potentially minutes |
| `openAppend()` | none | local state only |
| `write()` | ~0.8 s per 64 B block (flow poll) | 400 attempts × 2 ms per block; append adds one op wait per chunk |
| `read()` | until bytes arrive | 30 s, up to 120 s cap |
| `sync()` | until bytes commit | 30 s, up to 120 s cap |
| `close()` | sync + one op wait | ~45 s typical, up to two capped waits |
| `format()` | destructive, long | base 300 s but capped to 120 s per wait |
| `mkdir/rmdir/remove/exists/isDirectory/fileSize/version/firmwareBanner/cardInfo/listDir` | one op wait | 15 s, up to 120 s cap |
| `bitbang*()` / `showNeoPixels()` / `savePINMode()` | one I²C transaction | module-side execution is not awaited |
| `diagnostics()` | a few STATUS reads | no wait loops |

Feed any hardware watchdog around `format()` and the open/write/sync/close
group. If you cannot afford to block, use the Arduino non-blocking API below.

## Non-blocking API (Arduino)

For applications that cannot block — watchdog-fed loops, RTOS tasks, sensor
sampling — the library offers submit/poll primitives. They never sleep: each
`begin*()` submits one command, and `pollOp()` performs a single STATUS read.
Only one async operation may be pending at a time.

```cpp
I2CmicroSD microSDexp;
MicroSDExpOp op;

void setup() {
  Serial.begin(115200);
  Wire.begin();
  microSDexp.begin(0x6E, 400000);
  microSDexp.beginOpenWrite("ASYNC.TXT", op);
}

void loop() {
  static bool opened = false;
  if (!opened) {
    int r = microSDexp.pollOp(op);
    if (r == MICROSDEXP_ASYNC_BUSY) return;   // try again next pass
    if (r != MICROSDEXP_ASYNC_OK) { /* handle error */ }
    opened = true;
  }
  // Move only what the module can accept right now (0 = try again later).
  size_t n = microSDexp.writeNow(data, len);
  ...
}
```

`writeNow()` / `readNow()` return the bytes actually moved in this call — zero
means "would block", not failure. Use `committedBytes()` to know when pushed
bytes are on the card, then `beginClose(op)` and `pollOp(op)` to finish.

Available calls: `beginOpenWrite`, `beginOpenRead`, `beginClose`, `beginFormat`,
`beginQuery`, `pollOp`, `writeNow`, `readNow`, `committedBytes`.

The API is **included by default on full builds** and **excluded by default on
`I2CSDMODULE_MINIMAL` / `Tinyi2cStorage`** to save flash. Override explicitly
with `-DI2CMICROSD_NO_ASYNC=0` or `=1`. See `examples/AsyncWrite`.

## Checked queries (return semantics)

`exists()` and `fileSize()` must return a value even when the I²C command
fails, so `false` / `0` can mean either "no such file" or "communication
error". Use the checked overloads when that distinction matters — they return
`true` only when the command succeeded and write the answer through `out`:

```cpp
bool present = false;
if (microSDexp.exists("A.TXT", &present)) {
  // present is meaningful
} else {
  // I2C/card/path error: inspect lastError()
}

uint32_t size = 0;
if (microSDexp.fileSize("A.TXT", &size)) { /* size is valid */ }

bool dir = false;
if (microSDexp.isDirectory("DIR", &dir)) { /* dir is valid */ }
```

This matches `cardInfo(CardInfo *out)`, which already uses the same shape.
`lastCallOk()` is a shorthand for `lastError() == MICROSDEXP_OK`. The original
one-argument forms are unchanged and remain the convenient choice when a
failed query can simply be treated as "no".

## Diagnostics

`diagnostics()` prints a one-page health report to any `Print` stream — handy
for customer troubleshooting:

```cpp
#include <Wire.h>
#include <I2C_microSD_Expansion.h>
I2CmicroSD microSDexp;

void setup() {
  Serial.begin(115200);
  Wire.begin();
  microSDexp.begin(0x6E, 400000);
  microSDexp.diagnostics(Serial);
}
void loop() {}
```

```text
I2C microSD Expansion
---------------------
Module detected:   yes
Firmware version:  18.8.23
Protocol version:  2
SD card detected:  yes
Filesystem:        FAT32
Capacity:          3810.0 MiB / 3.72 GiB
Free space:        3801.9 MiB / 3.71 GiB
I2C address:       0x6E
I2C speed:         400 kHz (configured)
Communication:     OK
```

It is safe to call when `begin()` failed; unreadable fields show as `n/a`.

## 12. Documentation

Full API documentation is published at https://i2c-microsd-expansion.readthedocs.io/ and can be built locally with Sphinx from docs/.

---

## 11. License

MIT. Not affiliated with the SD Association.
