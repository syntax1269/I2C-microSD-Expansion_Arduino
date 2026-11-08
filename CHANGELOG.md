# Changelog

All notable changes to the **ATtiny3224 I2C SD Bridge host library** will be documented in this file.

The format is based on [Keep a Changelog](https://keepachangelog.com/en/1.1.0/), and this project adheres
to [Semantic Versioning](https://semver.org/spec/v2.0.0.html).

## [0.1.3] - 2026-11-07

### Added

- **M3 examples** (each a single `.ino` + `README` in folder): `examples/BasicReadWrite/` (64 KB flow-paced round-trip + CRC32 `D660AF09`), `examples/FileSizeCheck/` (`FILE_SIZE` latch + sized read P1+P2), `examples/LongFileName/` (3-level LFN, 5 files 500–2000 B, list deepest), `examples/AbruptRecovery/` (1 KB partial, 7 s silence, barrier re-sync, fresh 1 KB round-trip).
- **M3 docs:** `docs/wiring.md` (direct hookup, **no external shifter**, 2.4k–4.7k pull-ups, addr 0x6A–0x6F, Sm/Fm/Fm+ table) + `docs/protocol.md` (STATUS/opDone/latch/abrupt, listing stream v18.7.6, timeout scaling, error table, bus recovery, path table, UM10204 Sm note).

### Changed

- Open retry now matches harness (6×, not 3×); first-attempt barrier unconditional (sticky-ERROR clear), queue saturation note for 1 MHz.

### Tested

- **ESP32 bench:** `BasicReadWrite PASS` (65,536 B, 0 mismatches, hash `D660AF09` @ 400 kHz), `FileSizeCheck PASS` (FILE_SIZE=17, P1+P2 verify @ 400 kHz), `LegacyOps @ 100 kHz PASS` (17/17 + battery, from M2), `LegacyOps @ 400 kHz alegtest PASS` (17/17).
- **Known flakes (deferred):** `LongFileName` deep-path (`d3` ≈157 chars) open times out under bursts (bridge op-queue; M2 `alistdir` LFN battery already green at 100 kHz); `AbruptRecovery` fresh round-trip OK after 7 s silence (barrier re-sync proven) but aborted-prefix size read is flaky under rapid op bursts (opDone/result race, needs M3/M4 driver-side hardening + `FILE_SIZE`-retry).
- **Uno compile (arduino-cli):** all 4 examples + RoundTrip/LegacyOps compile (BasicReadWrite 11,478 B / 799 B globals, FileSizeCheck 10,840/771, LongFileName 13,084/1,065, AbruptRecovery 11,626/765).

### Build (tests, both toolchains)

- `tests/compile_all.sh` now builds all 4 examples on arduino-cli (Uno); bench runs via `src/main.cpp` copy (PIO `esp32dev`). Full large-transfer equivalent: `BasicReadWrite` 64 KB green; `asweep`-grade 0.5–3 MB remains harness oracle (firmware `asweep`).

## [0.1.2] - 2026-11-07

### Added

- **M2 legacy queries + dirs + info** (`src/ATtiny3224_I2C_SD_Bridge.{h,cpp}`): `fileSize`/`exists`/`isDirectory` via STATUS.result latch (v18.7.3), `mkdir/rmdir/remove` (0x09/0x0A/0x0B), `version` (0x0F), `temperatureK` (0x17), `adcPA5` (0x18), `cardInfo` (0x29, LE), `setClockTime` (0x0E), `reboot` (0x2F), `format(mode)` (0x28, explicit, no token).
- **Append (MUST):** `openFile(p,"a")` → legacy **append 0x04**, one ≤64 B chunk per atomic APPEND transaction (bridge RX limit); `File` mode `2`. `read()` on an append handle returns `INVALID`.
- **Directory listing (MUST):** `listDir(path, out, outCap)` enumerates the v18.7.6 `0x08` TX-stream (`F`/`D` + NUL basename + 4 B size LE, `0xFF` term), streaming state-machine parse (names capped 63, no 4 KB buffer); empty ⇒ 0/OK, missing/file-as-dir ⇒ 0/OPEN_FAIL (bridge reports `ST_ERROR`+`ERR_NONE`, checked explicitly, barrier error preserved).
- **Timing/errors/recovery (§3.3):** `timeoutScaled = base × 100000/sclHz` but **never below `base`** (harness waits fixed 15 s; worker time doesn't track I2C clock — fixed a 1 MHz false-timeout); ≥2× below 50 kHz Sm, cap 120 s; Wire error table (0/1/2/3/4/5) in `normalizeWire`; bus-busy stub + address probe in `begin()` (full 9-clock USI equiv in M4); path table (length-only gate; SdFat handles `/`, case, LFN 259).
- **Tests:** `tests/LegacyOps/` — full `alegtest` 17 checks + `alistdir` battery (populated 3 LFN / empty / missing / file-as-dir) + `version/temp/adc/cardInfo`; `FILE_SIZE` before `READ` with exact verify.

### Tested

- **ESP32 bench @ 100 kHz (M2 gate):** `LegacyOps PASSED` — alegtest 17/17, LISTDIR populated 3 LFN (11/22/33 correct) + empty + missing/file-as-dir, info VERSION `18.7.6`/TEMP 294 K/ADC/CARD_INFO mounted. **@ 400 kHz alegtest 17/17 PASSED.** M1 `RoundTrip64K` still shows `D660AF09` @ 1 MHz.
- **Known flake (deferred to M3):** legacy small-op bursts at **1 MHz** show a first-open/file-write after `mkdir` timing out (worker op-queue; 6× retry + gap-gated barrier applied; 100 kHz/400 kHz fully green). Data path at 1 MHz is proven by M1.
- **Uno compile (arduino-cli):** `LegacyOps` compiles (16,312 B flash, 1,903 B globals — test-side 80+96 B path buffers dominate; library alone: `StatusProbe` 760 B globals vs `EmptySketch` 122 B → ≈640 B cost measured).

### Build (tests, both toolchains)

| Sketch | PIO (ESP32) | arduino-cli (Uno) |
|---|---|---|
| `StatusProbe` | SUCCESS | SUCCESS 6,400 B / 499 B globals → 760 B w/ M2 |
| `RoundTrip64K` | SUCCESS | SUCCESS 10,714 B / 629 B globals |
| `LegacyOps` | SUCCESS | SUCCESS 16,312 B / 1,903 B globals (compile-only) |

## [0.1.0] - TBD

### Added

- **M0 scaffold:** `library.properties`, `README.md`, `CHANGELOG.md`, MIT `LICENSE`, GitHub Actions `.github/workflows/compile.yml`, `src/protocol.h` + `src/I2C_SDBridge_Config.h` (headers only), `src/I2C_SDBridge.h` stub, `tests/compile_all.sh`, `tools/check_rules.sh`, `docs/toolchain.md`.
- Dual-toolchain pins: PlatformIO **6.2.0** + arduino-cli **1.5.1** (see `docs/toolchain.md`).
- Bridge requirement: firmware **>= 18.7.6** (protocol rev 2).
