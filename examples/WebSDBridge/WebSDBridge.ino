// WebSDBridge.ino — ESP32 Wi-Fi WebServer on the bridge (zero-heap demo).
// M5 functional demo: upload/download SD-card files over HTTP using the
// I2CSDBridge library. Wi-Fi credentials below; the DHCP IP prints on Serial.
// Library rules (§4): no heap (no dynamic strings or allocation), fixed
// buffers + bounded snprintf, <stdint.h> types, packed wire structs,
// no STL/iostream/exceptions/RTTI, bitwise over div/mod, inline only moves.
// WebServer API surfaces heap text temporaries internally (framework); this
// sketch never stores vectors or heap — all paths/buffers are char[][].
#include <WiFi.h>
#include <WebServer.h>
#include <ATtiny3224_I2C_SD_Bridge.h>

#define BRIDGE_ADDR 0x6E
#define SSID_TEXT "Cybus Industries Network"
#define PASS_TEXT "CyB3Rm3n"
#define MAX_PATH 260
#define MAX_ENTRIES 16
#define IO_BUFSZ 128

static I2CSDBridge g_bridge;
static WebServer g_server(80);

static File *g_upload = nullptr;
static bool g_upload_ok = false;
static uint32_t g_upload_bytes = 0;

static DirEntry g_entries[MAX_ENTRIES];
static char g_num[16];

static void copyArg(const char *key, char *dst, size_t cap) {
  auto v = g_server.arg(key);
  const char *s = v.c_str();
  size_t n = 0;
  while (n + 1 < cap && s[n] != '\0') {
    dst[n] = s[n];
    n++;
  }
  dst[n] = '\0';
}

static void copyUri(char *dst, size_t cap) {
  auto v = g_server.uri();
  const char *s = v.c_str();
  size_t n = 0;
  while (n + 1 < cap && s[n] != '\0') {
    dst[n] = s[n];
    n++;
  }
  dst[n] = '\0';
}

static size_t boundedLen(const char *p) {
  size_t n = 0;
  while (p != nullptr && p[n] != '\0' && n < MAX_PATH) n++;
  return n;
}

// path join: dst = dir + "/" + name, dir=="/", normalize per SdFat.
static void joinPath(const char *dir, const char *name, char *dst, size_t cap) {
  size_t n = 0;
  bool root = (dir[0] == '/' && dir[1] == '\0');
  if (!root) {
    while (dir[n] != '\0' && n + 1 < cap) {
      dst[n] = dir[n];
      n++;
    }
    if (n + 1 < cap) dst[n++] = '/';
  } else {
    dst[n++] = '/';
  }
  size_t i = 0;
  while (name[i] != '\0' && n + 1 < cap) {
    dst[n++] = name[i++];
  }
  dst[n] = '\0';
}

static void dirOf(const char *p, char *dst, size_t cap) {
  int s = -1;
  for (int i = 0; p[i] != '\0' && i < MAX_PATH; i++) {
    if (p[i] == '/') s = i;
  }
  if (s <= 0) {
    dst[0] = '/';
    dst[1] = '\0';
    return;
  }
  for (int i = 0; i < s && (size_t)i + 1 < cap; i++) dst[i] = p[i];
  dst[s] = '\0';
}

// basename only, into dst (path never echoed back with heap).
static void baseOf(const char *p, char *dst, size_t cap) {
  int s = -1;
  for (int i = 0; p[i] != '\0' && i < MAX_PATH; i++) {
    if (p[i] == '/') s = i;
  }
  size_t n = 0;
  for (int i = s + 1; p[i] != '\0' && n + 1 < cap; i++) dst[n++] = p[i];
  dst[n] = '\0';
}

static const char *mimeOf(const char *p) {
  size_t n = boundedLen(p);
  if (n >= 4 && (p[n - 4] == '.' && (p[n - 3] == 'h' || p[n - 3] == 'H') &&
                 (p[n - 2] == 't' || p[n - 2] == 'T') &&
                 (p[n - 1] == 'm' || p[n - 1] == 'M'))) return "text/html";
  if (n >= 4 && p[n - 4] == '.' && (p[n - 3] == 'c' || p[n - 3] == 'C') &&
              (p[n - 2] == 's' || p[n - 2] == 'S') &&
              (p[n - 1] == 's' || p[n - 1] == 'S')) return "text/css";
  if (n >= 3 && p[n - 3] == '.' && (p[n - 2] == 'j' || p[n - 2] == 'J') &&
              (p[n - 1] == 's' || p[n - 1] == 'S')) return "application/javascript";
  if (n >= 4 && p[n - 4] == '.' && (p[n - 3] == 'p' || p[n - 3] == 'P') &&
              (p[n - 2] == 'n' || p[n - 2] == 'N') &&
              (p[n - 1] == 'g' || p[n - 1] == 'G')) return "image/png";
  if (n >= 4 && p[n - 4] == '.' && (p[n - 3] == 'j' || p[n - 3] == 'J') &&
              (p[n - 2] == 'p' || p[n - 2] == 'P') &&
              (p[n - 1] == 'g' || p[n - 1] == 'G')) return "image/jpeg";
  if (n >= 3 && p[n - 3] == '.' && (p[n - 2] == 't' || p[n - 2] == 'T') &&
              (p[n - 1] == 'x' || p[n - 1] == 'X')) return "text/plain";
  return "application/octet-stream";
}

static void serveFile(const char *path, bool download) {
  if (!g_bridge.exists(path)) {
    g_server.send(404, "text/html", "Not found");
    return;
  }
  const char *mime = download ? "application/octet-stream" : mimeOf(path);
  uint32_t sz = g_bridge.fileSize(path);
  File *f = openFile(&g_bridge, path, "r");
  if (!f) {
    g_server.send(500, "text/plain", "open failed");
    return;
  }
  g_server.setContentLength(sz);
  g_server.send(200, mime, "");
  static uint8_t buf[IO_BUFSZ];
  uint32_t left = sz;
  bool err = false;
  while (left > 0) {
    size_t want = left > sizeof(buf) ? sizeof(buf) : (size_t)left;
    size_t n = fileRead(f, buf, want);
    if (n == 0) {
      err = true;
      break;
    }
    g_server.sendContent((const char *)buf, n);
    left -= (uint32_t)n;
    yield();
  }
  fileClose(f);
  g_server.sendContent("");
  if (err) Serial.println("download stream error");
}

static void handleRoot() {
  static char buf[1024];
  size_t n = 0;
  auto put = [&](const char *s) {
    size_t i = 0;
    while (s[i] != '\0' && n + 1 < sizeof(buf)) buf[n++] = s[i++];
  };
  put("<!DOCTYPE html><html><head><title>ATtiny3224 I2C SD Bridge</title></head><body>");
  put("<h1>ATtiny3224 I2C SD Bridge</h1>\nBridge 0x6E · <a href='/listSDCard?DIR=/'>List SD Card</a><p>");
  put("<form method='POST' action='/upload' enctype='multipart/form-data'>"
      "<input type='file' name='file'><button>Upload</button></form></p>");
  put("<h3>curl</h3><pre>curl -F file=@test.txt http://&lt;ip&gt;/upload\n"
      "curl -o test.txt 'http://&lt;ip&gt;/download?file=/test.txt'\n"
      "curl 'http://&lt;ip&gt;/listSDCard?DIR=/'\ncurl 'http://&lt;ip&gt;/api/status'\n</pre>");
  buf[n] = '\0';
  g_server.send(200, "text/html", buf);
}

static void handleList() {
  static char dir[MAX_PATH];
  if (g_server.hasArg("DIR")) copyArg("DIR", dir, sizeof(dir));
  else {
    dir[0] = '/';
    dir[1] = '\0';
  }
  int page = 1;
  if (g_server.hasArg("page")) page = g_server.arg("page").toInt();
  if (page < 1) page = 1;
  static char html[4096];
  int n = snprintf(html, sizeof(html),
                   "<!DOCTYPE html><html><head><title>%s</title><style>"
                   "body{font-family:sans-serif}table{border-collapse:collapse}th,td{border:1px solid #ddd;padding:6px}"
                   "th{background:#f2f2f2}</style></head><body><h1>%s</h1>",
                   dir, dir);
  if (n < 0) n = 0;
  if ((size_t)n >= sizeof(html)) n = (int)sizeof(html) - 1;
  char parent[MAX_PATH];
  dirOf(dir, parent, sizeof(parent));
  if (!(dir[0] == '/' && dir[1] == '\0')) {
    snprintf(html + n, sizeof(html) - (size_t)n,
             "<p><a href='/listSDCard?DIR=%s'>&#8592; Up</a></p>", parent);
  }
  n += (int)strlen(html + n);
  if ((size_t)n >= sizeof(html)) n = (int)sizeof(html) - 1;
  uint8_t count = g_bridge.listDir(dir, g_entries, MAX_ENTRIES);
  char row[512];
  snprintf(html + n, sizeof(html) - (size_t)n,
           "<table><tr><th>Type</th><th>Delete</th><th>Name</th><th>Size</th></tr>");
  n += (int)strlen(html + n);
  for (uint8_t i = 0; i < count; i++) {
    char entry[MAX_PATH];
    joinPath(dir, g_entries[i].name, entry, sizeof(entry));
    if (g_entries[i].isDir) {
      snprintf(row, sizeof(row),
               "<tr><td>[D]</td><td>---</td><td><a href='./listSDCard?DIR=%s'>%s/</a></td><td>---</td></tr>",
               entry, g_entries[i].name);
    } else {
      snprintf(row, sizeof(row),
               "<tr><td>[F]</td><td><form method='POST' action='/deleteFile' style='display:inline'>"
               "<input type='hidden' name='file' value='%s'><button>Del</button></form></td>"
               "<td><a href='/download?file=%s'>%s</a></td><td>%lu</td></tr>",
               entry, entry, g_entries[i].name, (unsigned long)g_entries[i].size);
    }
    snprintf(html + n, sizeof(html) - (size_t)n, "%s", row);
    n += (int)strlen(html + n);
    if ((size_t)n >= sizeof(html)) break;
  }
  snprintf(html + n, sizeof(html) - (size_t)n,
           "</table><p><form method='POST' action='/upload' enctype='multipart/form-data'>"
           "<input type='hidden' name='dest' value='%s'><input type='file' name='file'>"
           "<button>Upload here</button></form></p></body></html>",
           dir);
  g_server.send(200, "text/html", html);
}

static void handleDelete() {
  if (g_server.method() != HTTP_POST) {
    g_server.send(405, "text/plain", "Method Not Allowed");
    return;
  }
  static char path[MAX_PATH];
  copyArg("file", path, sizeof(path));
  if (path[0] == '\0') {
    g_server.send(400, "text/plain", "Missing file argument");
    return;
  }
  bool ok = g_bridge.remove(path);
  if (ok) {
    static char parent[MAX_PATH];
    dirOf(path, parent, sizeof(parent));
    static char loc[300];
    snprintf(loc, sizeof(loc), "/listSDCard?DIR=%s", parent);
    g_server.sendHeader("Location", loc, true);
    g_server.send(303, "text/plain", "");
  } else {
    g_server.send(500, "text/plain", "Failed to delete file");
  }
}

static void handleUploadPiece() {
  HTTPUpload &up = g_server.upload();
  if (up.status == UPLOAD_FILE_START) {
    char dest[MAX_PATH];
    if (g_server.hasArg("dest")) copyArg("dest", dest, sizeof(dest));
    else {
      dest[0] = '/';
      dest[1] = '\0';
    }
    char base[MAX_PATH];
    const char *fn = up.filename.c_str();
    baseOf(fn, base, sizeof(base));
    if (base[0] == '\0') {
      base[0] = 'u';
      base[1] = '.';
      base[2] = 'b';
      base[3] = 'i';
      base[4] = 'n';
      base[5] = '\0';
    }
    static char target[MAX_PATH];
    joinPath(dest, base, target, sizeof(target));
    Serial.printf("upload -> %s\n", target);
    g_upload = openFile(&g_bridge, target, "w");
    g_upload_ok = (g_upload != nullptr);
    g_upload_bytes = 0;
  } else if (up.status == UPLOAD_FILE_WRITE) {
    if (g_upload && g_upload_ok) {
      if (fileWrite(g_upload, up.buf, up.currentSize) != up.currentSize) {
        g_upload_ok = false;
      } else {
        g_upload_bytes += up.currentSize;
      }
    }
  } else if (up.status == UPLOAD_FILE_END) {
    if (g_upload) {
      if (g_upload_ok) fileClose(g_upload);
      g_upload = nullptr;
    }
    Serial.printf("upload end %lu %s\n", (unsigned long)g_upload_bytes,
                  g_upload_ok ? "OK" : "FAIL");
  }
}

static void handleUploadPost() {
  char msg[32];
  snprintf(msg, sizeof(msg), "%s %lu", g_upload_ok ? "OK" : "FAIL",
           (unsigned long)g_upload_bytes);
  g_server.send(g_upload_ok ? 200 : 500, "text/plain", msg);
}

static void handleDownload() {
  static char path[MAX_PATH];
  if (g_server.hasArg("file")) copyArg("file", path, sizeof(path));
  else copyUri(path, sizeof(path));
  if (path[0] == '\0') {
    g_server.send(400, "text/plain", "Missing file argument");
    return;
  }
  bool dl = false;
  if (g_server.hasArg("download")) {
    const char *s = g_server.arg("download").c_str();
    dl = (s[0] == '1' || (s[0] != '\0' && s[0] != '0'));
  }
  serveFile(path, dl || g_server.hasArg("download"));
}

static void handleNotFound() {
  static char uri[MAX_PATH];
  copyUri(uri, sizeof(uri));
  if (g_bridge.exists(uri)) {
    serveFile(uri, false);
    return;
  }
  char row[512];
  snprintf(row, sizeof(row), "Not found: %s\nMethod: %s\nArgs: %d", uri,
           g_server.method() == HTTP_GET ? "GET" : "POST", (int)g_server.args());
  g_server.send(404, "text/html", row);
}

static void handleApiStatus() {
  StatusFrame st;
  if (!g_bridge.readStatus(st)) {
    g_server.send(503, "application/json", "{\"error\":\"no-bridge\"}");
    return;
  }
  static char b[256];
  snprintf(b, sizeof(b),
           "{\"rev\":%u,\"state\":%u,\"opDone\":%u,\"error\":%u,\"rxFree\":%u,"
           "\"txAvail\":%u,\"result\":%lu}",
           (unsigned)st.rev, (unsigned)st.state, (unsigned)st.opDone,
           (unsigned)st.error, (unsigned)st.rxFree, (unsigned)st.txAvail,
           (unsigned long)st.result);
  g_server.send(200, "application/json", b);
}

static void handleApiVersion() {
  char v[24];
  if (g_bridge.version(v, sizeof(v)) == 0) {
    g_server.send(500, "application/json", "{\"error\":\"no-bridge\"}");
    return;
  }
  char b[64];
  snprintf(b, sizeof(b), "{\"version\":\"%s\"}", v);
  g_server.send(200, "application/json", b);
}

static void handleApiInfo() {
  CardInfo ci;
  if (!g_bridge.cardInfo(&ci)) {
    g_server.send(500, "application/json", "{\"error\":\"no-bridge\"}");
    return;
  }
  char b[256];
  snprintf(b, sizeof(b),
           "{\"mounted\":%u,\"fatType\":%u,\"cardType\":%u,\"sectorCount\":%lu,"
           "\"freeClusters\":%lu,\"clusterCount\":%lu,\"sckHz\":%lu}",
           (unsigned)ci.mounted, (unsigned)ci.fatType, (unsigned)ci.cardType,
           (unsigned long)ci.sectorCount, (unsigned long)ci.freeClusters,
           (unsigned long)ci.clusterCount, (unsigned long)ci.sckHz);
  g_server.send(200, "application/json", b);
}

static void handleApiSize() {
  char path[MAX_PATH];
  copyArg("file", path, sizeof(path));
  char b[320];
  snprintf(b, sizeof(b), "{\"file\":\"%s\",\"size\":%lu,\"exists\":%d}", path,
           (unsigned long)g_bridge.fileSize(path),
           g_bridge.exists(path) ? 1 : 0);
  g_server.send(200, "application/json", b);
}

static void handleApiList() {
  char dir[MAX_PATH];
  if (g_server.hasArg("DIR")) copyArg("DIR", dir, sizeof(dir));
  else {
    dir[0] = '/';
    dir[1] = '\0';
  }
  uint8_t n = g_bridge.listDir(dir, g_entries, MAX_ENTRIES);
  static char out[2048];
  int m = snprintf(out, sizeof(out), "{\"dir\":\"%s\",\"count\":%u,\"entries\":[", dir, n);
  if (m < 0) m = 0;
  for (uint8_t i = 0; i < n; i++) {
    int k = snprintf(out + m, sizeof(out) - (size_t)m,
                     "%s{\"isDir\":%s,\"name\":\"%s\",\"size\":%lu}", i ? "," : "",
                     g_entries[i].isDir ? "true" : "false", g_entries[i].name,
                     (unsigned long)g_entries[i].size);
    if (k <= 0) break;
    m += k;
    if ((size_t)m >= sizeof(out)) break;
  }
  snprintf(out + m, sizeof(out) - (size_t)m, "]}");
  g_server.send(200, "application/json", out);
}

void setup() {
  Serial.begin(115200);
  delay(500);
  Serial.println("--- WebSDBridge start ---");
  WiFi.mode(WIFI_STA);
  WiFi.begin(SSID_TEXT, PASS_TEXT);
  Serial.print("WiFi connecting ");
  uint8_t tries = 0;
  while (WiFi.status() != WL_CONNECTED && tries < 40) {
    delay(500);
    Serial.print(".");
    tries++;
  }
  if (WiFi.status() == WL_CONNECTED) {
    Serial.println();
    Serial.print("WiFi connected IP: ");
    Serial.println(WiFi.localIP());
  } else {
    Serial.println("\nWiFi failed");
  }
  if (!g_bridge.begin(BRIDGE_ADDR, 400000)) {
    Serial.println(F("Bridge begin FAILED @0x6E"));
  } else {
    char v[24];
    g_bridge.version(v, sizeof(v));
    Serial.print("Bridge version: ");
    Serial.println(v);
  }
  g_server.on("/", handleRoot);
  g_server.on("/listSDCard", handleList);
  g_server.on("/upload", HTTP_POST, handleUploadPost, handleUploadPiece);
  g_server.on("/deleteFile", HTTP_POST, handleDelete);
  g_server.on("/download", handleDownload);
  g_server.on("/api/status", handleApiStatus);
  g_server.on("/api/version", handleApiVersion);
  g_server.on("/api/info", handleApiInfo);
  g_server.on("/api/size", handleApiSize);
  g_server.on("/api/list", handleApiList);
  g_server.onNotFound(handleNotFound);
  if (WiFi.status() == WL_CONNECTED) {
    g_server.begin();
    Serial.print("HTTP server started @ http://");
    Serial.print(WiFi.localIP());
    Serial.println("/");
  } else {
    Serial.println("HTTP server NOT started (no WiFi)");
  }
}

void loop() {
  g_server.handleClient();
}
