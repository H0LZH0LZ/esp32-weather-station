// Browser: bindet den unveränderten Zeichencode der Firmware an JavaScript an (web/mock-api.js).
// Gebaut von tools/build_web.sh.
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

// Einstellungen aus derselben Tabelle wie in der Firmware. what: 0 kleinster, 1 größter Wert, 2 Standard
EXPORT(params) int params_() { return PARAM_COUNT; }
EXPORT(key) const char* key_(int i) { return PARAMS[i].key; }
EXPORT(limit) int limit_(int i, int what) { return what == 0 ? PARAMS[i].min : what == 1 ? PARAMS[i].max : PARAMS[i].def; }
EXPORT(set) void set_(int i, int v) { settings.set(i, v); }
EXPORT(nextView) int nextView_(int v) { return settings.nextView(v); }
EXPORT(hasView) int hasView_(int v) { return settings.hasView(v); }

EXPORT(place) char* place_() { return place; }           // hierhin schreibt JavaScript den Ortsnamen
EXPORT(scene) void scene_(int s, int night) {
  sampleWeather(weather, Scene(s), night);
  weather.sample = false;                                 // die Demo-Seite kennzeichnet die Werte selbst
  memcpy(weather.place, place, sizeof place);
  now_ = sampleTime(night);
}
// Zeichnet und packt ein Bild wie /api/screen, Rückgabe: Anzahl Bytes ab data()
EXPORT(data) const uint8_t* data_() { return packed; }
EXPORT(draw) int draw_(int view, double ms) {
  Canvas c(frame);
  render(c, View(view), weather, settings.options(weather, now_), now_, uint32_t(ms));
  return int(rleEncode(frame, Canvas::W * Canvas::H, packed));
}
EXPORT(info) int info_() {                                // Ersteinrichtung
  Canvas c(frame);
  NetInfo n;
  n.ap = true;
  strcpy(n.apName, "Weather-Station");
  renderInfo(c, settings.options(weather, now_), n);
  return int(rleEncode(frame, Canvas::W * Canvas::H, packed));
}
