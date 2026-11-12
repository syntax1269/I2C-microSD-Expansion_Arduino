# Protocol notes (I²C microSD Expansion module rev 2)

## STATUS / opDone / latch

- `STATUS (0x20)` returns a fixed **12-byte frame** from RAM: `rev | state | opDone | error | rxFree(2 LE) | txAvail(2 LE) | result(4 LE)`.
- **ACK ≠ committed.** A `WRITE` accept (ACK) means "copied to RAM", never "on the card". Every op is tracked by `opDone` (a per-op sequence number the master captures *before* submitting, then polls until it advances). Write commit progress is `STATUS.result` (total bytes committed this boot); the library waits for `result >= base + written` before `close()` returns success.
- **Legacy queries use the latch.** `FILE_SIZE`/`FILE_EXISTS`/`IS_DIRECTORY` (and their library wrappers) read `STATUS.result` *after* the op completes (sticky until the next op — v18.7.3). `osRead`-style sizing (`READ_FILE`) reads size first, then drains exactly that many bytes.
- **Abrupt recovery.** After **5 s** of total bus silence the module idle-flushes + closes (FAT clean, card not busy) and advances `opDone` while the master is gone. The library gates its `CLOSE_FLUSH` barrier on a **>4 s** activity gap, so the first wait after a crash is never mis-tracked (see harness `aabrupt`, example `AbruptRecovery`).

## Directory listing stream (v18.7.6)

- `LIST_DIR (0x08)` streams entries via TX buffers (same drain as `READ_FILE`): per entry `'F'/'D' + NUL basename + 4 B size LE`, terminated by **`0xFF`**. The op completes at stream start (like `READ_FILE`); the stream ends with `COMPLETE` on drain.
- Empty dir ⇒ single `0xFF`. Missing path / file-as-dir ⇒ `ERROR` with no stream. The module never touches SdFat from the ISR; workers stage bytes (v15 wire format, v18 async staging).

## Timeouts vs. clock

`timeoutScaled = base × 100000 / sclHz`, but **never below `base`** (harness waits fixed 15 s at every speed — worker time doesn't track the I2C clock). Ops below **50 kHz Sm** need extended timeouts (≥2× the formula) or they falsely time out. Cap 120 s. (`Sm 50 kHz ≈ 3.4 KB/s`, `10 kHz ≈ 0.7 KB/s`.)

Per NXP UM10204, Standard-mode is **0 Hz up to 100 kHz** and I2C uses static logic, so the clock may run at arbitrarily low speeds with no data loss. Full spec: NXP UM10204 (local `Documents-v17/UM10204.pdf`). Public docs call ≤100 kHz `Sm (≤100 kHz)` — never "Low-Speed".

## Errors

Sketches see only the normalized `ModuleError` enum (`OK / NO_MODULE / NO_FILE / OPEN_FAIL / CARD_ERR / QUEUE_FULL / INVALID / OVERFLOW / TIMEOUT`) — no `Serial.print` text in the library. `Wire` codes are normalized per core:

| Wire code | Meaning | `ModuleError` |
|---|---|---|
| 0 | OK | `OK` |
| 1 | Data too long | `OVERFLOW` |
| 2 | NACK on address | `NO_MODULE` |
| 3 | NACK on data | `INVALID` |
| 4 | Other bus error | `CARD_ERR` (ESP32 adds `4`; AVR/Pico/SAMD share 0–4) |
| 5 | Bus timeout | `TIMEOUT` |

module `STATUS.error` values (`NONE/NO_FILE/OPEN/CARD/QUEUE/INVALID/OVERFLOW`) map onto the same enum for worker-side failures.

## Bus-busy recovery

If a NACK/timeout leaves SDA stuck low, `begin()` issues probing transactions and an address scan (`0x6E` then `0x6A–0x6F`). A true 9-clock + STOP recovery needs pin wiggling `Wire` can't express; the USI/TinyWireM equivalent lands in M4 (before any Tier-3 "supported" claim).

## Paths

The library passes paths through to the module (SdFat semantics): case-insensitive 8.3 comparison, `/` separator, `DIR/FILE` vs `/DIR` equivalence, trailing `/` ⇒ directory, LFN up to 259 chars (normal) / strict 8.3 one-slash (tiny). The library only length-gates (260/25); overlong paths are rejected before any I2C.



