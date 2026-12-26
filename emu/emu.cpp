// Browser: bindet den unveränderten Zeichencode der Firmware an JavaScript an (web/display.js).
// Gebaut von tools/build_web.sh.
#include <stdlib.h>
#include "../station/openmeteo.h"
#include "../station/rle.h"
#include "../station/sample.h"
#include "../station/settings.h"
#include "../station/views.h"

#define EXPORT(name) extern "C" __attribute__((export_name(#name)))

static uint16_t frame[Canvas::W * Canvas::H];
static uint8_t  packed[Canvas::W * Canvas::H * 3];
static Settings settings;
static Weather  weather;
static char     place[48];
static int64_t  now_ = SAMPLE_NOW;
static char     message[800];
static char*    input = nullptr;
static Radar    radar_;
static bool     covered = true, radarFailed = false;

// Einstellungen aus derselben Tabelle wie in der Firmware. what: 0 kleinster, 1 größter Wert, 2 Standard
EXPORT(params) int params_() { return PARAM_COUNT; }
EXPORT(key) const char* key_(int i) { return PARAMS[i].key; }
EXPORT(limit) int limit_(int i, int what) { return what == 0 ? PARAMS[i].min : what == 1 ? PARAMS[i].max : PARAMS[i].def; }
EXPORT(set) void set_(int i, int v) { settings.set(i, v); }
EXPORT(nextView) int nextView_(int v) { return settings.nextView(v, covered); }
EXPORT(hasView) int hasView_(int v) { return settings.hasView(v); }

EXPORT(place) char* place_() { return place; }           // hierhin schreibt JavaScript den Ortsnamen
EXPORT(scene) void scene_(int s, int night, double lat, double lon) {
  covered = radar::covers(float(lat), float(lon));
  radarFailed = false;
  if (covered) sampleRadar(radar_, Scene(s), night, float(lat), float(lon));
  sampleWeather(weather, Scene(s), night);
  weather.sample = false;                                 // die Demo-Seite kennzeichnet die Werte selbst
  memcpy(weather.place, place, sizeof place);
  now_ = sampleTime(night);
}
// Echte Werte: JavaScript schreibt die Antwort nach input(), parse() wertet sie wie die Firmware aus
EXPORT(url) const char* url_(double lat, double lon) { openmeteo::buildUrl(message, sizeof message, float(lat), float(lon)); return message; }
EXPORT(input) char* input_(int length) { free(input); return input = static_cast<char*>(malloc(size_t(length))); }
EXPORT(error) const char* error_() { return message; }
EXPORT(parse) int parse_(int length, double utc) {
  Weather w;
  memcpy(w.place, place, sizeof place);
  if (!openmeteo::parse(input, size_t(length), int64_t(utc), w, message, sizeof message)) return 1;
  weather = w;
  return 0;
}
// Radar: covers() 0 = Ort außerhalb; parseRadar wie parse; radarState(1) = Abruf fehlgeschlagen, Grund steht in error()
EXPORT(covers) int covers_(double lat, double lon) {
  covered = radar::covers(float(lat), float(lon));
  radar_.updated = 0;
  radarFailed = false;
  return covered;
}
EXPORT(radarUrl) const char* radarUrl_(double lat, double lon) { radar::buildUrl(message, sizeof message, float(lat), float(lon)); return message; }
EXPORT(parseRadar) int parseRadar_(int length, double lat, double lon, double utc) {
  radarFailed = !radar::parse(input, size_t(length), float(lat), float(lon), int64_t(utc), radar_, message, sizeof message);
  return radarFailed;
}
// Zeichnet und packt ein Bild wie /api/screen, Rückgabe: Anzahl Bytes ab data()
EXPORT(data) const uint8_t* data_() { return packed; }
// utc 0 = Uhrzeit des Beispielwetters
EXPORT(draw) int draw_(int view, double ms, double utc) {
  const int64_t now = utc > 0 ? int64_t(utc) : now_;
  Canvas c(frame);
  RadarInfo info;
  info.covered = covered;
  info.error = radarFailed ? "Bright Sky" : "";
  if (radar_.updated && covered) info.data = &radar_;
  render(c, View(view), weather, settings.options(weather, now), now, uint32_t(ms), info);
  return int(rleEncode(frame, Canvas::W * Canvas::H, packed));
}
EXPORT(loading) int loading_() {
  Canvas c(frame);
  const Options o = settings.options(weather, now_);
  renderMessage(c, o, o.lang == Lang::De ? "Lade Wetter …" : "Loading weather …", "");
  return int(rleEncode(frame, Canvas::W * Canvas::H, packed));
}
EXPORT(info) int info_(int online) {                      // WLAN-Info, ohne Heimnetz: Ersteinrichtung
  Canvas c(frame);
  NetInfo n;
  n.ap = true;
  if (online) {
    n.known = n.online = true;
    strcpy(n.ssid, "FRITZ!Box Demo");
    strcpy(n.ip, "192.168.178.42");
    strcpy(n.host, "weather-station");
  }
  strcpy(n.apName, "Weather-Station");
  renderInfo(c, settings.options(weather, now_), n);
  return int(rleEncode(frame, Canvas::W * Canvas::H, packed));
}
