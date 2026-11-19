# WebSDModule vs WebSDModuleAsync — two HTTP stacks, one module

Two ESP32 Explorer demos for the I²C microSD Expansion
(firmware **v18.7.6+**, protocol rev 2). Same GUI, same `/api/*` JSON,
same I2C 1 MHz (`microSDexp.begin(0x6E, 1000000)`), same 128 B chunks —
only the HTTP layer differs.

| | `WebSDModule` (sync) | `WebSDModuleAsync` (async) |
|---|---|---|
| Header | `#include <WebServer.h>` | `#include <ESPAsyncWebServer.h>` + `#include <AsyncTCP.h>` |
| Server | `WebServer g_server(80); g_server.begin();` | `AsyncWebServer g_server(80); g_server.begin();` |
| Loop | `g_server.handleClient();` | `delay(10);` (AsyncTCP owns its task) |
| Handler | `void h()` reads `g_server.arg("DIR")` | `void h(AsyncWebServerRequest *req)` reads `req->hasParam / getParam` |
| Download | `g_server.sendContent(buf,n)` chunk loop | `req->beginResponse(mime, sz, fill callback)` |
| Upload | `HTTP_POST` + `handleUploadPiece` (START/WRITE/END/ABORTED) | `onUpload(req, filename, index, data, len, final)` + final `handleUploadPost` |
| Abort | client disconnect detected via `client.connected()` + 200 ms `setTimeout` | AsyncTCP drops the response; the module's 5 s idle-flush closes the file and the next open's barrier resyncs |
| Threads | one (loop task) | two (loop task idle + AsyncTCP task serving) |

> **Security:** this demo has no authentication and is intended for a
> trusted LAN only. Dynamic filenames and `DIR` arguments are HTML-, URL-
> and JSON-escaped before rendering, but the endpoints themselves are open.

## Why two?

The sync `WebServer` is the Arduino standard — simplest, already
abort-hardened (see v0.1.12), and it was the bench for every speed
number so far (1 MB: 19.0 KiB/s up / 14.7 KiB/s down at 1 MHz).

`ESPAsyncWebServer` (ESP32Async fork) is the other "most common" ESP32
HTTP stack — the one students reach for when they need many concurrent
connections or WebSockets. It runs handlers in the AsyncTCP task, so a
second `curl` can be accepted while the first streams, and a killed
client no longer wedges the server. The module itself is still
synchronous I2C (one 64 B hop per `fileRead`/`fileWrite`), so a large
transfer still occupies its AsyncTCP callback — the win is robustness
and concurrency, not raw I2C throughput.

## Routing parity

```
/                          GET   Explorer shell (status °F, free space, tabs)
//listSDCard?DIR=/        GET   Paged directory table + upload form
/upload?dest=/            POST  Multipart streaming (openFile "w" -> fileWrite -> fileClose)
/download?file=/…         GET   Streams a file (callback chunk response)
/deleteFile               POST  module remove() + 303 redirect
/action/mkdir  /action/rmdir  /action/append   POST
/api/status /api/version /api/info /api/temp /api/size /api/exists  GET  JSON
/api/list?DIR=/           GET   JSON listing
```

`dest` differs on purpose: the async twin takes `dest` as a **query
parameter** (`/upload?dest=/`). Multipart fields *after* the file part
are not parsed until the upload finishes, so a `/Data` drop has to
encode its target in the URL. The sync demo reads the POST field
`dest` during `UPLOAD_FILE_START`; the HTML/JS in both listings was
adjusted so each twin posts the way its stack can parse.

## Build (PlatformIO)

```ini
[env:esp32async]
platform = espressif32
framework = arduino
board = esp32dev
lib_deps =
    ESP32Async/ESPAsyncWebServer @ 3.6.0
    ESP32Async/AsyncTCP @ 3.3.2
src_dir = examples/WebSDModuleAsync
build_flags = -I src
```

Then `pio run -e esp32async -t upload` and watch Serial for the DHCP
line (`Async HTTP server started @ http://<ip>/`). The sync twin stays
on `pio run -e esp32dev` (see `platformio.ini`).

## Tests to run on both

Two-shell abort capture (S1 Serial `COM4`) + S2 curl kill mid-download
of the 5.6 MB file, probe `api/status` — must answer immediately.

1 MB file up/down at 1 MHz — record KiB/s for each twin; the module
path is identical, so differences are the HTTP layer in isolation.

`curl -F file=@test.bin http://<ip>/upload?dest=/`




