# BitBangScript

Runs two token scripts on the module itself: a 2 s blink (5 x 200 ms) and a
40 ms burst of twenty 1 ms pulses. The host only loads the bytes and starts
them; the module generates the edges, so I2C latency cannot blur the timing.

## Wiring

An LED with a series resistor, a scope probe, or a small piezo between the
chosen expansion pin and GND. Nothing else is needed.

## Run

1. Set `BB_PIN` at the top of the sketch (`MICROSDEXP_PIN_PA5`, `MICROSDEXP_PIN_PB2`
   or `MICROSDEXP_PIN_PB3`).
2. Upload `examples/BitBangScript/BitBangScript.ino` to your board.
3. Open the serial monitor at 115200: `BitBangScript: PASS`.

## Script format

| Byte | Token | Meaning |
|---|---|---|
| `0x01` | `SET_HIGH` | drive the pin high |
| `0x02` | `SET_LOW` | drive the pin low |
| `0x03 usL usH` | `DELAY_US` | wait 1..65535 us, counted in CPU cycles |
| `0x04 ms` | `DELAY_MS` | wait 1..255 ms |
| `0x05 target cnt` | `LOOP_GOTO` | jump to byte offset `target`, `cnt` passes |
| `0x00` | — | ends the script |

`LOOP_GOTO` names the byte offset of the loop start and the number of passes;
the body plays that many times in total, then execution continues after the
instruction. Any unrecognised byte stops the script as well, which is why the
sketch clears the workspace before buffering: leftover bytes from a longer
earlier script would otherwise be executed.

## Timing notes

- `DELAY_US` is counted in CPU cycles derived from the clock measured at
  power-up, so it holds on both the 10 MHz ATtiny3224 and the 24 MHz AVR64DD20.
- The module masks its millis tick while a script plays and its watchdog is 8 s.
  Keep a script well under that, and start no I2C traffic until it finishes
  (the delay after each play in the sketch).
- One script plays per `bitbangExecute`; use `LOOP_GOTO` for repeats.
- The script has to fit the 256-byte workspace, and the library splits the
  upload into bus-sized workspace writes for you.
