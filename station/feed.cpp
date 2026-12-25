#include "feed.h"
#include <Arduino.h>
#include <HTTPClient.h>
#include <WiFiClientSecure.h>
#include "certs.h"
#include "config.h"
#include "log.h"
#include "net.h"
#include "openmeteo.h"
#include "state.h"

namespace feed {
namespace {
struct Slot {
  bool     used = false;
  Place    place;
  Weather  weather;
  State    state = State::Waiting;
  char     error[96] = "";
  uint32_t due = 0;                        // millis() des nächsten Abrufs
  int      failures = 0;
};
SemaphoreHandle_t mutex;                   // schützt slots; der Abruf selbst läuft ohne Sperre
Slot            (*slots)[Places::MAX];     // rund 11 KB, so große Blöcke legt malloc ins PSRAM
volatile bool     reload = false;

struct Lock {
  Lock() { xSemaphoreTake(mutex, portMAX_DELAY); }
  ~Lock() { xSemaphoreGive(mutex); }
};

int find(const Place& p) {
  for (int i = 0; i < Places::MAX; i++) if ((*slots)[i].used && (*slots)[i].place.at(p.lat, p.lon)) return i;
  return -1;
}

// Speicherplätze an die Liste der Orte angleichen
void sync(const Places& places) {
  Lock l;
  for (Slot& s : *slots) {
    bool wanted = false;
    for (int i = 0; i < places.count; i++) wanted |= s.used && places.list[i].at(s.place.lat, s.place.lon);
    if (s.used && !wanted) s = Slot();
    if (reload) { s.due = millis(); s.failures = 0; }
  }
  reload = false;
  for (int i = 0; i < places.count; i++) {
    if (find(places.list[i]) >= 0) continue;
    for (Slot& s : *slots) if (!s.used) { s.used = true; s.place = places.list[i]; s.due = millis(); break; }
  }
}

bool fetch(const Place& place, Weather& w, char* error, size_t size) {
  char url[720];
  openmeteo::buildUrl(url, sizeof url, place.lat, place.lon);
  WiFiClientSecure tls;
  tls.setCACert(ROOT_CA);
  HTTPClient http;
  http.setConnectTimeout(10000);
  http.setTimeout(10000);
  if (!http.begin(tls, url)) { strlcpy(error, "Adresse ungültig", size); return false; }
  const int status = http.GET();
  if (status <= 0) {
    char detail[64] = "";
    tls.lastError(detail, sizeof detail);
    snprintf(error, size, "%s %s", HTTPClient::errorToString(status).c_str(), detail);
    http.end();
    return false;
  }
  const String body = http.getString();
  http.end();
  strlcpy(w.place, place.name, sizeof w.place);
  if (openmeteo::parse(body.c_str(), body.length(), time(nullptr), w, error, size)) return true;
  if (status != 200) {                     // auch Fehlerantworten (400, 429) enthalten JSON mit einer Begründung
    const String reason = error;
    snprintf(error, size, "HTTP %d: %s", status, reason.c_str());
  }
  return false;
}

void run(void*) {
  static Weather w;                        // zu groß für den Stack
  for (;; delay(200)) {
    const Places places = state::get().places;
    sync(places);
    if (!net::online()) continue;
    const bool clock = time(nullptr) > 1700000000;   // ohne Uhrzeit lässt sich die Vorhersage nicht einordnen
    int next = -1;
    Place place;
    {
      Lock l;
      // Der angezeigte Ort zuerst
      const int shown = places.count ? find(places.list[places.current]) : -1;
      for (int k = 0; k <= Places::MAX && next < 0; k++) {
        const int i = k ? k - 1 : shown;
        if (i < 0 || !(*slots)[i].used) continue;
        if (!clock) { (*slots)[i].state = State::Clock; continue; }
        if (int32_t(millis() - (*slots)[i].due) >= 0) next = i;
      }
      if (next < 0) continue;
      place = (*slots)[next].place;
      if (!(*slots)[next].weather.updated) (*slots)[next].state = State::Loading;
    }
    char error[96] = "";
    const bool ok = fetch(place, w, error, sizeof error);
    if (ok) logbuf::add("Wetter geladen: %s", place.name);
    else logbuf::add("Wetter für %s: %s", place.name, error);
    Lock l;
    Slot& s = (*slots)[next];                 // nur dieser Task belegt Speicherplätze um
    if (ok) s.weather = w;
    s.state = ok ? State::Ready : State::Error;
    strlcpy(s.error, error, sizeof s.error);
    s.due = millis() + (ok ? FETCH_MS : min(FETCH_MS, RETRY_MS << min(s.failures, 5)));   // 30 s, 1, 2, 4, 8, dann 15 min
    s.failures = ok ? 0 : s.failures + 1;
  }
}
}  // namespace

void begin() {
  mutex = xSemaphoreCreateMutex();
  slots = reinterpret_cast<Slot(*)[Places::MAX]>(new Slot[Places::MAX]);
  configTime(0, 0, "pool.ntp.org", "time.google.com");   // nur UTC, die Zeitzone kommt mit dem Wetter
  xTaskCreatePinnedToCore(run, "wetter", 14336, nullptr, 1, nullptr, 0);
}

State get(const Place& p, Weather& out, char* error, size_t size) {
  Lock l;
  const int i = find(p);
  if (error && size) strlcpy(error, i < 0 ? "" : (*slots)[i].error, size);
  out = i < 0 ? Weather() : (*slots)[i].weather;
  return i < 0 ? State::Waiting : (*slots)[i].state;
}

void refresh() { reload = true; }
}  // namespace feed
