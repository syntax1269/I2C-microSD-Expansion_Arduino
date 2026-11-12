# Tiny85_16B

Curtailed USI build (`Tinyi2cStorage`, **TinyWireM v1.1.4** master).

- **8.3 only** (`T.BIN`), 16 B cast-in-place chunks (`<<4` indexing, no copies), ~64 B stack total.
- Flow: `open(w) → 4×16 B → close → fileSize(64) → open(r) → verify → remove`. Debug LED on PB1 (3 blinks = PASS).
- **Wiring (ATtiny85):** `PB0 = SDA`, `PB2 = SCL`, common GND, power the module from **5V *or* 3.3V (one only, never both)**. 3.3k pull-ups fitted on module (disable via underside trace cut if host supplies its own); 3.3k over 4.7k for FM+ (1 MHz). — use host/MCU internal pull-ups (add no externals). Cap **100 kHz**; if USI timing faults appear, step `50 → 25 → 10 kHz Sm` (UM10204) and re-verify — throughput drops but waits stay byte-perfect.
- Build: `pio run -e attiny85` (or any `attiny84/45/25` env) — example builds with `-DTinyi2cStorage`.
- Tier 3 is **compile-verified** until ATtiny85 hardware PASS (see `docs/toolchain.md`); do not claim "supported" from a clean compile alone.



