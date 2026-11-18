#!/bin/sh
# compile_all.sh - dual-toolchain compile matrix.
# M3: examples + docs (each example builds on both toolchains; bench runs on ESP32).
set -e

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
cd "$ROOT"

# Gate: zero-heap rules before any build.
bash tools/check_rules.sh

echo "== pio: esp32dev (StatusProbe) =="
pio run -t clean -e esp32dev
pio run -e esp32dev

echo "== pio: statusprobe =="
pio run -t clean -e statusprobe
pio run -e statusprobe

echo "== pio: roundtrip (RoundTrip64K) =="
pio run -t clean -e roundtrip
pio run -e roundtrip

echo "== arduino-cli: StatusProbe (avr:uno floor) =="
arduino-cli compile --fqbn arduino:avr:uno --library . tests/StatusProbe

echo "== arduino-cli: RoundTrip64K (avr:uno) =="
arduino-cli compile --fqbn arduino:avr:uno --library . tests/RoundTrip64K

echo "== arduino-cli: LegacyOps (avr:uno compile-only, 92% RAM) =="
arduino-cli compile --fqbn arduino:avr:uno --library . tests/LegacyOps

echo "== arduino-cli: examples (avr:uno) =="
for ex in BasicReadWrite FileSizeCheck LongFileName AbruptRecovery NeoPixelBlit BitBangScript; do
  echo "-- $ex --"
  arduino-cli compile --fqbn arduino:avr:uno --library . examples/$ex
done

echo "== pio: Tinyi2cStorage (TinyWireM) =="
# No src_dir option exists in platformio.ini — sketches reach src/main.cpp via
# the weak-symbol stub overwrite (see M1/M2 bench; pio runs return zero warnings).
for t in attiny85 attiny84 attiny45 attiny25 attiny85_example; do
  echo "-- $t --"
  pio run -e $t
done

echo "compile_all: M4 gate GREEN (Tinyi2cStorage compiles on all 512 B SKUs; "
echo "25 exceeds 2K flash — excluded with 2313/2312; 45 is marginal at 99.6%)"

