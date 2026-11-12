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

- module-side `SdFat` belongs to the **firmware** repo — never to this host library.
- `docs/toolchain.md` records the exact TinyWireM commit at the first Tier-3 bring-up; bumps are documented changes.

## M4 — Tier-3 Tinyi2cStorage (TinyWireM v1.1.4, compile-verified)

- **TINY ONLY, leverageable via `#ifdef Tinyi2cStorage`** (anything else is `#if !defined(Tinyi2cStorage)`-culled): 8.3-only paths (`FILENAME.EXT` or `DIR/FILENAME.EXT`, one `/` max, each part ≤12 chars), **16 B chunks** (cast-in-place `<<4`, no copies), culled surface (`isDirectory`/`listDir`/`format`/`reboot`/`cardInfo`/`temperatureK`/`adcPA5`/`setClockTime`/`version` are compiled out; `fileSize`, `exists`, `mkdir`/`rmdir`/`remove`, `open`/`read`/`write`/`close`/`sync` remain).
- **ATtiny85 (PB0=SDA/PB2=SCL)** = first hardware SKU (100 kHz max, Sm fallback 50/25/10 kHz per UM10204); **84** compile-verified sibling; **45** marginal (99.6% 4 KB flash); **25** does not fit (194% 2 KB flash — excluded with 2313/2312).
- Tiny `#ifdef` tunnels the same repeated-START semantics: `TinyWireM` (Master) `#include` + 16 B receive cap + `requestFrom` error→count normalization (see `src/I2C_microSD_Expansion.cpp`).
- **Hardware bring-up requires `TinyWireM v1.1.4 (adafruit/TinyWireM, master)`, exported via `#ifdef Tinyi2cStorage` with `#define Tinyi2cStorage` before `#include`. Version pinned at v1.1.4; any bump is a documented change.**
- Tier 3 is **compile-verified** (all 512 B SKUs build, measured with-vs-without in the CHANGELOG) — the "supported" claim requires **ATtiny85 @ ≤100 kHz hardware PASS** (`create→16 B→close→size→read→verify→remove`), see README.



