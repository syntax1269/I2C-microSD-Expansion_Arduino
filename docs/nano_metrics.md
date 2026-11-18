# Arduino Nano (ATmega328P, COM6) — serial-only metrics

> **Measured on module firmware 18.7.6.** For the current firmware (v18.8.19)
> grid, bit-rate utilisation and the 85-pixel NeoPixel limits, see
> `docs/metrics.md`. The Nano figures below remain valid for the AVR caps
> (16 B writes / 32 B reads) that still apply.

No WiFi/network on Nano: all feedback is **Serial 115200 over COM6** (CH340 USB). 
module re-used single-master (same I²C microSD Expansion board as ESP8266/ESP32 benches).

## Wiring (sketch owns Wire)

| Nano (5 V) | module (I²C microSD Expansion) |
|---|---|
| A4 (SDA) | PA2 (SDA) |
| A5 (SCL) | PA3 (SCL) |
| GND | GND (common) |

Power the module from **5V *or* 3.3V — pick one, never both** (bench used Nano `5V` via the regulator; a 3.3V supply feeds the rail directly while the HMIC5225 idles). Never feed 5V into the 3.3V net, never double-power both. 3.3k pull-ups fitted on module (disable via underside trace cut if host supplies its own); 3.3k over 4.7k for FM+ (1 MHz). No discrete shifter (module NVT2002 shifter handles either host logic level).

## Measured on this card

- `begin 0x6E OK`, `STATUS rev=2 state=5`, `version 18.7.6` at 400 kHz.
- `mkdir/isDir/listDir` OK, small-op battery OK.
- 5 B write + 11 B append→read = `HELLO-WORLD` byte-identical.
- 64 KB `Example64K.BIN` **PASS** at 400 kHz: write 6 733 ms (~9.5 KB/s), read `mismatches=0 hash=D660AF09` with AVR 32-byte-safe caps (16 B writes, 32 B reads per `CMD_READ`). At 100 kHz the same bulk test preserves hash (slower wire time per 64 B block).
- **Sustained sweep (tests/NanoSweep, stream-validate, no whole-file RAM):** all PASS, byte-identical both clocks:
  | Size | 400 kHz W/R (ms) | 400 kHz KB/s | 100 kHz W/R (ms) | 100 kHz KB/s |
  |---|---|---|---|---|
  | 128 KB | 13407/11565 | **9.5 / 11.0** | 29622/24298 | **4.3 / 5.2** |
  | 256 KB | 26856/23119 | **9.5 / 11.0** | 59231/48583 | **4.3 / 5.2** |
  | 512 KB | 53624/46222 | **9.5 / 11.0** | 118472/97159 | **4.3 / 5.2** |
  Patterns/hashes: `25F70869`, `38A7EB93`, `821129F9` (same bytes both clocks, mismatches 0). So even an under-powered 328P (2 KB SRAM) streams half-MB files through 16 B/32 B AVR caps without a SdFat stack.
- **SRAM/Flash (328P, -DI2CSDMODULE_MINIMAL core build):** Nano sweep build = **1002 B total SRAM (48.9%) / 12 108 B total flash**. `WireOnly` baseline (core+Serial+Wire) = 366 B / 2 788 B. **Library-only host split ≈ 636 B SRAM / ≈8.0–8.5 KB flash** (library object ≈450 B SRAM incl. `_appendPath[31]` + shared `g_shared[32]`, rest is app buffers). SdFat reference (Nano, direct SPI): **FAT16/32 11.9 KB flash / 855 B SRAM**, exFAT 14.9 KB / 895 B — the module offloads the filesystem, halving host cost.

## Repro

`Copy-Item tests\NanoSweep\NanoSweep.ino src\main.cpp; pio run -e nano -t upload` (COM6, 57600 upload baud, 115200 monitor). Add `Wire.begin()` before `microSDexp.begin()` in every sketch — library keeps default pins only.



