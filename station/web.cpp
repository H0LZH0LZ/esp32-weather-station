#include "web.h"
#include <Arduino.h>
#include <WebServer.h>
#include <WiFi.h>
#include "canvas.h"
#include "config.h"
#include "feed.h"
#include "log.h"
#include "names.h"
#include "net.h"
#include "rle.h"
#include "state.h"
#include "webpage.h"

namespace web {
namespace {
WebServer         server(80);
volatile float    fps = 0;
volatile Press    pressed = Press::None;
volatile int      viewWanted = -1;
volatile bool     frameWanted = false;
int               frameView = -1, frameViews = 0;   // gehören zur Kopie
SemaphoreHandle_t frameReady;
uint16_t*         frameCopy = nullptr;      // beide im PSRAM
uint8_t*          packed = nullptr;
constexpr size_t  PIXELS = size_t(Canvas::W) * Canvas::H;
enum class Later : uint8_t { Nothing, Reconnect, Restart };
Later             later = Later::Nothing;   // erst antworten, dann handeln
uint32_t          laterAt = 0;

String quote(const char* s) {
  String o = "\"";
  for (; *s; s++) {
    const char c = *s;
    if (c == '"' || c == '\\') { o += '\\'; o += c; }
    else if (uint8_t(c) < 0x20) { char b[8]; snprintf(b, sizeof(b), "\\u%04x", c); o += b; }
    else o += c;
  }
  return o + '"';
}
String quote(const String& s) { return quote(s.c_str()); }

void json(const String& s) {
  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "application/json", s);
}
void result(const char* code) { json(String("{\"r\":\"") + code + "\"}"); }   // Text dazu hat die Seite
void result(bool ok, const char* otherwise) { result(ok ? "ok" : otherwise); }
void soon(Later what) { later = what; laterAt = millis() + 500; }

// Änderungen nur von der eigenen Seite: Fremde Webseiten im selben Browser schicken ihren Namen als Origin mit
void post(const char* path, void (*handler)()) {
  server.on(path, HTTP_POST, [handler] {
    const String origin = server.header("Origin");
    if (origin.length() && origin != "http://" + server.hostHeader()) { server.send(403, "text/plain", "403"); return; }
    handler();
  });
}

void sendConfig() {
  const state::Data d = state::get();
  String j = "{\"p\":{";
  for (int i = 0; i < PARAM_COUNT; i++) {
    const ParamInfo& p = PARAMS[i];
    j += String(i ? "," : "") + '"' + p.key + "\":[" + d.set.v[i] + ',' + p.min + ',' + p.max + ',' + p.def + ']';
  }
  j += "},\"places\":[";
  for (int i = 0; i < d.places.count; i++) {
    const Place& p = d.places.list[i];
    j += String(i ? "," : "") + "{\"name\":" + quote(p.name) + ",\"lat\":" + String(p.lat, 4) + ",\"lon\":" + String(p.lon, 4) + '}';
  }
  json(j + "],\"cur\":" + d.places.current + '}');
}

void postConfig() {
  for (int i = 0; i < PARAM_COUNT; i++)
    if (server.hasArg(PARAMS[i].key)) state::set(i, server.arg(PARAMS[i].key).toInt());
  sendConfig();
}

void postPlace() {
  String name = server.arg("name");
  name.trim();
  if (!name.length() || !server.arg("lat").length() || !server.arg("lon").length()) { result("invalid"); return; }
  const float lat = server.arg("lat").toFloat(), lon = server.arg("lon").toFloat();
  const bool full = state::get().places.count == Places::MAX;
  result(state::addPlace(name.c_str(), lat, lon), full ? "fullplaces" : "invalid");
}
int index() { return server.arg("i").length() ? int(server.arg("i").toInt()) : -1; }

void sendStatus() {
  const bool on = net::online();
  const state::Data d = state::get();
  static Weather w;
  char error[96] = "";
  feed::State s = feed::State::Waiting;
  if (d.places.count) s = feed::get(d.places.list[d.places.current], w, error, sizeof error);
  else w = Weather();
  const int64_t now = time(nullptr);
  static const char* const NAMES[] = {"waiting", "clock", "loading", "ready", "error"};
  String j = "{" + names::json() + ",\"online\":" + (on ? 1 : 0) + ",\"ssid\":" + quote(on ? WiFi.SSID() : String()) +
             ",\"ip\":\"" + (on ? WiFi.localIP().toString() : String()) + "\",\"rssi\":" + (on ? WiFi.RSSI() : 0) +
             ",\"ap\":" + (net::apOn() ? 1 : 0) + ",\"appass\":" + (net::apPass().length() ? 1 : 0) +
             ",\"weather\":\"" + NAMES[int(s)] + "\",\"age\":" + (w.updated ? int((now - w.updated) / 60) : -1) + ",\"error\":" + quote(error) +
             ",\"fps\":" + String(float(fps), 1) + ",\"heap\":" + ESP.getFreeHeap() / 1024 + ",\"up\":" + millis() / 1000 +
             ",\"v\":\"" FIRMWARE_VERSION "\",\"nets\":[";
  for (int i = 0; i < net::count(); i++) j += (i ? "," : "") + quote(net::ssid(i));
  json(j + "]}");
}

void sendLog() {
  static logbuf::Line* const lines = new logbuf::Line[logbuf::LINES];
  const int n = logbuf::copy(lines);
  String j = "{\"log\":[";
  for (int i = 0; i < n; i++)
    j += String(i ? "," : "") + '[' + String(long(lines[i].utc)) + ',' + lines[i].up + ',' + quote(lines[i].text) + ']';
  json(j + "]}");
}

void sendScreen() {
  if (!frameCopy || !packed) { server.send(503, "text/plain", "503"); return; }
  xSemaphoreTake(frameReady, 0);            // Rest einer abgebrochenen Anfrage
  frameWanted = true;
  if (!xSemaphoreTake(frameReady, pdMS_TO_TICKS(500))) { frameWanted = false; server.send(503, "text/plain", "503"); return; }
  const size_t n = rleEncode(frameCopy, PIXELS, packed);
  server.sendHeader("Cache-Control", "no-store");
  server.sendHeader("X-View", String(frameView) + "/" + frameViews);
  server.send_P(200, "application/octet-stream", reinterpret_cast<const char*>(packed), n);
}

// Erster Aufruf startet die Suche, weitere (mit ?poll) holen das Ergebnis ab
void sendScan() {
  if (!server.hasArg("poll")) net::startScan();
  if (net::scanning()) { json("{\"running\":1}"); return; }
  String j = "{\"running\":0,\"networks\":[";
  for (int i = 0; i < net::foundCount(); i++) {
    const net::Found& f = net::found(i);
    j += String(i ? "," : "") + "{\"ssid\":" + quote(f.ssid) + ",\"rssi\":" + f.rssi + ",\"open\":" + (f.open ? 1 : 0) + "}";
  }
  json(j + "]}");
}

void postWifi() {
  String ssid = server.arg("ssid");
  ssid.trim();
  if (!net::validNet(ssid, server.arg("pw"))) { result("invalid"); return; }
  if (!net::add(ssid, server.arg("pw"))) { result("full"); return; }
  result("ok");
  soon(Later::Reconnect);
}

void postWifiDelete() {
  const String ssid = server.arg("ssid");
  const bool current = net::online() && WiFi.SSID() == ssid;
  if (!net::remove(ssid)) { result("notfound"); return; }
  result("ok");
  if (current) soon(Later::Reconnect);
}

void run(void*) {
  net::begin();
  server.begin();
  for (;; delay(2)) {
    net::loop(millis());
    server.handleClient();
    state::loop(millis());                  // Schreiben ins Flash gehört auch nicht in die Anzeige
    if (later == Later::Nothing || int32_t(millis() - laterAt) < 0) continue;
    if (later == Later::Restart) {
      state::erase();
      net::erase();
      names::erase();
      ESP.restart();
    }
    later = Later::Nothing;
    net::reconnect();
  }
}
}  // namespace

void begin() {
  frameReady = xSemaphoreCreateBinary();
  frameCopy = static_cast<uint16_t*>(heap_caps_malloc(PIXELS * 2, MALLOC_CAP_SPIRAM));
  packed = static_cast<uint8_t*>(heap_caps_malloc(PIXELS * 3, MALLOC_CAP_SPIRAM));
  static const char* HEADERS[] = {"Origin"};
  server.collectHeaders(HEADERS, 1);

  server.on("/", HTTP_GET, [] {
    server.sendHeader("Content-Encoding", "gzip");
    server.sendHeader("Cache-Control", "no-cache");
    server.send_P(200, "text/html; charset=utf-8", reinterpret_cast<const char*>(PAGE_GZ), PAGE_GZ_LEN);
  });
  server.on("/font.woff2", HTTP_GET, [] {
    server.sendHeader("Cache-Control", "max-age=31536000");
    server.send_P(200, "font/woff2", reinterpret_cast<const char*>(FONT_WOFF2), FONT_WOFF2_LEN);
  });
  server.on("/api/config", HTTP_GET, sendConfig);
  server.on("/api/status", HTTP_GET, sendStatus);
  server.on("/api/log", HTTP_GET, sendLog);
  server.on("/api/screen", HTTP_GET, sendScreen);
  server.on("/api/scan", HTTP_GET, sendScan);
  post("/api/config", postConfig);
  post("/api/defaults", [] { state::defaults(); sendConfig(); });
  post("/api/place", postPlace);
  post("/api/place/select", [] { result(state::selectPlace(index()), "notfound"); });
  post("/api/place/delete", [] { result(state::removePlace(index()), "notfound"); });
  post("/api/button", [] {
    const bool key = server.arg("k") == "key";
    if (server.arg("long") == "1") pressed = key ? Press::KeyLong : Press::BootLong;
    else pressed = key ? Press::Key : Press::Boot;
    result("ok");
  });
  post("/api/view", [] {
    const int v = server.arg("v").length() ? int(server.arg("v").toInt()) : -1;
    const bool ok = v >= 0 && v < int(View::Count);
    if (ok) viewWanted = v;
    result(ok, "invalid");
  });
  post("/api/refresh", [] { feed::refresh(); result("ok"); });
  post("/api/wifi", postWifi);
  post("/api/wifi/delete", postWifiDelete);
  post("/api/appass", [] { result(net::setApPass(server.arg("pw")), "invalid"); });
  post("/api/host", [] { result(names::set(server.arg("name")), "badname"); });
  post("/api/reset", [] { result("ok"); soon(Later::Restart); });
  server.onNotFound([] {
    if (!net::apOn()) { server.send(404, "text/plain", "404"); return; }
    // Setup-WLAN: das Handy fragt fremde Adressen ab und öffnet dann von selbst diese Seite
    server.sendHeader("Location", "http://" + WiFi.softAPIP().toString() + "/");
    server.send(302, "text/plain", "");
  });
  xTaskCreatePinnedToCore(run, "netz", 10240, nullptr, 1, nullptr, 0);
}

Press takePress() {
  const Press p = pressed;
  if (p != Press::None) pressed = Press::None;
  return p;
}

int takeView() {
  const int v = viewWanted;
  if (v >= 0) viewWanted = -1;
  return v;
}

void offerFrame(const uint16_t* frame, int view, int views) {
  if (!frameWanted || !frameCopy) return;
  frameWanted = false;
  memcpy(frameCopy, frame, PIXELS * 2);
  frameView = view;
  frameViews = views;
  xSemaphoreGive(frameReady);
}

void setFps(float f) { fps = f; }
}  // namespace web
