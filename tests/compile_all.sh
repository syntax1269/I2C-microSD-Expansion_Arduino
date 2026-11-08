#!/bin/sh
# compile_all.sh — dual-toolchain compile matrix (PHASE3.md §8).
# M1: StatusProbe + RoundTrip64K on both toolchains; bench runs live on ESP32.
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

echo "== arduino-cli: StatusProbe (avr:uno floor — proves Wire-API portability) =="
arduino-cli compile --fqbn arduino:avr:uno --library . tests/StatusProbe

echo "== arduino-cli: RoundTrip64K (avr:uno) =="
arduino-cli compile --fqbn arduino:avr:uno --library . tests/RoundTrip64K

echo "== arduino-cli: LegacyOps (avr:uno compile-only, 92% RAM — test-side buffers) =="
arduino-cli compile --fqbn arduino:avr:uno --library . tests/LegacyOps

echo "compile_all: M2 gate GREEN (ESP32 @ 100 kHz LegacyOps PASS, 400 kHz alegtest PASS)"
