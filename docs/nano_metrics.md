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

## Repro

`Copy-Item examples\BasicReadWrite\BasicReadWrite.ino src\main.cpp; pio run -e nano -t upload` (COM6, 57600 upload baud, 115200 monitor). Add `Wire.begin()` before `bridge.begin()` in every sketch — library keeps default pins only.
