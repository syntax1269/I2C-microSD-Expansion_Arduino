# Wiring

## module ↔ host (direct — no external shifter)

The module PCB carries 5 V / 3.3 V level handling (NVT2002 bidirectional
shifter) and ships with **3.3k I²C pull-ups fitted** (sized for Fm+/1 MHz).
Leave them in place; if your host already supplies pull-ups, cut the module's
underside trace instead of stacking resistances. Host hookup is **direct**:
`SDA↔SDA`, `SCL↔SCL`, common `GND`. Do **not** add a discrete level shifter
or extra external pull-ups. The shifter mates with a 3.3 V host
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
- **Pull-ups:** **3.3k fitted on module** (Fm+ sized). Leave them fitted; cut the underside trace only if the host supplies its own. Add no externals.
- **Address:** default `0x6E`. The module honors live `I2C_SET_ADDR` (`0x6A–0x6F`); `begin()` probes `0x6E` first, then the range, but adopts a fallback address only after confirming a rev-2 STATUS frame with bounded state/error and a dotted version token — an unrelated 12-byte responder is not mistaken for the module. `begin(addr, sclHz)` can pin a specific address.

## Speeds (measured)

End-to-end throughput from `Scripts/bench_test-v3.py` (2026-11-16 run) on
firmware v18.8.19, 20 MHz module, **FAT32 SDHC card with a 10 MHz card SPI**.
KiB/s, write / read, with the data read back and compared byte for byte. Full
grid and method: `docs/metrics.md`.

| Mode | Clock | 256 KB | 10 KB | 2 KB | 256 B |
|---|---|---|---|---|---|
| `Sm` (Standard-mode) | 100 kHz | 7.7 / 8.2 | 7.6 / 8.1 | 7.3 / 7.8 | 1.9 / 5.8 |
| `Fm` (Fast-mode) | 400 kHz | 21.4 / 21.0 | 20.6 / 20.5 | 18.2 / 18.9 | 11.9 / 10.9 |
| `Fm+` (Fast-mode-Plus) | 1 MHz | **33.1 / 30.4** | 31.1 / 29.8 | 25.0 / 26.3 | 14.7 / 13.2 |

- All three tiers are proven end-to-end, and the 1 MHz rate holds flat from
  256 KB to 3 MB. Classic AVR TWI hosts cap at 400 kHz (≈21 KB/s on this
  card); `Tinyi2cStorage` (USI) is ≤100 kHz only and may fall back to
  `50/25/10 kHz Sm` per NXP UM10204 (see `docs/protocol.md`). Public docs call
  ≤100 kHz `Sm (≤100 kHz)` — never "Low-Speed".
- **The negotiated card SPI clock sets the ceiling as much as the bus.** Ten
  cards measured on 2026-11-16: those that negotiated 10 MHz card SPI reach
  31–33 KB/s write / 30.4–30.7 read at 1 MHz I²C whether they are FAT16/SD2 or
  FAT32/SDHC and whether they hold 241 MiB or 119 GiB; the two that negotiated
  1 MHz card SPI sit at 17.9 / 18.3 KB/s. Check `CARD_INFO` (`sckHz`, FAT type,
  card class) before chasing the I²C clock — `docs/metrics.md` has the per-card
  matrix.
- Small transfers are latency-bound: a 256 B round trip costs 36 ms at 1 MHz,
  44 ms at 400 kHz, 177 ms at 100 kHz.
- Library uses whatever `Wire.setClock()` the sketch configures (via
  `begin(addr, sclHz)`); there is no clock setup inside the library besides
  that call.

## Expansion pins (PA5 / PB2 / PB3)

| Pin | Board pin | Extras |
|---|---|---|
| PA5 | 1 | ADC input (`adcPA5()`, VREF 1.024 V) — the NeoPixel default |
| PB2 | — | digital in/out, NeoPixel alternative |
| PB3 | — | digital in/out, NeoPixel alternative (no ADC on the 3224) |

- **Digital output:** `setPinMode(pin, 0)` then `writePin(pin, 0|1)`. Modes
  apply in RAM immediately; nothing is persisted on a mode change. Call
  `savePINMode()` once when the pin configuration is final to write it to
  EEPROM (explicit `0x1A`).
- **NeoPixel (WS2812B):** wire DIN to the pin, common GND, strip `V+` from
  3.3 V or 5 V. `showNeoPixels(pin, grb, count)` sends raw GRB triplets; up to
  **85 pixels** per frame (255 of the 256-byte workspace).
  - ~330 Ω in series with DIN and 1000 µF across the strip supply.
  - **5 V strips need a level shifter on DIN** — the pins are 3.3 V logic.
  - The module clocks the frame out *after* it ACKs the execute command: leave
    a frame time (~30 µs/pixel + latch reset) before the next I²C command, or
    the frame can be split and the tail pixels keep their old colour.
  - Clear the workspace (`bitbangClear()`) before a shorter frame: the module
    sends every buffered byte, so a longer earlier frame would light extra
    pixels.
- **Timed edges:** the same pins run token scripts on the module
  (`MICROSDEXP_BITBANG_PROFILE_SCRIPT`) with interrupts masked — see
  `examples/BitBangScript/` and `docs/protocol.md`. The bridge watchdog is
  8.2 s, so keep a script well inside that.

## SD card

- FAT16/FAT32 with LFN, 128 B module blocks. The module probes card clocks up
  to Fcpu/2 (10 MHz at 20 MHz) and keeps the fastest that write-verifies.
  Throughput tracks **FAT type and card class** first, card clock second:
  FAT16/SD2 sits near 18 KB/s even at 10 MHz, FAT32/SDHC reaches 30–36 KB/s.
  Prefer an SDHC/SDXC card formatted FAT32. Cards >32 GiB may need exFAT on a
  PC first — reformat to FAT32 before use.
- `format()` is **explicit only** (no token); guards live in sketch/UI code.
