// Einstellungen und gespeicherte Orte samt ihrer Regeln, ohne Hardware (Speichern: state.*).
#pragma once
#include <string.h>
#include "format.h"
#include "views.h"

enum Param : uint8_t {
  P_LANG, P_FAHRENHEIT, P_WIND, P_H12, P_THEME, P_BRIGHT, P_NIGHT, P_NIGHT_FROM, P_NIGHT_TO, P_NIGHT_BRIGHT,
  P_VIEWS, P_AUTO, P_FLIP, PARAM_COUNT
};
struct ParamInfo { const char* key; int16_t min, max, def; };
static constexpr ParamInfo PARAMS[PARAM_COUNT] = {
  {"lang",   0, 1, 0},      // 0 Deutsch, 1 Englisch
  {"fahr",   0, 1, 0},      // °F
  {"wind",   0, 2, 0},      // km/h, m/s, mph
  {"h12",    0, 1, 0},
  {"theme",  0, 2, 0},      // dunkel, hell, nach Sonnenstand
  {"bright", 5, 100, 100},  // Prozent
  {"night",  0, 1, 1},      // nachts dunkler
  {"nfrom",  0, 23, 22},    // Stunde, Ortszeit
  {"nto",    0, 23, 6},
  {"nbright", 0, 100, 15},  // 0 = Display aus
  {"views",  1, (1 << int(View::Count)) - 1, (1 << int(View::Count)) - 1},   // ein Bit je Ansicht
  {"auto",   0, 120, 0},    // Sekunden bis zur nächsten Ansicht, 0 = aus
  {"flip",   0, 1, 0},      // um 180 Grad gedreht
};

struct Settings {
  int16_t v[PARAM_COUNT];
  Settings() { for (int i = 0; i < PARAM_COUNT; i++) v[i] = PARAMS[i].def; }
  int  operator[](Param p) const { return v[p]; }
  void set(int p, long value) {
    v[p] = int16_t(value < PARAMS[p].min ? PARAMS[p].min : value > PARAMS[p].max ? PARAMS[p].max : value);
  }
  bool hasView(int view) const { return v[P_VIEWS] >> view & 1; }
  // radar: false überspringt die Radaransicht (Ort außerhalb), außer es ist die einzige gewählte
  int  nextView(int view, bool radar = true) const {
    int at = 0;
    while (at < int(View::Count) - 1 && int(VIEW_ORDER[at]) != view) at++;
    for (int i = 1; i <= int(View::Count); i++) {
      const int n = int(VIEW_ORDER[(at + i) % int(View::Count)]);
      if (hasView(n) && (radar || n != int(View::Radar))) return n;
    }
    return hasView(view) ? view : int(View::Radar);
  }
  bool nightAt(int hour) const {
    const int a = v[P_NIGHT_FROM], b = v[P_NIGHT_TO];
    return v[P_NIGHT] && (a <= b ? hour >= a && hour < b : hour >= a || hour < b);
  }
  Options options(const Weather& w, int64_t utc) const {
    Options o;
    o.lang = Lang(v[P_LANG]);
    o.fahrenheit = v[P_FAHRENHEIT];
    o.wind = WindUnit(v[P_WIND]);
    o.h12 = v[P_H12];
    o.light = v[P_THEME] == 1;
    if (v[P_THEME] == 2) {
      const int d = w.dayAt(utc);
      const bool known = d >= 0 && w.day[d].sunset > w.day[d].sunrise && w.day[d].sunrise > 0;
      o.light = known ? utc >= w.day[d].sunrise && utc < w.day[d].sunset : w.updated && w.now.day;
    }
    return o;
  }
};

struct Place {
  char  name[48] = "";
  float lat = 0, lon = 0;
  bool  at(float a, float b) const { return fabsf(lat - a) < 0.005f && fabsf(lon - b) < 0.005f; }
};

struct Places {
  static constexpr int MAX = 8;
  Place list[MAX];
  int   count = 0, current = 0;

  // false = Liste voll oder Angaben ungültig. Ein schon gespeicherter Ort wird nur ausgewählt
  bool add(const char* name, float lat, float lon) {
    if (!*name || !(fabsf(lat) <= 90) || !(fabsf(lon) <= 180)) return false;
    for (int i = 0; i < count; i++)
      if (list[i].at(lat, lon)) { current = i; return true; }
    if (count == MAX) return false;
    Place& p = list[count];
    size_t n = strlen(name);
    if (n >= sizeof p.name) for (n = sizeof p.name - 1; n && (uint8_t(name[n]) & 0xC0) == 0x80; n--) {}   // kein halbes Zeichen
    memcpy(p.name, name, n);
    p.name[n] = 0;
    p.lat = lat;
    p.lon = lon;
    current = count++;
    return true;
  }
  bool remove(int i) {
    if (i < 0 || i >= count) return false;
    for (int j = i; j + 1 < count; j++) list[j] = list[j + 1];
    list[--count] = Place();
    if (current > i || current >= count) current = current > 0 ? current - 1 : 0;
    return true;
  }
  void next() { if (count) current = (current + 1) % count; }
};
