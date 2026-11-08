# Wiring

## Bridge ↔ host (direct — no external shifter)

The bridge PCB already carries correct 5 V / 3.3 V level handling on **both**
logic sides (bridge rail = 3.3 V native SD + 3.3 V logic). Host hookup is
**direct**: `SDA↔SDA`, `SCL↔SCL`, common `GND`, host supply on the host side,
bridge 3.3 V rail on the bridge side. Do **not** add a discrete level shifter.

| Wire | Host example (ESP32) | Bridge (ATtiny3224) |
|---|---|---|
| SDA | GPIO21 | PA2 |
| SCL | GPIO22 | PA3 |
| GND | GND | GND |
| Supply | host 3.3 V / 5 V logic | bridge 3.3 V rail |

- **Pull-ups:** `2.4 kΩ–4.7 kΩ` from SDA and SCL to the host supply (on either the host or the bridge side — one set total). At 1 MHz use `2.4 kΩ`.
- **Address:** default `0x6E`. The bridge honors live `I2C_SET_ADDR` (`0x6A–0x6F`); the library probes `0x6E` first, then the range, and `begin(addr, sclHz)` can pin a specific address.

## Speeds

| Mode | Clock | Wire time per 64 B | Throughput (bench) |
|---|---|---|---|
| `Sm` (Standard-mode) | 100 kHz | ≈ 5.1 ms | write ≈ 8.8 KB/s, read ≈ 8.5 KB/s |
| `Fm` (Fast-mode) | 400 kHz | ≈ 1.4 ms | write ≈ 17.7 KB/s, read ≈ 17.1 KB/s |
| `Fm+` (Fast-mode-Plus) | 1 MHz | ≈ 0.6 ms | write ≈ 22.5 KB/s, read ≈ 23.0 KB/s |

- All three are proven end-to-end on the bench (ESP32 harness, 0 mismatches to 3 MB). Classic AVR TWI hosts cap at 400 kHz (≈17 KB/s).
- `Tinyi2cStorage` (USI) is **≤100 kHz only** and may fall back to `50/25/10 kHz Sm` per NXP UM10204 (see `docs/protocol.md`). Public docs call ≤100 kHz `Sm (≤100 kHz)` — never "Low-Speed".
- Library uses whatever `Wire.setClock()` the sketch configures (via `begin(addr, sclHz)`); there is no clock setup inside the library besides that call.

## SD card

- FAT16/FAT32 with LFN, 128 B bridge blocks, 5 MHz SPI ceiling. Cards >32 GiB may need exFAT on a PC first — reformat to FAT32 before use.
- `format()` is **explicit only** (no token); guards live in sketch/UI code.
