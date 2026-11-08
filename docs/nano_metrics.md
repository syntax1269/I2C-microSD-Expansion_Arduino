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
- 64 KB `Example64K.BIN` at 100 kHz/400 kHz: `fileClose FAIL` today, truncates to 124 B — open/write accept, commit never reaches 64 KB. Small files pass, 64 KB needs AVR flow-pacing (2 ms poll × 400 attempts) and brown-out hardening (external 5 V for bridge) work. No curl fallback: Nano tests end at serial.

## Repro

`Copy-Item examples\BasicReadWrite\BasicReadWrite.ino src\main.cpp; pio run -e nano -t upload` (COM6, 57600 upload baud, 115200 monitor). Add `Wire.begin()` before `bridge.begin()` in every sketch — library keeps default pins only.
