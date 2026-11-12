# BasicReadWrite

64 KB flow-paced round-trip + CRC32 (bench oracle `afulltest`).

## Run

```cpp
#include <I2C_microSD_Expansion.h>
// module.begin(0x6E, 400000)  — change the second arg for 100 kHz / 1 MHz
```

Prints `wrote 65536 B in Nms` then `hash=D660AF09` + `PASS`.

## Proves

- Harness `afulltest` 52/52, hash `D660AF09` (byte-perfect, 0 mismatches).



