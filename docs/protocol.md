# Protocol notes (I²C microSD Expansion module rev 2)

## STATUS / opDone / latch

- `STATUS (0x20)` returns a fixed **12-byte frame** from RAM: `rev | state | opDone | error | rxFree(2 LE) | txAvail(2 LE) | result(4 LE)`.
- **ACK ≠ committed.** A `WRITE` accept (ACK) means "copied to RAM", never "on the card". Every op is tracked by `opDone` (a per-op sequence number the master captures *before* submitting, then polls until it advances). The library takes that baseline with a bounded retry and fails with `MICROSDEXP_NO_MODULE` if the pre-read never succeeds — defaulting to `0` would alias an unrelated earlier completion as a fresh one. Write commit progress is `STATUS.result` (total bytes committed this boot); the library waits for `result >= base + written` before `close()` returns success.
- **Legacy queries use the latch.** `FILE_SIZE`/`FILE_EXISTS`/`IS_DIRECTORY` (and their library wrappers) read `STATUS.result` *after* the op completes (sticky until the next op — v18.7.3). `osRead`-style sizing (`READ_FILE`) reads size first, then drains exactly that many bytes.
- **Abrupt recovery.** After **5 s** of total bus silence the module idle-flushes + closes (FAT clean, card not busy) and advances `opDone` while the master is gone. The library gates its `CLOSE_FLUSH` barrier on a **>4 s** activity gap, so the first wait after a crash is never mis-tracked (see example `AbruptRecovery`).

## Directory listing stream (v18.7.6)

- `LIST_DIR (0x08)` streams entries via TX buffers (same drain as `READ_FILE`): per entry `'F'/'D' + NUL basename + 4 B size LE`, terminated by **`0xFF`**. The op completes at stream start (like `READ_FILE`); the stream ends with `COMPLETE` on drain.
- Empty dir ⇒ single `0xFF`. Missing path / file-as-dir ⇒ `ERROR` with no stream. The module never touches SdFat from the ISR; workers stage bytes (v15 wire format, v18 async staging).

## Expansion pins (0x10–0x1C)

| Cmd | Name | Payload | Behaviour |
|---|---|---|---|
| `0x10` / `0x12` / `0x14` | `PA5/PB2/PB3_SET_MODE` | 1 B mode | `0` = digital output. The mode takes effect in RAM only; the module never writes EEPROM on a mode change. Persist it explicitly with `0x1A`. |
| `0x1A` | `SAVEEEPROM` | — | persist the current pin modes + I²C address to EEPROM (explicit only); STOP only, no payload. Expected NVM stall is ~3 ms. |
| `0x11` / `0x13` / `0x15` | `PA5/PB2/PB3_CONTROL` | 1 B value | drive the pin (output mode); a control write to an input-mode pin is NACKed |
| `0x16` | `I2C_SET_ADDR` | 1 B address | live address change, applied from STOP (`0x6A–0x6F`) |
| `0x18` | `ADC_READ_PA5` | — | 12-bit ADC, VREF 1.024 V (≈1 mV/LSB) |
| `0x19` | `ADC_READ_PB3` | — | always `0xFF` — PB3 has no ADC on the 3224 |
| `0x1C` | `PIN_STATE_READ` | — | mask: PA5 = bit 0, PB2 = bit 1, PB3 = bit 2 |

## Bit-bang engine (0x2B–0x2E, v18.5.2+)

| Cmd | Name | Payload | Behaviour |
|---|---|---|---|
| `0x2B` | `BITBANG_SET_MODE` | 1 B pin ID (`PA5=5`, `PB2=2`, `PB3=3`) | selects the engine's data pin. This does **not** set the pin direction — that is `0x10`/`0x12`/`0x14` mode `0`. |
| `0x2C` | `BITBANG_BUFFER` | `[offL, offH, len, …data]` | copies `len` bytes to workspace offset; bytes addressed past the 256 B workspace are dropped silently |
| `0x2D` | `BITBANG_EXECUTE` | 1 B profile (`1` = NeoPixel, `2` = script) | runs from `loop()` with interrupts masked (`cli()`/`sei()`) |
| `0x2E` | `BITBANG_CLEAR` | — | zeros the workspace and resets the buffered-length mark |

- **One command, one transaction.** The header and payload of `0x2C` travel
  together (the module reads the three header bytes as part of the same
  command). The host caps the payload with `I2CMICROSD_BITBANG_MAX` (12 B
  TinyWireM, 26 B AVR `Wire`, 120 B elsewhere) and the library splits a longer
  payload into consecutive workspace writes.
- **Shared 512 B block.** The 256 B workspace aliases the formatter/probe
  sector buffer, and `0x2C` NACKs while the worker owns that block (format or
  probe running), so the master retries.
- **Only buffered bytes are sent.** The module tracks a high-water mark
  (`bitbangDataLength`) and the NeoPixel profile clocks out exactly that many
  bytes, so a short frame cannot push stale pixels. The mark only grows until
  `0x2E`, so clear the workspace before a shorter frame.
- **Frame limit:** 256 B workspace ⇒ at most 255 bytes = **85 pixels** per
  frame.
- **Watchdog:** execution runs with interrupts masked in `loop()`; the bridge
  watchdog is 8.2 s. Keep a script well inside that, and expect the module to
  NACK I²C until the blit or script finishes.

### Script tokens (profile 0x02)

| Byte | Token | Payload |
|---|---|---|
| `0x01` | `SET_HIGH` | — |
| `0x02` | `SET_LOW` | — |
| `0x03` | `DELAY_US` | `usL, usH` (1..65535) |
| `0x04` | `DELAY_MS` | `ms` (1..255) |
| `0x05` | `LOOP_GOTO` | `target, count` — jump to byte offset `target`, `count` total passes |
| `0x00` | end | — |

- Execution stops at `0x00`, at any unrecognised byte, or at the workspace end.
- `DELAY_US` is counted in CPU cycles derived from the clock measured at
  power-up, so it holds at 10 MHz and 20 MHz alike.
- The script runs with the millis tick masked and the TWI peripheral deaf: keep
  it short and start no I²C traffic until it finishes.

## Timeouts vs. clock

`timeoutScaled = base × 100000 / sclHz`, but **never below `base`** (the host waits a fixed 15 s at every speed — worker time doesn't track the I2C clock). Ops below **50 kHz Sm** need extended timeouts (≥2× the formula) or they falsely time out. Cap 120 s. (`Sm 50 kHz ≈ 3.4 KB/s`, `10 kHz ≈ 0.7 KB/s`.)

Per NXP UM10204, Standard-mode is **0 Hz up to 100 kHz** and I2C uses static logic, so the clock may run at arbitrarily low speeds with no data loss. Full spec: NXP UM10204 (local `Documents-v17/UM10204.pdf`). Public docs call ≤100 kHz `Sm (≤100 kHz)` — never "Low-Speed".

## Errors

Sketches see only the normalized `MicroSDExpError` enum (`OK / NO_MODULE / NO_FILE / OPEN_FAIL / CARD_ERR / QUEUE_FULL / INVALID / OVERFLOW / TIMEOUT`) — no `Serial.print` text in the library. `Wire` codes are normalized per core:

| Wire code | Meaning | `MicroSDExpError` |
|---|---|---|
| 0 | OK | `OK` |
| 1 | Data too long | `OVERFLOW` |
| 2 | NACK on address | `NO_MODULE` |
| 3 | NACK on data | `INVALID` |
| 4 | Other bus error | `CARD_ERR` (ESP32 adds `4`; AVR/Pico/SAMD share 0–4) |
| 5 | Bus timeout | `TIMEOUT` |

module `STATUS.error` values (`NONE/NO_FILE/OPEN/CARD/QUEUE/INVALID/OVERFLOW`) map onto the same enum for worker-side failures.

## Bus-busy recovery

`begin()` is side-effect-free on the bus: it only does read-only STATUS probes at `0x6E` then `0x6A–0x6F`. A fallback address in that range is adopted only if the reply is a rev-2 STATUS frame with bounded state/error *and* (in builds with the version API) CMD `0x0F` returns a dotted version token; a random 12-byte responder is not enough. If a NACK/timeout leaves SDA stuck low, the optional `recoverBus()` method sends 9 general-call writes to address `0x00` — **best-effort only**: other general-call-capable slaves may respond and some cores reject `0x00` outright, so it is never called automatically. A true 9-clock + STOP recovery needs pin wiggling `Wire` can't express; implement it on platforms that expose raw SDA/SCL pins.

## Paths

The library passes paths through to the module (SdFat semantics): case-insensitive 8.3 comparison, `/` separator, `DIR/FILE` vs `/DIR` equivalence, trailing `/` ⇒ directory, LFN up to 259 chars (normal) / strict 8.3 one-slash (tiny). The library only length-gates (260/25); overlong paths are rejected before any I2C.
