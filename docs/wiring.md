# Wiring

## module ↔ host (direct — no external shifter)

The module PCB carries 5 V / 3.3 V level handling (NVT2002 bidirectional
shifter); 3.3k pull-up resistors are fitted on the module (disable via underside trace cut); use your
host/MCU internal pull-ups. Host hookup is **direct**:
`SDA↔SDA`, `SCL↔SCL`, common `GND`. Do **not** add a discrete level shifter
and do **not** add external pull-ups. The shifter mates with a 3.3 V host
*or* a 5 V host — pick one, not both (don't tie 3.3 V and 5 V systems to
the same bus).

| Wire | Host example (ESP32) | module (I²C microSD Expansion) |
|---|---|---|
| SDA | GPIO21 | PA2 |
| SCL | GPIO22 | PA3 |
| GND | GND | GND |
| Supply (OR) | **5V in *or* 3.3V in — choose one** | 5V to regulator / 3.3V to rail |

- **Power (critical):** feed **5V *or* 3.3V, never both**. 5V drives the
  onboard HMIC5225-3.3 regulator (3.3V out to ATtiny/SD); 3.3V drives the
  regulated rail directly (regulator idles via reverse-leakage protection).
  Never feed 5 V into the 3.3 V net. Power the host from its own supply
  with common GND.
- **Pull-ups:** **3.3k fitted on module** (disable via underside trace cut if host supplies its own). — use host/MCU internal pull-ups (add no externals).
- **Address:** default `0x6E`. The module honors live `I2C_SET_ADDR` (`0x6A–0x6F`); the library probes `0x6E` first, then the range, and `begin(addr, sclHz)` can pin a specific address.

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

- FAT16/FAT32 with LFN, 128 B module blocks, 5 MHz SPI ceiling. Cards >32 GiB may need exFAT on a PC first — reformat to FAT32 before use.
- `format()` is **explicit only** (no token); guards live in sketch/UI code.



