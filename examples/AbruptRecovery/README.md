# AbruptRecovery

Master-crash recovery: 1 KB partial write, 7 s of total I2C silence (module
idle-flushes + closes after 5 s), then the automatic barrier re-syncs.

- `FILE_SIZE` of the aborted file must be `1024` (clean prefix, 0 mismatches)
- A fresh 1 KB round-trip must pass immediately after

Mirrors harness `aabrupt` (PASS × 3 speeds at the firmware level).



