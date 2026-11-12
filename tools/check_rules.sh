#!/bin/sh
# check_rules.sh — zero-heap / C++-abstraction grep gate (PHASE3.md §4).
# Fails if any forbidden token appears in src/ or examples/.
set -e

ROOT="$(cd "$(dirname "$0")/.." && pwd)"

FAIL=0
check() {
  # $1 = pattern, $2 = label
  if grep -RInE -- "$1" "$ROOT/src" "$ROOT/examples" 2>/dev/null; then
    echo "FAIL: forbidden $2"
    FAIL=1
  fi
}

check '\b(malloc|free|realloc|calloc|new|delete)\b' 'heap allocator'
check '\bString\b' 'Arduino String'
check '\bstd::' 'STL'
check '#include[[:space:]]*<iostream>' 'iostream'
check '\b(try|catch)\b' 'exceptions'
check '\bvirtual\b' 'virtual (vtable)'

if [ "$FAIL" -ne 0 ]; then
  echo "check_rules: FAIL"
  exit 1
fi
echo "check_rules: PASS (no heap/String/STL/iostream/exceptions/virtual in src/ + examples/)"

