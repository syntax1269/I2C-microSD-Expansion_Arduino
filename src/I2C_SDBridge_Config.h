#ifndef I2C_SDBRIDGE_CONFIG_H
#define I2C_SDBRIDGE_CONFIG_H
// I2C_SDBridge_Config.h — sketch knobs only. No MCU macros (§5).
// Timeout scaling (M1/M2, §3.3): timeoutScaled = base x 100000/sclHz, >=2x below 50 kHz Sm.
//   Bus-busy recovery (M1/M4) and per-core Wire error table also land here / in protocol.h.

#include <stdint.h>

#define I2CSDBRIDGE_DEFAULT_ADDRESS 0x6E
#define I2CSDBRIDGE_CHUNK_BYTES 64        // master push size, normal build (bridge blocks are 128 B)
#define I2CSDBRIDGE_POLL_MS 10            // STATUS poll pause
#define I2CSDBRIDGE_FLOW_POLL_MS 2        // rxFree re-check while write-blocked
#define I2CSDBRIDGE_OP_TIMEOUT_MS 15000   // x (100000/sclHz) at low clocks; >=2x below 50 kHz (§3.3)
#define I2CSDBRIDGE_COMMIT_TIMEOUT_MS 30000
#define I2CSDBRIDGE_PATH_MAX 260          // normal (LFN) — Tinyi2cStorage overrides below

// Tinyi2cStorage (curtailed USI tiny build — see PHASE3.md §3.1).
#ifdef Tinyi2cStorage
#undef I2CSDBRIDGE_CHUNK_BYTES
#define I2CSDBRIDGE_CHUNK_BYTES 16        // USI tiny: 16-B chunks (<<4 indexing, no div)
#undef I2CSDBRIDGE_PATH_MAX
#define I2CSDBRIDGE_PATH_MAX 25           // 8.3, one '/' max: 8+1+8+1+3+1 = 22 + NUL
#define I2CSDBRIDGE_POLLS_BEFORE_CLOSE 0  // culled diagnostics
#endif

#endif  // I2C_SDBRIDGE_CONFIG_H
