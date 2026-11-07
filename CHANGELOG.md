# Changelog

All notable changes to the **ATtiny3224 I2C SD Bridge host library** will be documented in this file.

The format is based on [Keep a Changelog](https://keepachangelog.com/en/1.1.0/), and this project adheres
to [Semantic Versioning](https://semver.org/spec/v2.0.0.html).

## [0.1.0] - TBD

### Added

- **M0 scaffold:** `library.properties`, `README.md`, `CHANGELOG.md`, MIT `LICENSE`, GitHub Actions `.github/workflows/compile.yml`, `src/protocol.h` + `src/I2C_SDBridge_Config.h` (headers only), `src/I2C_SDBridge.h` stub, `tests/compile_all.sh`, `tools/check_rules.sh`, `docs/toolchain.md`.
- Dual-toolchain pins: PlatformIO **6.2.0** + arduino-cli **1.5.1** (see `docs/toolchain.md`).
- Bridge requirement: firmware **>= 18.7.6** (protocol rev 2).
