# WebSDModuleEsp8266 — ESP01-S Explorer (sync `ESP8266WebServer`)

ESP8266 twin of `examples/WebSDModule/` (ESP32). Same Explorer GUI, same
`/api/*`, same I2C 1 MHz (`microSDexp.begin(0x6E, 1000000)`),°F Die temp, abort-safe
`client.connected()` download. ESP01-S pins are sketched here, not in the
library: `Wire.begin(0, 2)` (SDA GPIO0 / SCL GPIO2) before `microSDexp.begin()`.

> **Security:** this demo has no authentication and is intended for a
> trusted LAN only. Dynamic filenames and `DIR` arguments are HTML-, URL-
> and JSON-escaped before rendering, but the endpoints themselves are open.

## Build / flash (the serial port, manual esptool — tool-esptool drops 26 MHz)

```sh
Copy-Item examples\WebSDModuleEsp8266\WebSDModuleEsp8266.ino src\main.cpp
pio run -e esp8266_80   && python ~/.platformio/packages/tool-esptoolpy/esptool.py --port the serial port --baud 115200 write_flash 0x00000 .pio\build\esp8266_80\firmware.bin
pio run -e esp8266_160  && python ~/.platformio/packages/tool-esptoolpy/esptool.py --port the serial port --baud 115200 write_flash 0x00000 .pio\build\esp8266_160\firmware.bin
```

Two shells for an abort test (S1 serial monitor, S2 curl `/download?file=/VisualStudioSetup.exe` kill),
then 1 MB up/down curls at 10.9.50.188 for speed parity with ESP32.




