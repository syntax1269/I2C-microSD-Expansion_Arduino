# WebSDModule (ESP32 functional demo)

ESP32 Wi-Fi WebServer streaming I2C SD-card files (adapted from the legacy
ESP8266 demo, `Legacy_Code/ESP8266_i2c-sdcard_webserver`, but on the v18.7.6
module + this library — not the legacy sync protocol).

> **Security:** this demo has no authentication and is intended for a
> trusted LAN only. Dynamic filenames and `DIR` arguments are HTML-, URL-
> and JSON-escaped before rendering, but the endpoints themselves are open.

## Run

```cpp
// Edit SSID/PASS at the top of WebSDModule.ino (demo defaults on the bench
// network), then open Serial @115200 and read the DHCP IP line (e.g.
//   HTTP server started @ http://192.168.x.x/
```

Wiring: ESP32 `GPIO21=SDA`, `GPIO22=SCL` → module `PA2/PA3`, common GND,
power the module from **5V *or* 3.3V (one only, never both)**, module `0x6E`.
No external shifter is needed (the module PCB carries NVT2002 5 V/3.3 V handling).
The module ships with **3.3k pull-ups fitted** (sized for Fm+/1 MHz); cut its underside
trace if your host already supplies pull-ups. Library `microSDexp.begin(MICROSDEXP_ADDR, 1000000)`.

## Bench results (ESP32 @ 400 kHz, DHCP 10.9.50.188)

- `/api/status` → `{"rev":2,"state":5,"opDone":..,..,"result":4096}`
- `/api/version` → `{"version":"18.7.6"}`, `/api/info` → `mounted=1, FAT32, SDHC`
- `/api/list?DIR=/` → `{"count":3,...,"name":"ct.txt","size":38}`
- Upload `ct.txt` (38 B) → `OK 38`; `/api/size` → `size 38, exists 1`;
  `/download?file=/ct.txt` → byte-identical (`diff` clean); `/deleteFile` → 303 → root list sans `ct.txt`.

## Browser

`/` → upload form + list navigation (paginated, 20/page). `/listSDCard?DIR=/`
lists root with download/delete; upload stores to the listed directory.

## curl

```bash
IP=<serial DHCP>, e.g. 192.168.1.50
curl -s http://$IP/api/version
curl -s http://$IP/api/info
curl -s "http://$IP/api/list?DIR=/"
curl -s "http://$IP/api/size?file=/Example64K.BIN"
echo hello > /tmp/test.txt
curl -s -F file=@/tmp/test.txt http://$IP/upload
curl -s -o /tmp/test.txt.out "http://$IP/download?file=/test.txt"
diff /tmp/test.txt /tmp/test.txt.out && echo OK
curl -s -X POST -d "file=/test.txt" http://$IP/deleteFile -L
```

Download speed is I2C-bound (≈17 KB/s @ 400 kHz); 64 KB settles in ~4 s.




