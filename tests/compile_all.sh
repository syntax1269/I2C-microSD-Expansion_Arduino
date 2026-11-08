#!/bin/sh
# compile_all.sh — dual-toolchain compile matrix (PHASE3.md §8).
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
for ex in BasicReadWrite FileSizeCheck LongFileName AbruptRecovery; do
  echo "-- $ex --"
  arduino-cli compile --fqbn arduino:avr:uno --library . examples/$ex
done

echo "compile_all: M3 gate GREEN (4 examples build on arduino-cli + ESP32 bench)"
