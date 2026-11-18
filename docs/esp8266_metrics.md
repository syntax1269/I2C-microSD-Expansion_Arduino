# ESP8266 (ESP-01S) + ESP32 — measured metrics

> **Measured on module firmware 18.7.6.** The current bench grid (v18.8.19,
> 100 kHz / 400 kHz / 1 MHz, byte-verified) is in `docs/metrics.md`; the HTTP
> layer numbers here remain the web-demo reference.

Two hosts, same I²C microSD Expansion module v18.7.6 (rev 2), same host library, same
pattern `b[i]=(i*7+3)&0xFF`, streamed write→commit→read→verify. ESP8266
erase at start; cards differ (ESP8266 FAT16/SD2 1.98 GiB, ESP32 FAT32/SDHC 7.82 GiB).

## ESP8266 — 12-speed sweep (W/R KiB/s, all PASS)

| Size | 100 kHz @80 | 400 kHz @80 | 1 MHz @80 | 100 kHz @160 | 400 kHz @160 | 1 MHz @160 |
|---|---|---|---|---|---|---|
| 256 B | 2.4/3.1 | 3.2/4.8 | 3.2/4.8 | 2.1/3.0 | 3.2/4.8 | 3.0/5.4 |
| 2 KB | 4.8/5.6 | 12.2/13.1 | 12.2/13.1 | 4.9/5.4 | 11.6/12.7 | 14.6/15.3 |
| 10 KB | 5.7/6.0 | 16.8/16.2 | 16.4/16.2 | 5.5/5.9 | 15.7/15.6 | 20.7/21.1 |
| 262 KB | 5.8/6.1 | 18.3/17.1 | 18.3/17.2 | 5.7/6.0 | 16.9/16.5 | 22.7/23.1 |

64 KB CRC `D660AF09` PASS @400k + 1M both CPUs. LegacyOps battery: **17/17 FAIL 0** at 100k/400k/1M both CPUs
(ESP8266 shows no 1 MHz small-op flake). 80 MHz Free heap 49,440; sweep sketch 31,024 B RAM (37.9%) / 277,783 B flash (36.5%).
ESP01S pins: SDA GPIO0 / SCL GPIO2 (scanner 0x6E ACK at 100k+400k; GPIO4/5 zero ACKs). Flash via `tool-esptoolpy` only
(PlatformIO `tool-esptool` times out on 26 MHz crystal part). CPU note: at 80 MHz the ESP8266 Wire clock clamps 1 MHz to 400 kHz (identical 400k/1M rates); 160 MHz unlocks true 1 MHz Fm+.

## ESP32 — reference (from bench)

| Test | Result |
|---|---|
| LegacyOps | 17/17 @100k/400k (1 MHz: worker-queue flake in smol ops) |
| BasicReadWrite 64 KB | PASS, CRC `D660AF09` @400k+1M |
| 1 MB WebSDModule (sync) | **19.0 KiB/s up / 14.7 KiB/s down** @1 MHz |
| 1 MB WebSDModuleAsync | **20.8 KiB/s up / 10.0 KiB/s down** @1 MHz (uncapped callback) |

Takeaway: ESP8266 @160 MHz @1 MHz (22.7/23.1 KiB/s streamed) exceeds ESP32's
HTTP-layer numbers because the sweep here is raw I2C without TCP/HTTP framing — not comparable to the web demo. 
The useful comparison is within-MCU CPU clock effect: 80→160 MHz gains only show at 1 MHz Fm+.

## Web browser test — ESP8266 slim (`examples/WebSDModuleEsp8266`, COM5 @ 10.9.50.148)

Slim port (streamed HTML, 8 DirEntries) — full 16 KB Explorer does not fit ESP8266 DRAM (`.bss` outside `dram0`). WiFi `Cybus`, I2C 1 MHz SDA0/SCL2.

| CPU | 1 MB upload (curl `file=@up1m.bin` → `OK`) | 1 MB download (`/download?file=/up1m.bin`, chunked) |
|---|---|---|
| 80 MHz | **91.7 s → 11.2 KiB/s** | **105.9 s → 9.7 KiB/s** (re-run at 92.4 s → 11.1 KiB/s, hash `fbbab289…` byte-identical) |
| 160 MHz | **71.5 s → 14.3 KiB/s** (`OK`) | **88.2 s → 11.6 KiB/s** (size OK, **hash differs** `edb913f4…` — upload at 160 MHz + 1 MHz Fm+ corrupts the stored file; raw sweep at 160/1M is clean, web path copies multipart slots differently) |

Findings:
- Known-`Content-Length` downloads truncate at the tail (480 B short, `curl rc 18`); chunked `(size_t)-1` fixed it for 1 MB.
- Two-shell abort (S2 `curl` kill at 3 s) on ESP8266 web: **reboot** (no probe) — `ESP8266WebServer` `sendContent` blocks the loop past the 1 s WDT, unlike ESP32's 200 ms `client.setTimeout` guard. Keep this twin for speed only; abort hardening is future work.


## Repro

```sh
# COM5 = ESP-01S (erase first, CP210x)
python ~/.platformio/packages/tool-esptoolpy/esptool.py --port COM5 erase_flash
Copy-Item tests\SweepEsp8266\Sweep.ino src\main.cpp
pio run -e esp8266_80 && python ~/.platformio/packages/tool-esptoolpy/esptool.py --port COM5 --baud 115200 write_flash 0x00000 .pio\build\esp8266_80\firmware.bin
pio run -e esp8266_160 && python ~/.platformio/packages/tool-esptoolpy/esptool.py --port COM5 --baud 115200 write_flash 0x00000 .pio\build\esp8266_160\firmware.bin
```




