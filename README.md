# I²C microSD Expansion — Arduino Host Library

**SD-card storage for any Arduino board over just 2 wires (I²C).**

The I²C microSD Expansion module gives your microcontroller full FAT file
storage on a micro-SD card — create, append, list, and stream files — without
running a FAT stack, SPI driver, or level shifter on your host. The module
owns the card; your sketch speaks plain I²C.

## 1. What it does

| You want… | Without the module | With the module |
|---|---|---|
| Write a file | SdFat + SPI + 4+ pins + shifter | `open("log.csv", "a") → write() → close()` |
| Read a file | Same, plus RAM for buffers | `open("data.bin", "r") → read()` |
| List a directory | FAT directory parsing | `listDir("/")` returns entries |
| Check card info | Mount volume, read CSD | `cardInfo()` returns capacity + FAT type |
| Long filenames | LFN support adds code size | Works out of the box (259 char paths) |

One file is open at a time (by design). `close()` waits until the data is
actually committed to the card — no surprises on power-off.

## 2. Quick start

```cpp
#include <I2C_microSD_Expansion.h>
#include <Wire.h>

I2CmicroSD module;

void setup() {
  Serial.begin(115200);
  Wire.begin();        // sketch owns the bus pins
  if (!module.begin(0x6E, 400000)) {
    Serial.println(F("module not found"));
    return;
  }

  // Write a file
  File *w = openFile(&module, "HELLO.TXT", "w");
  if (w) {
    fileWrite(w, (const uint8_t *)"HELLO-WORLD", 11);
    fileClose(w);
  }

  // Read it back
  File *r = openFile(&module, "HELLO.TXT", "r");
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

## 5. API reference

### `begin(address, clockHz)`

Probe the module on the I²C bus. Returns `true` when the module responds.

```cpp
if (!module.begin(0x6E, 400000)) { /* handle error */ }
```

### `openWrite(path)` / `openRead(path)` / `openAppend(path)`

Open a file for write (create/truncate), read, or append. Returns `true` on
success. Only one file may be open at a time.

```cpp
module.openWrite("data.log");
module.openRead("config.txt");
module.openAppend("log.csv");   // each write() is atomic
```

### `write(buf, len)` / `read(buf, len)`

Read or write bytes to the open file. Writes are flow-paced automatically.
Returns the number of bytes transferred.

```cpp
uint8_t payload[] = {1, 2, 3, 4, 5};
module.write(payload, sizeof(payload));

uint8_t buf[64];
size_t got = module.read(buf, sizeof(buf));
```

### `sync()` / `close()`

`sync()` waits until all written bytes are committed to the card.
`close()` closes the file (and syncs if writing).

```cpp
module.sync();
module.close();
```

### `exists(path)` / `fileSize(path)` / `isDirectory(path)`

Query the card without opening a file.

```cpp
if (module.exists("data.bin")) {
  uint32_t sz = module.fileSize("data.bin");
  if (!module.isDirectory("data.bin")) { /* it's a file */ }
}
```

### `mkdir(path)` / `rmdir(path)` / `remove(path)`

Create directories, remove empty directories, or delete files.

```cpp
module.mkdir("logs");
module.remove("temp.tmp");
```

### `listDir(path, entries, maxEntries)`

List a directory. Fills an array of `DirEntry` (name, size, isDir).

```cpp
DirEntry entries[16];
uint8_t n = module.listDir("/", entries, 16);
for (uint8_t i = 0; i < n; i++) {
  Serial.print(entries[i].isDir ? F("D ") : F("F "));
  Serial.print(entries[i].name);
  Serial.print(F(" "));
  Serial.println(entries[i].size);
}
```

### `version()` / `temperatureK()` / `adcPA5()` / `cardInfo()`

Read module status and card information.

```cpp
char ver[16];
module.version(ver, sizeof(ver));   // e.g. "18.7.6"

uint16_t temp = module.temperatureK();
uint16_t adc  = module.adcPA5();

CardInfo info;
module.cardInfo(&info);   // mounted, FAT type, sectors, free clusters
```

### `setClockTime(y, mo, d, h, mi, s)` / `reboot()` / `format(mode)`

Set the module clock, reboot the module, or format the card (destructive).

### `lastError()` / `fileOpen()`

Check the last error code or whether a file is currently open.

```cpp
if (module.lastError() != MODULE_OK) { /* handle */ }
if (module.fileOpen()) { module.close(); }
```

### C-style file API

```cpp
File *f = openFile(&module, "TEST.TXT", "w");
fileWrite(f, buf, len);
fileClose(f);
```

## 6. Build flavors

| Flavor | Define | What you get |
|---|---|---|
| **Full** (default) | — | Everything above. 64 B chunks, 260 char paths. |
| **`I2CSDMODULE_MINIMAL`** | `-DI2CSDMODULE_MINIMAL` | Core I/O + exists/fileSize/isDirectory only. 16 B chunks, 31 char paths. Ideal for 328P (Nano/Uno). |
| **`Tinyi2cStorage`** | `#define Tinyi2cStorage` | ATtiny85/84: 8.3-only filenames, 16 B chunks, culled surface. Uses TinyWireM. |

## 7. Error codes

| Code | Meaning |
|---|---|
| `MODULE_OK` | No error |
| `MODULE_NO_MODULE` | module not responding |
| `MODULE_NO_FILE` | No file open |
| `MODULE_OPEN_FAIL` | Open rejected |
| `MODULE_CARD_ERR` | Card/filesystem error |
| `MODULE_QUEUE_FULL` | module queue full |
| `MODULE_INVALID` | Bad argument |
| `MODULE_OVERFLOW` | module buffers full |
| `MODULE_TIMEOUT` | Operation timed out |

## 8. Examples

The library includes ready-to-run examples:

| Example | What it demonstrates |
|---|---|
| `BasicReadWrite` | 64 KB round-trip with CRC verification |
| `FileSizeCheck` | Query file size, sized read |
| `LongFileName` | Long filenames, nested directories |
| `AbruptRecovery` | Survive mid-write power loss |
| `WebSDModule` | ESP32 Wi-Fi file explorer (sync) |
| `WebSDModuleAsync` | ESP32 Wi-Fi file explorer (async) |
| `WebSDModuleEsp8266` | ESP8266 slim web test |
| `NanoMinimal` | I2CSDMODULE_MINIMAL on Nano/Uno |
| `Tiny85_16B` | ATtiny85 with Tinyi2cStorage |

Each example folder contains a `.ino` sketch and a `README.md` with run
instructions.

## 9. Troubleshooting

| Symptom | Likely cause | Fix |
|---|---|---|
| `begin()` returns false | Wrong address, no common GND, mixed 3.3 V/5 V | Check `0x6E` with an I²C scanner; use 3.3 V *or* 5 V, not both |
| Small file OK, large file truncates | Power brown-out under SD write load | Power from 5 V *or* 3.3 V (one only); never double-power |
| `lastError() == MODULE_TIMEOUT` | Bus too slow for the operation | Lower speed to 100/400 kHz, or increase timeout |
| `MODULE_OVERFLOW` | Writes faster than the module can commit | Slow down; the library flow-paces automatically |
| Card not mounted | exFAT card, or card not formatted | Reformat to FAT16/FAT32 on a PC |

## 10. License

MIT. Not affiliated with the SD Association.



