# Toolchain pins (reference machine 2026-11-07) — public-facing

Every board in the matrix builds with **both** toolchains below; CI (GitHub Actions) runs both.

| Item | Version |
|---|---|
| `arduino-cli` | **1.5.1** (Commit `01f3d4f2b`, Date `2026-06-05T10:22:12Z`) |
| `pio` (PlatformIO Core) | **6.2.0** |
| `avr-gcc` (toolchain-atmelavr 3.70300.220127) | **7.3.0** |
| `arduino:avr` core | **1.8.8** |
| `arduino:megaavr` core | **1.8.8** |
| `megaTinyCore:megaavr` | **2.6.11** |
| `framework-arduino-megaavr-megatinycore` (PIO) | **2.6.11** |

## External libraries (exhaustive — no others)

| Library | Version | Used by |
|---|---|---|
| `Wire` (per-board core — built-in, versioned with the core above) | core-pinned | Tier 1/2 (all non-tiny builds) |
| **TinyWireM** (TinyI2C master) | **v1.1.4** (`adafruit/TinyWireM`, pinned) | `Tinyi2cStorage` only — `#include <TinyWireM.h>` behind `#ifdef Tinyi2cStorage` |

- Bridge-side `SdFat` belongs to the **firmware** repo — never to this host library.
- `docs/toolchain.md` records the exact TinyWireM commit at the first Tier-3 bring-up; bumps are documented changes.
