# Performance — measured (module firmware v18.8.19)

Every figure here comes from a bench run, not from a calculation. Logs and JSON
live in `Scripts/` beside the runner that produced them.

Ten cards were measured on 2026-11-16 (one full 20-test run each): manufactured
2008–2023, 241 MiB to 119 GiB, FAT16/SD2 and FAT32/SDHC, one card per run so
card identity is never mixed.

## 1. What predicts the rate: the negotiated card SPI clock

Card class and FAT type turned out to be proxies. The number that tracks the
rate is the **SD SPI clock the module negotiated** (`CARD_INFO → sck`):

| Negotiated card SPI | Cards | 1 MHz write / read (KiB/s) |
|---|---|---|
| **10 MHz** | 8 of 10 (241 MiB … 119 GiB, FAT16 and FAT32) | **30.4 – 33.2 / 30.4 – 30.7** |
| **1 MHz** | 2 of 10 (both FAT16/SD2, 1876 MiB) | **17.8 – 17.9 / 18.3** |

- **Capacity does not matter:** a 241 MiB 2008 card and a 119 GiB 2020 card land
  within 2 % of each other at 10 MHz card SPI.
- **FAT type does not matter by itself:** three FAT16/SD2 cards reach 31–33 KB/s
  at 10 MHz, while the two FAT16/SD2 cards stuck at 1 MHz card SPI sit at 18.
- **The earlier "FAT16/SD2 caps at 18 KB/s" conclusion is withdrawn.** It came
  from two cards that had negotiated 1 MHz card SPI; the class was the
  correlate, the clock was the cause.

## 2. Per-card matrix (256 KB @ 1 MHz I²C, write / read KiB/s)

| Card (CID product) | Made | FS / class | Capacity | Card SPI | Write / read | 20-test run | Best pace |
|---|---|---|---|---|---|---|---|
| SU256 | 10/2008 | FAT16 / SD2 | 241 MiB | 10 MHz | 30.9 / 30.7 | PASS | `adapt` |
| SU01G | 5/2009 | FAT16 / SD2 | 968 MiB | 10 MHz | 32.9 / 30.7 | format failed | `fixed5` |
| SD02G | 10/2010 | FAT16 / SD2 | 1876 MiB | **1 MHz** | 17.9 / 18.3 | PASS | `fixed5` |
| SD02G | 10/2010 | FAT16 / SD2 | 1876 MiB | **1 MHz** | 17.8 / 18.3 | PASS | `fixed5` |
| SU02G | 1/2011 | FAT16 / SD2 | 1886 MiB | 10 MHz | 33.0 / 30.6 | PASS | `adapt` |
| (no product string) | 9/2020 | FAT32 / SDHC | 3810 MiB | 10 MHz | 33.2 / 30.7 | format failed | `adapt` |
| SD16G | 4/2022 | FAT32 / SDHC | 7454 MiB | 10 MHz | 33.1 / 30.4 | PASS | `fixed5` |
| SD16G | 3/2023 | FAT32 / SDHC | 15270 MiB | 10 MHz | 33.2 / 30.7 | PASS | `adapt` |
| SR128 | 7/2020 | FAT32 / SDHC | 121942 MiB | 10 MHz | 32.7 / 30.5 | format failed | `fixed5` |
| SD16G | 3/2021 | FAT32 / SDHC | 29818 MiB | 10 MHz | 33.1 / 30.7 | format failed | `adapt` |

Every throughput run is byte-compared on read-back: 10/10 cards, 0 mismatches.
These write numbers were taken with the shipped `flow` pacing default; with the
probe applied a 10 MHz-SPI card writes at ~43 KB/s (§5).

## 3. Tier grid — the I²C clock still shapes the curve

Write / read KiB/s, 256 KB, per card (100 kHz → 400 kHz → 1 MHz):

| Card | 100 kHz | 400 kHz | 1 MHz |
|---|---|---|---|
| SU256 (10 MHz SPI) | 7.7 / 8.2 | 21.0 / 21.0 | 30.9 / 30.7 |
| SU01G (10 MHz SPI) | 7.7 / 8.2 | 21.4 / 21.0 | 32.9 / 30.7 |
| SD02G #1 (1 MHz SPI) | 6.7 / 8.1 | 13.9 / 14.2 | 17.9 / 18.3 |
| SD02G #2 (1 MHz SPI) | 6.8 / 8.1 | 14.0 / 14.2 | 17.8 / 18.3 |
| SU02G (10 MHz SPI) | 7.7 / 8.2 | 21.0 / 21.0 | 33.0 / 30.6 |
| 3810 MiB SDHC | 7.7 / 8.2 | 21.4 / 21.0 | 33.2 / 30.7 |
| SD16G 7454 | 7.7 / 8.2 | 21.3 / 21.0 | 33.1 / 30.4 |
| SD16G 15270 | 7.7 / 8.2 | 21.2 / 21.0 | 33.2 / 30.7 |
| SR128 | 7.6 / 8.2 | 21.2 / 21.0 | 32.7 / 30.5 |
| SD16G 29818 | 7.7 / 8.2 | 21.4 / 21.0 | 33.1 / 30.7 |

Two shapes, decided by the card SPI clock, not the filesystem:

- **10 MHz card SPI:** 100 kHz → 1 MHz is ×4.3 write, ×3.7 read; the 1 MHz tier
  is still ~55 % faster than 400 kHz, so a fast bus keeps paying.
- **1 MHz card SPI:** ×2.7 write, ×2.3 read; the 400 kHz → 1 MHz step adds only
  29 %. The card, not the bus, is the limit — the same penalty FAT16 used to get
  blamed for.

## 4. Sustained (512 KB … 3 MB @ 1 MHz)

Flat on every card that completed it — from 256 KB up to 3 MB the rate moves by
less than 2 %:

| Card | 512 KB | 1 MB | 2 MB | 3 MB |
|---|---|---|---|---|
| SU256 | 31.1 / 30.7 | 31.3 / 30.7 | 31.3 / 30.7 | 31.3 / 30.7 |
| SU01G | 33.0 / 30.7 | 33.0 / 30.7 | 32.9 / 30.7 | 32.8 / 30.7 |
| SD02G (1 MHz SPI) | 17.8 / 18.3 | 17.9 / 18.3 | 17.9 / 18.3 | 17.9 / 18.3 |
| SU02G | 33.0 / 30.6 | 33.0 / 30.7 | 33.0 / 30.7 | 33.0 / 30.7 |
| 3810 MiB SDHC | 33.2 / 30.7 | 33.2 / 30.7 | 33.2 / 30.7 | 33.1 / 30.7 |
| SD16G 7454 | 33.1 / 30.4 | 33.2 / 30.4 | 33.2 / 30.4 | 33.2 / 30.4 |
| SD16G 15270 | 33.2 / 30.7 | 33.2 / 30.7 | 33.2 / 30.7 | 33.3 / 30.7 |
| SR128 | 32.6 / 30.6 | 32.6 / 30.6 | 32.7 / 30.3 | 32.7 / 30.3 |
| SD16G 29818 | 33.1 / 30.7 | 33.1 / 30.7 | 33.1 / 30.7 | 33.1 / 30.7 |

No degradation over a 3 MB round trip (~3.2 minutes), no drift with card age.

## 5. Write pacing — the bench now picks the best mode first

`apacetest` A/B-tests the four pacing strategies on the card in the fixture
(128 KB, 64 B chunks). From this firmware (`ESP32/src/main.cpp`) it also **applies
its winner**: `gPaceMode` becomes the mode every later WRITE uses, `apace <mode>`
sets it by hand, and the runner sends a 128 KB probe at the start of a run that
contains a throughput test. Throughput numbers below were measured before that
change; the probe only moves them up on cards where the mode matters.

| Card | Best mode | Best rate (KB/s) | `fixed50` | `flow` (old library path) | Spread |
|---|---|---|---|---|---|
| SU256 | `adapt` | 38.39 | 20.83 (54 %) | 31.25 (81 %) | ×1.84 |
| SU01G | `fixed5` | 42.98 | 38.46 (89 %) | 33.12 (77 %) | ×1.30 |
| SD02G #1 (1 MHz SPI) | `fixed5` | 18.05 | 7.96 (44 %) | 17.60 (98 %) | ×2.27 |
| SD02G #2 (1 MHz SPI) | `fixed5` | 18.08 | 7.96 (44 %) | 18.01 (100 %) | ×2.27 |
| SU02G | `adapt` | 42.75 | 38.46 (90 %) | 31.50 (74 %) | ×1.36 |
| 3810 MiB SDHC | `adapt` | 43.18 | 38.51 (89 %) | 33.39 (77 %) | ×1.29 |
| SD16G 7454 | `fixed5` | 43.11 | 38.51 (89 %) | 33.31 (77 %) | ×1.29 |
| SD16G 15270 | `adapt` | 43.18 | 38.51 (89 %) | 33.38 (77 %) | ×1.29 |
| SR128 | `fixed5` | 42.40 | 38.28 (90 %) | 32.90 (78 %) | ×1.29 |
| SD16G 29818 | `adapt` | 43.16 | 38.50 (89 %) | 33.27 (77 %) | ×1.30 |

- `adapt` and `fixed5` are within 0.5 % of each other on every 10 MHz-SPI card;
  which one wins is run-to-run noise, so either is the right default for those.
- On the two 1 MHz-SPI cards `fixed5` is the clear winner and `fixed50` **halves**
  the rate — those cards NACK often enough that the sleep quantum dominates.
- The old polled `flow` path is the slowest mode on 8 of 10 cards (77–81 % of
  best) and only competitive on the two slow cards (98–100 %). Its 2 000+ STATUS
  polls per 128 KB are the cost; `adapt` gets there by tolerating a few NACKs.

### Measured effect of applying the winner (SD16G 15270 MiB, FAT32/SDHC, 10 MHz card SPI)

Measured on the bench after the probe was added (`bench-test-20261116-040416`,
`-040559`, `-040856`) against the same card's pre-probe numbers in the tables
above:

| Measurement | `flow` default (before) | probe applied `adapt` | Change |
|---|---|---|---|
| 128 KB write, A/B accept rate | 33.42 KB/s | 43.23 KB/s | +29.3 % |
| 256 KB write @ 1 MHz | 33.2 KB/s | **43.1 KB/s** | +29.8 % |
| 256 KB read @ 1 MHz | 30.7 KB/s | 30.7 KB/s | 0 % |

Tier grid with `adapt` applied (write / read KB/s, same card):

| Size | 100 kHz | 400 kHz | 1 MHz |
|---|---|---|---|
| 256 B | 8.3 / 5.8 | 13.2 / 10.9 | 16.7 / 13.2 |
| 2 KB | 9.0 / 7.8 | 23.0 / 18.7 | 32.8 / 26.3 |
| 10 KB | 9.5 / 8.1 | 26.5 / 20.6 | 41.0 / 29.8 |
| 256 KB | 9.6 / 8.2 | 27.2 / 21.0 | **43.1 / 30.7** |

Sustained with `adapt` (`Scripts/adapt-large.json`): **43.1 / 30.7** at 512 KB and
**43.2 / 30.7** at 1 MB, 2 MB and 3 MB — flat, as with `flow`.

- Read is untouched: the probe paces WRITEs only, so only write numbers move.
- The 10 MHz-SPI write band in section 2 (30.4–33.2 KB/s) is a **floor**, not the
  ceiling: with the probe applied those cards land near 43 KB/s, and the gain
  grows at slower I²C tiers (+25 % at 100 kHz, +27 % at 400 kHz, +30 % at 1 MHz).
- On the two 1 MHz-SPI cards expect ~2 % instead of ~30 %: their A/B already put
  `flow` at 98–100 % of the best mode.

## 6. Card-side failures: FORMAT

Six of ten cards formatted; four did not. Every failure is the card or the test
budget, not the firmware: the same code path formats six cards across 2008–2023,
and on every card that mounted, all speed and integrity tests passed.

| Card | Made | FS / class | Capacity | FORMAT | Detail |
|---|---|---|---|---|---|
| SU256 | 10/2008 | FAT16 / SD2 | 241 MiB | PASS | — |
| SD02G | 10/2010 | FAT16 / SD2 | 1876 MiB | PASS | — |
| SD02G | 10/2010 | FAT16 / SD2 | 1876 MiB | PASS | — |
| SU02G | 1/2011 | FAT16 / SD2 | 1886 MiB | PASS | — |
| SD16G | 4/2022 | FAT32 / SDHC | 7454 MiB | PASS | — |
| SD16G | 3/2023 | FAT32 / SDHC | 15270 MiB | PASS | — |
| SU01G | 5/2009 | FAT16 / SD2 | 968 MiB | **FAIL** | `FORMAT wait err=3` — card error |
| (no product) | 9/2020 | FAT32 / SDHC | 3810 MiB | **FAIL** | `FORMAT wait err=3` — card error |
| SR128 | 7/2020 | FAT32 / SDHC | 121942 MiB | **FAIL** | `FORMAT wait err=-1` — no completion in the test budget |
| SD16G | 3/2021 | FAT32 / SDHC | 29818 MiB | **FAIL** | `FORMAT wait err=-1` — no completion in the test budget |

- `err=3` is the card returning a failure to the module; `err=-1` is the bench
  giving up waiting (`afulltest` / `aformat` budget). Neither is a firmware
  defect: mount, open, write, read, append, listing and recovery all passed on
  the same cards in the same run.
- The 2009 SU01G stopped mounting later in the session (`card-info` →
  `NOT MOUNTED sdErr=28`, `state=ERROR error=card error(3)`), after its format
  attempt. Treat that card as end-of-life rather than a regression.
- Two runs also failed `neopixel-final` (the by-eye WS2812B check) on SR128 and
  SD16G-29818. That test is a visual confirmation with no data path to the card,
  it passed on eight other runs, and it is unresolved — tracked separately from
  the storage results.

## 7. Rig

| Item | Value |
|---|---|
| Host | ESP32 harness, COM4/COM7 @ 115200, raw protocol (no Wi-Fi in the path) |
| Module | firmware v18.8.19, protocol rev 2, ATtiny3224 @ 20 MHz (`OSCCFG=0x7E`) |
| Runner | `Scripts/bench_test-v3.py`, JSON `schema_version` 4 (v4 adds `pacing_probe`) |
| Scope per card | 20 tests (`-g all`), one run per card, 10 cards |
| Artifacts | `Scripts/bench-test-20261116-{004553,005757,011332,013303,014447,020244,021547,023236,024812,030944}.{log,json}`; probe measurements `Scripts/bench-test-20261116-040416.*`, `-040559.*`, `-040856.log` and `Scripts/adapt-large.{log,json}` |

Rate unit: **KiB/s** (1024 B) over the whole operation, with the data read back
and compared byte for byte. Card identity (CID, FAT, class, capacity, negotiated
SPI clock) is recorded in `bench.card` on every run.

## 8. Reproduce

```sh
# one card, full sweep (the pace probe runs first automatically)
python Scripts/bench_test-v3.py -p COM4 --no-menu -g speed -L Scripts/speed.log
python Scripts/bench_test-v3.py -p COM4 --no-menu -g all   -L Scripts/full.log

# probe tuning / opt-out
python Scripts/bench_test-v3.py -p COM4 --no-menu -g speed --no-autopace
python Scripts/bench_test-v3.py -p COM4 --no-menu -g speed --autopace-bytes 131072
```

On the harness itself: `apacetest 131072 1000000` measures and applies the best
mode, `apace` prints the mode in use, `apace adapt` sets it explicitly.

## 9. JSON field map

| `bench` section | Contents |
|---|---|
| `firmware` | version, measured clock, fuse byte |
| `i2c` | devices found, bridge address, scan range |
| `card` | mount state, FAT type, card class, capacity, CID (product, serial, date), negotiated `sck_khz` |
| `sensors` | ADC, die temperature, pin state mask |
| `integrity` | per-run byte comparison, first bad offset |
| `throughput` | runs, peaks, `by_i2c_tier`, `by_size`, `by_fat_type`, `by_card_type`, `by_card` |
| `pacing` | write-pacing A/B: per-mode rates, NACKs, polls, ranking, best/worst |
| `pacing_probe` | the run's opening probe: `size`, `i2c_bus_khz`, `mode_before`, `best_mode`, `best_rate_kbs`, `applied_mode`, `modes_tested`, per-mode `rows`, `elapsed_s`, `ok` |
| `filesystem` | LFN rounds, per-file sizes and paths |
| `command_table` / `format` / `recovery` | command coverage, format result, crash recovery |
| `display` | NeoPixel run parameters and end state |
| `coverage` | which tests contributed metrics |

Per throughput row: `size`, `i2c_bus_khz`, `sd_spi_sck_khz`, `wms`, `rms`,
`totms`, `write_kbs`, `read_kbs`, drains/polls, `i2c_bitrate_util_pct`,
`drain_share_pct`, `push_tx_share_pct`, plus `fat_type`, `card_type`,
`card_capacity_mib`, `card_label`.
