// Die Ansichten. Zeichnen ein vollständiges Bild (320x170) aus den Wetterdaten.
#pragma once
#include "canvas.h"
#include "format.h"
#include "radar.h"
#include "weather.h"

// Die Nummern sind im Gerät gespeichert und bleiben fest. Geblättert wird in der Reihenfolge VIEW_ORDER
enum class View : uint8_t { Now, Hours, Days, Sky, Radar, Count };
static constexpr View VIEW_ORDER[] = {View::Now, View::Hours, View::Radar, View::Days, View::Sky};
static_assert(sizeof VIEW_ORDER / sizeof *VIEW_ORDER == size_t(View::Count), "jede Ansicht genau einmal");

// Was die Radaransicht zeigt: Daten oder, solange data leer ist, den Grund dafür
struct RadarInfo {
  const Radar* data = nullptr;
  bool         covered = true;       // liegt der Ort im Radarbereich?
  const char*  error = "";           // leer: wird noch geladen
};

// nowUtc: aktuelle Zeit (Sekunden), ms: laufende Zeit für die Animation
void render(Canvas& c, View v, const Weather& w, const Options& o, int64_t nowUtc, uint32_t ms, const RadarInfo& radar = RadarInfo());

// Hinweis, solange es noch keine Wetterdaten gibt
void renderMessage(Canvas& c, const Options& o, const char* title, const char* detail);

// WLAN-Zustand für die Info-Ansicht (Taste BOOT lang, Ersteinrichtung)
struct NetInfo {
  bool known = false;                // mindestens ein Netz gespeichert
  bool online = false, ap = false;
  char ssid[33] = "", ip[16] = "", host[40] = "", apName[33] = "", apPass[64] = "";
};
void renderInfo(Canvas& c, const Options& o, const NetInfo& n);

// Ab diesem Alter steht das Alter der Werte in der Kopfzeile
static constexpr int STALE_MINUTES = 40;
