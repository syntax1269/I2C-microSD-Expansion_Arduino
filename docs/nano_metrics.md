# Arduino Nano (ATmega328P, COM6) — serial-only metrics

No WiFi/network on Nano: all feedback is **Serial 115200 over COM6** (CH340 USB). 
Bridge re-used single-master (same ATtiny2224 board as ESP8266/ESP32 benches).

## Wiring (sketch owns Wire)

| Nano (5 V) | Bridge (ATtiny3224) |
|---|---|
| A4 (SDA) | PA2 (SDA) |
| A5 (SCL) | PA3 (SCL) |
| GND | GND (common) |

Bridge from its 3.3 V rail (5 V in from Nano `5V` allowed, do not double-power). Pull-ups: one set of 4.7 kΩ SDA/SCL → 5 V (400 kHz TWI max on AVR; 2.4 kΩ only helps at 1 MHz which AVR TWI can't reach). No discrete shifter (bridge PCB shifts).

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
- **SRAM:** Nano build = **862 B globals (41% of 2 KB)** + 64 B AVR Wire buffers (2×32). Host library alone ≈ 600–800 B RAM and 12–13 KB flash. That compares to a full SdFat stack: ~8 KB FAT cache + 2×512 B sector buffers + stack, before any app code. This host streams the file through 64 B/128 B stack windows and verifies as it goes, which fits the 328P (2 KB SRAM, 32 KB flash) with headroom.

## Repro

`Copy-Item tests\NanoSweep\NanoSweep.ino src\main.cpp; pio run -e nano -t upload` (COM6, 57600 upload baud, 115200 monitor). Add `Wire.begin()` before `bridge.begin()` in every sketch — library keeps default pins only.
