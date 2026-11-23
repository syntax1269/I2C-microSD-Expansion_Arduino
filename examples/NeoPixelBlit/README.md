# NeoPixelBlit

Drives a WS2812B strip from the module's bit-bang engine: all off, the three
primaries, a dim dot chasing the strip twice, all off again.

## Wiring

| Module | current firmware, protocol rev 2 |
|---|---|
| DATA pin (PA5 / PB2 / PB3) | DIN through ~330 R |
| GND | GND |
| — | V+ to 3.3 V or 5 V, 1000 uF across the supply |

A 5 V strip needs a level shifter on DIN, because the module drives 3.3 V
logic. A 3.3 V strip, or a jewel powered from 3.3 V, can be wired directly.

## Run

1. Set `NEO_PIN` and `NEO_COUNT` at the top of the sketch.
2. Upload `examples/NeoPixelBlit/NeoPixelBlit.ino` to your board.
3. Open the serial monitor at 115200. It prints `NeoPixelBlit: PASS`, and the
   strip ends fully dark.

## What it shows

- `setPinMode(pin, 0)` selects digital-output mode. The bit-bang engine writes
  the port register directly, so this step is required; a pin left as an input
  or as the ADC input stays dark.
- `bitbangClear()` zeroes the frame workspace first, so a longer frame from an
  earlier run cannot leave stale pixels behind this one.
- `showNeoPixels(pin, grb, count)` streams the whole frame (splitting it into
  bus-sized workspace writes) and latches it. Bytes are raw GRB triplets, one
  per channel, green first.
- `delay(FRAME_MS)` after every frame. The module clocks the frame out after
  the execute ACK, so I2C traffic has to wait; a command that lands mid-frame
  can split it and leave the tail pixels showing their previous colour.

## Notes

- The module's frame workspace is **256 bytes**, and bytes addressed past it are
  dropped, so one frame holds at most **255 bytes = 85 pixels**. The library
  accepts a longer payload (its own cap is 765 bytes), but anything past the
  workspace end never reaches the strip: keep `NEO_COUNT` at 85 or below.
- `FRAME_MS` assumes ~30 us per pixel plus the latch reset. Raise it for longer
  strips.
- Brightness is per channel in the frame data; scale the values yourself
  (20 % of full green is 51).
