# ATtiny3224 I2C SD Bridge — Host Library

Host-side Arduino library (`Wire` master) for the **ATtiny3224 I2C SD Card Bridge**.

**Requires bridge firmware >= 18.7.6 (protocol rev 2).**

> Phase 3 — M0 scaffold. Empty library builds clean on both toolchains; protocol core lands in M1.

## Tinyi2cStorage (Tier 3 — compile-verified, hardware pending)

`#define Tinyi2cStorage` + **TinyWireM v1.1.4** master (USI, ≤100 kHz, Sm fallback 50/25/10 kHz): 8.3 only, one `/` max, 16 B cast-in-place chunks, curtailed surface (culled: `isDirectory`/`listDir`/`format`/`reboot`/`cardInfo`/`temperatureK`/`adcPA5`/`setClockTime`/`version`). ATtiny85 (PB0=SDA/PB2=SCL) is first hardware SKU; 84 compile-verified, 45 marginal, 25/2313/2312 excluded. Measured with-vs-without per SKU in `CHANGELOG.md` (85: 121 B RAM / 4,080 B flash, +75 B over baseline). Tier 3 is **compile-verified** — the "supported" claim needs **ATtiny85 @ ≤100 kHz hardware PASS** of `examples/Tiny85_16B` (see `examples/Tiny85_16B/README.md`).

## Quickstart

```cpp
#include <ATtiny3224_I2C_SD_Bridge.h>

void setup() {
  Serial.begin(115200);
  // M1+ API. M0 is headers only.
}
void loop() {}
```

## Wiring

- Bridge on `0x6E` (default), `3.3 V` rail to the SD side, host↔bridge direct (the bridge PCB carries its own 5 V/3.3 V level handling — **no external shifter**).
- Pull-ups `2.4k–4.7k` to the host supply, `SCL`/`SDA` per board.
- Speeds: `Sm 100 kHz` / `Fm 400 kHz` / `Fm+ 1 MHz` (USI `Tinyi2cStorage` capped at `≤100 kHz`; can fall back to `50/25/10 kHz Sm` per NXP UM10204).

## API (target, M1–M4)

File-style on a command layer: `begin(addr, sclHz)`, `openFile` (`"r"|"w"|"a"` — append → legacy `0x04`), `fileWrite`/`fileRead` (flow-paced `64 B` normal / `16 B` tiny), `close`/`sync`, `fileSize`/`exists`/`isDirectory`/`listDir` (enumerate via bridge v18.7.6 `0x08` stream), `mkdir`/`rmdir`/`remove`, `version`, `temperatureK`, `adcPA5`, `cardInfo`, `setClockTime`, `reboot`, `format` (explicit only; guards live in sketch/UI).

See `PHASE3.md` / `PHASE3_PLAN.md` in the firmware repo for the full spec, and `docs/toolchain.md` for the pinned toolchain.

## Toolchain

- PlatformIO **6.2.0** and arduino-cli **1.5.1** — every board builds with **both** (see `docs/toolchain.md`).
- Tiny only: **TinyWireM v1.1.4** (`adafruit/TinyWireM`) behind `#ifdef Tinyi2cStorage`.

## License

MIT (`LICENSE`).

## Tests / CI

- `tools/check_rules.sh` — zero-heap grep gate (no `malloc/new/String/virtual/...`).
- `tests/compile_all.sh` — dual-toolchain compile matrix.
- GitHub Actions: `.github/workflows/compile.yml`.
