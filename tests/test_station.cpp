// Prüft Texte, Umrechnung und Layout ohne Hardware.
#include <cstdio>
#include <cstring>
#include <ctime>
#include <fstream>
#include <iterator>
#include <string>
#include "../station/fonts/fonts.h"
#include "../station/icons.h"
#include "../station/moon.h"
#include "../station/openmeteo.h"
#include "../station/rle.h"
#include "../station/sample.h"
#include "../station/settings.h"
#include "../station/utf8.h"
#include "../station/views.h"

static int checks = 0, failed = 0;
static void check(bool ok, const std::string& what) {
  checks++;
  if (!ok) { failed++; printf("FEHLER: %s\n", what.c_str()); }
}
static void same(const char* got, const char* want) { check(!strcmp(got, want), std::string(got) + " statt " + want); }

static uint16_t px[Canvas::W * Canvas::H];

static void checkBoxes(const TextLog& log, const std::string& where) {
  for (int i = 0; i < log.n; i++) {
    const auto& a = log.box[i];
    if (!a.w) continue;
    check(a.x >= 5 && a.x + a.w <= Canvas::W - 5 && a.top >= 3 && a.top + a.h <= Canvas::H - 4, where + " Text " + std::to_string(i) + " ragt hinaus");
    for (int k = 0; k < i; k++) {
      const auto& b = log.box[k];
      check(!b.w || a.x >= b.x + b.w || b.x >= a.x + a.w || a.top >= b.top + b.h || b.top >= a.top + a.h,
            where + " Text " + std::to_string(k) + " und " + std::to_string(i) + " überlappen");
    }
  }
}

static void layout(const Weather& w, const Options& o, int64_t now, const std::string& what, int only = -1) {
  for (int v = 0; v < int(View::Count); v++) {
    if (only >= 0 && v != only) continue;
    TextLog log;
    Canvas c(px);
    c.log = &log;
    render(c, View(v), w, o, now, 1234);
    const std::string where = what + ", Ansicht " + std::to_string(v);
    check(log.n > 0 && log.n < 64, where + " Anzahl");
    checkBoxes(log, where);
  }
}

static bool parse(const std::string& json, int64_t now, Weather& w, std::string* why = nullptr) {
  char error[96] = "";
  const bool ok = openmeteo::parse(json.data(), json.size(), now, w, error, sizeof error);
  if (why) *why = error;
  return ok;
}

static std::string swap(std::string s, const std::string& from, const std::string& to) {
  const size_t i = s.find(from);
  check(i != std::string::npos, "Testdaten enthalten " + from);
  return i == std::string::npos ? s : s.replace(i, from.size(), to);
}

static void testOpenMeteo(const std::string& json, const Options& o) {
  const int64_t now = SAMPLE_NOW;
  Weather w;
  std::string why;
  strcpy(w.place, "München");
  check(parse(json, now, w, &why), "Antwort lesen: " + why);
  same(w.place, "München");
  check(w.utcOffset == 7200 && w.updated == now && !w.sample, "Kopfdaten");
  check(fabsf(w.now.temp - 21.4f) < 0.01f && fabsf(w.now.feels - 20.9f) < 0.01f, "Temperatur");
  check(w.now.humidity == 48 && w.now.windFrom == 247 && w.now.code == 2 && w.now.day, "aktuelle Werte");
  check(fabsf(w.now.pressureChange + 1.8f) < 0.05f, "Tendenz über 3 Stunden");
  check(w.now.rainChance == 12, "Regenwahrscheinlichkeit der laufenden Stunde");
  check(w.firstHour == now - now % 3600 && w.hours == Weather::HOURS, "Stunden");
  check(fabsf(w.hour[7].rain - 1.2f) < 0.01f && w.hour[7].code == 80 && w.hour[6].rain == 0, "Regen in der richtigen Stunde");
  check(w.days == 7 && w.dayAt(now) == 0 && w.dayAt(now + 86400) == 1 && w.dayAt(now + 8 * 86400) == -1, "Tage");
  check(fabsf(w.day[3].rain - 6.4f) < 0.01f && w.day[4].code == 95 && w.day[0].max == 22, "Tageswerte");
  char b[16];
  fmtTime(b, sizeof b, w.day[0].sunrise + w.utcOffset, o); same(b, "05:14");
  fmtTime(b, sizeof b, w.day[0].sunset + w.utcOffset, o);  same(b, "21:13");
  // Störung: Die Ansichten bleiben mit immer älteren Daten benutzbar
  for (int h = 0; h < 24 * 9; h++) layout(w, o, now + h * 3600, "vor " + std::to_string(h) + " Stunden geladen");

  // Fehlende Werte
  Weather gap;
  check(parse(swap(json, "\"relative_humidity_2m\": 48", "\"relative_humidity_2m\": null"), now, gap) && gap.now.humidity == -1, "null");
  check(parse(swap(json, "\"weather_code\": 2,", "\"weather_code\": null,"), now, gap) && gap.now.code == 255, "null als Wettercode");
  check(parse(swap(json, "\"sunrise\"", "\"x\""), now, gap) && gap.day[0].sunrise == 0, "ohne Sonnenaufgang");
  layout(gap, o, now, "ohne Sonnenaufgang");
  check(parse(swap(json, "\"precipitation\"", "\"x\""), now, gap) && isnan(gap.hour[3].rain), "ohne Niederschlag");
  layout(gap, o, now, "ohne Niederschlag");

  // Unbrauchbare Antworten lassen die alten Daten stehen
  const Weather before = w;
  const auto refused = [&](const std::string& s, int64_t t, const char* expected) {
    std::string reason;
    check(!parse(s, t, w, &reason), std::string("muss abgelehnt werden: ") + expected);
    check(reason.find(expected) != std::string::npos, "Grund: " + reason + " statt " + expected);
    check(w.updated == before.updated && w.now.temp == before.now.temp, "alte Daten erhalten");
  };
  refused("{\"error\":true,\"reason\":\"Daily API request limit exceeded. Please try again tomorrow.\"}", now, "Daily API request limit");
  refused(json.substr(0, json.size() / 2), now, "JSON");
  refused("", now, "JSON");
  refused("<html>", now, "JSON");
  refused("{}", now, "unvollständig");
  refused(json, now - 40 * 3600, "Uhrzeit");
  refused(json, now + 400 * 3600, "Uhrzeit");

  char url[720];
  openmeteo::buildUrl(url, sizeof url, 48.137f, -11.575f);
  check(strstr(url, "latitude=48.1370&longitude=-11.5750&") && strlen(url) < sizeof url - 20, "Adresse");
}

static void testMoon() {
  // Bekannte Zeitpunkte (UTC), Toleranz 1 Grad, das sind rund zwei Stunden
  struct { int64_t utc; double angle; } known[] = {
    {947182440, 0},      // 06.01.2000 18:14 Neumond
    {1711350000, 180},   // 25.03.2024 07:00 Vollmond
    {1712600460, 0},     // 08.04.2024 18:21 Neumond (Sonnenfinsternis)
    {1772537880, 180},   // 03.03.2026 11:38 Vollmond (Mondfinsternis)
    {1786556220, 0},     // 12.08.2026 17:37 Neumond (Sonnenfinsternis)
  };
  for (auto& k : known) {
    const double diff = fabs(remainder(moonAngle(k.utc) - k.angle, 360));
    check(diff < 1, "Mondphase " + std::to_string(k.utc) + ": " + std::to_string(diff) + " Grad daneben");
  }
  same(moonText(359, Lang::De), "Neumond");
  same(moonText(45, Lang::De), "Zunehmende Sichel");
  same(moonText(180, Lang::En), "Full moon");
  same(moonText(300, Lang::De), "Abnehmende Sichel");
}

static void testSettings() {
  Settings s;
  for (const ParamInfo& p : PARAMS) check(p.min <= p.def && p.def <= p.max && strlen(p.key) <= 15, std::string("Grenzen von ") + p.key);
  s.set(P_BRIGHT, 999);
  check(s[P_BRIGHT] == 100, "obere Grenze");
  s.set(P_BRIGHT, -5);
  check(s[P_BRIGHT] == 5, "untere Grenze");
  // Nachtabsenkung über Mitternacht und innerhalb eines Tages
  check(s.nightAt(22) && s.nightAt(0) && s.nightAt(5) && !s.nightAt(6) && !s.nightAt(21), "22 bis 6 Uhr");
  s.set(P_NIGHT_FROM, 1);
  check(s.nightAt(1) && s.nightAt(5) && !s.nightAt(0) && !s.nightAt(6), "1 bis 6 Uhr");
  s.set(P_NIGHT_FROM, 6);
  check(!s.nightAt(6) && !s.nightAt(0), "gleiche Stunde: nie");
  s.set(P_NIGHT_FROM, 22);
  s.set(P_NIGHT, 0);
  check(!s.nightAt(23), "abgeschaltet");
  // Ansichten
  check(s.nextView(3) == 0, "nach der letzten wieder die erste");
  s.set(P_VIEWS, 0b1001);
  check(s.nextView(0) == 3 && s.nextView(3) == 0 && s.nextView(1) == 3, "abgewählte überspringen");
  s.set(P_VIEWS, 0b0100);
  check(s.nextView(2) == 2, "nur eine Ansicht");
  s.set(P_VIEWS, 0);
  check(s[P_VIEWS] > 0, "nie ganz ohne Ansicht");
  // Hell/dunkel nach Sonnenstand
  Weather w;
  s.set(P_THEME, 2);
  check(!s.options(w, 0).light, "ohne Daten dunkel");
  sampleWeather(w, Scene::Sun, false);
  check(s.options(w, SAMPLE_NOW).light && !s.options(w, SAMPLE_NOW + 8 * 3600).light, "Tag hell, Nacht dunkel");
  w.day[0].sunrise = w.day[0].sunset = 0;
  check(s.options(w, SAMPLE_NOW).light, "ohne Sonnenzeiten zählt der letzte Zustand");

  Places p;
  check(!p.add("", 1, 1) && !p.add("x", 91, 0) && !p.add("x", 0, NAN) && p.count == 0, "ungültige Orte");
  for (int i = 0; i < Places::MAX; i++) check(p.add(("Ort " + std::to_string(i)).c_str(), i, i), "Ort speichern");
  check(p.current == 7 && !p.add("zu viel", 50, 50) && p.count == 8, "Liste voll");
  check(p.add("doppelt", 3, 3) && p.current == 3 && p.count == 8, "vorhandener Ort wird nur ausgewählt");
  check(p.remove(1) && p.current == 2 && p.list[2].lat == 3, "Löschen davor verschiebt die Auswahl");
  p.current = 6;
  check(p.remove(6) && p.current == 5 && !p.remove(6) && !p.remove(-1), "letzten löschen");
  p.next();
  check(p.current == 0, "weiter nach dem letzten");
  while (p.count) p.remove(0);
  check(p.current == 0, "leere Liste");
  p.next();
  check(p.add("ääääääääääääääääääääääääääääää", 1, 1) && strlen(p.list[0].name) == 46, "langer Name endet nicht mitten im Zeichen");

  // Live-Bild: packen und wieder auspacken
  static uint8_t packed[Canvas::W * Canvas::H * 3];
  for (int kind = 0; kind < 3; kind++) {
    if (kind < 2) { sampleWeather(w, Scene::Rain, false); Canvas c(px); render(c, View(kind), w, Options(), SAMPLE_NOW, 500); }
    else for (int i = 0; i < Canvas::W * Canvas::H; i++) px[i] = uint16_t(i * 31);
    const size_t n = rleEncode(px, Canvas::W * Canvas::H, packed);
    size_t at = 0;
    bool same = n % 3 == 0 && n <= sizeof packed;
    for (size_t i = 0; same && i < n; i += 3)
      for (int k = 0; k < packed[i]; k++) same = at < size_t(Canvas::W * Canvas::H) && px[at++] == (packed[i + 1] | packed[i + 2] << 8);
    check(same && at == size_t(Canvas::W * Canvas::H), "Live-Bild " + std::to_string(kind));
  }
}

static void testInfo(const Options& o) {
  for (int i = 0; i < 32; i++) {
    NetInfo n;
    n.known = i & 1;
    n.online = i & 2;
    n.ap = i & 4;
    strcpy(n.host, "weather-station");
    strcpy(n.apName, "Weather-Station");
    strcpy(n.ip, "192.168.178.142");
    strcpy(n.ssid, i & 8 ? "WWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWW" : "Heimnetz");
    if (i & 16) strcpy(n.apPass, i & 8 ? "WmWmWmWmWmWmWmWmWmWmWmWmWmWmWmWmWmWmWmWmWmWmWmWmWmWmWmWmWmWmWmW" : "geheim123");
    TextLog log;
    Canvas c(px);
    c.log = &log;
    renderInfo(c, o, n);
    checkBoxes(log, "WLAN-Info " + std::to_string(i));
  }
  for (const char* detail : {"", "Daily API request limit exceeded. Please try again tomorrow. Und noch viel mehr Text dahinter"}) {
    TextLog log;
    Canvas c(px);
    c.log = &log;
    renderMessage(c, o, "Kein Wetter, neuer Versuch folgt", detail);
    checkBoxes(log, "Meldung");
  }
}

// Mit Dateiname: echte Antwort auswerten und ausgeben (tests/live.sh)
static int show(const char* file) {
  std::ifstream in(file);
  const std::string json((std::istreambuf_iterator<char>(in)), {});
  Weather w;
  std::string why;
  if (!parse(json, time(nullptr), w, &why)) { printf("abgelehnt: %s\n", why.c_str()); return 1; }
  printf("jetzt %.1f°, gefühlt %.1f°, %d %%, %.1f hPa (%+.1f), Wind %.1f km/h aus %d°, Regen %d %%, Code %d\n", w.now.temp, w.now.feels,
         w.now.humidity, w.now.pressure, w.now.pressureChange, w.now.wind, w.now.windFrom, w.now.rainChance, w.now.code);
  char a[16], b[16];
  for (int i = 0; i < w.days; i++) {
    fmtTime(a, sizeof a, w.day[i].sunrise + w.utcOffset, Options());
    fmtTime(b, sizeof b, w.day[i].sunset + w.utcOffset, Options());
    printf("Tag %d: %.1f bis %.1f°, %.1f mm, Code %d, Sonne %s bis %s\n", i, w.day[i].min, w.day[i].max, w.day[i].rain, w.day[i].code, a, b);
  }
  layout(w, Options(), w.updated, "echte Daten");
  printf("%d Stunden, %d Fehler\n", w.hours, failed);
  return failed || w.hours != Weather::HOURS || w.days != Weather::DAYS;
}

int main(int argc, char** argv) {
  if (argc > 1) return show(argv[1]);
  char b[48];
  Options de, en;
  en.lang = Lang::En;
  en.fahrenheit = en.h12 = true;
  en.wind = WindUnit::Mph;

  // Zahlen und Zeiten
  fmtNumber(b, sizeof b, -3.25f, 1, Lang::De); same(b, "−3,3");
  fmtNumber(b, sizeof b, 0.5f, 0, Lang::De);   same(b, "1");
  fmtNumber(b, sizeof b, -0.3f, 0, Lang::De);  same(b, "0");
  fmtNumber(b, sizeof b, NAN, 0, Lang::De);    same(b, "–");
  fmtTemp(b, sizeof b, -40, en);               same(b, "−40°");
  fmtTemp(b, sizeof b, 37.8f, en);             same(b, "100°");
  fmtTime(b, sizeof b, 0, en);                 same(b, "12:00 am");
  fmtTime(b, sizeof b, 13 * 3600 + 300, en);   same(b, "1:05 pm");
  fmtTime(b, sizeof b, -60, de);               same(b, "23:59");
  fmtHour(b, sizeof b, 12, en);                same(b, "12p");
  check(fabsf(windValue(36, WindUnit::Ms) - 10) < 0.01f, "m/s");
  check(fabsf(windValue(16.09f, WindUnit::Mph) - 10) < 0.01f, "mph");

  // Wettercodes: alle, die Open-Meteo dokumentiert, haben Texte, und die Schrift kennt jedes Zeichen
  for (int code : {0, 1, 2, 3, 45, 48, 51, 53, 55, 56, 57, 61, 63, 65, 66, 67, 71, 73, 75, 77, 80, 81, 82, 85, 86, 95, 96, 99}) {
    check(codeInfo(code).code == code, "Wettercode " + std::to_string(code));
    for (Lang l : {Lang::De, Lang::En}) {
      const char* s = skyText(code, true, l);
      while (uint32_t cp = nextCodepoint(s)) check(findGlyph(FONT_TEXT, cp), "Zeichen fehlt in Text zu Code " + std::to_string(code));
    }
  }
  check(codeInfo(42).code == 255, "unbekannter Code");
  for (const char* s = "0123456789−–"; uint32_t cp = nextCodepoint(s);)
    check(findGlyph(FONT_HUGE, cp) && findGlyph(FONT_VALUE, cp), "Ziffer fehlt");

  // Layout: alle Beispiele, dazu Grenzfälle
  for (int s = 0; s < int(Scene::Count); s++)
    for (int night = 0; night < 2; night++)
      for (const Options& o : {de, en}) {
        Weather w;
        sampleWeather(w, Scene(s), night);
        layout(w, o, sampleTime(night), "Szene " + std::to_string(s));
      }
  Weather w;
  for (const Options& o : {de, en})
    for (int code : {0, 57, 67, 71, 86, 96}) {
      sampleWeather(w, Scene::Rain, false);
      strcpy(w.place, "Llanfairpwllgwyngyllgogerychwyrndrobwll");
      w.sample = false;
      w.now.code = code;
      w.now.temp = w.now.feels = -42;
      for (Day& d : w.day) { d.min = -42; d.max = -31; d.rain = 138.4f; }
      w.now.wind = 188;
      w.now.humidity = w.now.rainChance = 100;
      w.now.pressure = 1052;
      layout(w, o, w.updated + 40 * 3600, "Kälte");
      w.now.temp = w.now.feels = 48;
      for (Day& d : w.day) d.max = 48;
      layout(w, o, w.updated + 600, "Hitze");
      // höchster Regen und tiefste Temperatur an jeder Stelle
      for (int i = 1; i < 25; i++)
        for (int k = 0; k < 25; k++) {
          for (int j = 0; j < w.hours; j++) { w.hour[j].rain = j == i ? 38.4f : 0.2f; w.hour[j].temp = j == k ? -12 : 38 - j * 0.01f; }
          layout(w, o, w.updated, "Regen " + std::to_string(i) + ", Tiefstwert " + std::to_string(k), int(View::Hours));
        }
    }
  layout(Weather(), de, 0, "ohne Daten");
  sampleWeather(w, Scene::Rain, false);
  for (int i = 5; i < 9; i++) w.hour[i].temp = NAN;
  layout(w, de, SAMPLE_NOW, "Lücke");
  w.hours = 7;
  layout(w, de, SAMPLE_NOW, "kurze Vorhersage");

  std::ifstream in("tests/data/openmeteo-nachgebaut.json");
  testOpenMeteo(std::string((std::istreambuf_iterator<char>(in)), {}), de);
  testMoon();
  testSettings();
  for (const Options& o : {de, en}) testInfo(o);
  // Mond: jede Phase und jeder Ort des Textes passt ins Layout
  sampleWeather(w, Scene::Sun, false);
  for (const Options& o : {de, en})
    for (int d = 0; d < 30; d++) {
      for (Day& x : w.day) x.start += 86400;
      layout(w, o, SAMPLE_NOW + (d + 1) * 86400LL, "Mond", int(View::Sky));
    }

  // Symbole: jedes zeichnet etwas und bleibt in seinem Kasten
  for (int light = 0; light < 2; light++)
    for (int s = 0; s <= int(Sky::Thunder); s++)
      for (int day = 0; day < 2; day++)
        for (uint32_t ms = 0; ms < 12000; ms += 730) {
          Canvas c(px);
          c.clear(theme(light).bg);
          drawIcon(c, theme(light), Sky(s), day, 100, 50, 74, ms);
          int in = 0, out = 0;
          for (int y = 0; y < Canvas::H; y++)
            for (int x = 0; x < Canvas::W; x++)
              if (px[y * Canvas::W + x] != theme(light).bg) (x >= 98 && x < 176 && y >= 48 && y < 125 ? in : out)++;
          check(in > 200 && !out, "Symbol " + std::to_string(s) + ": " + std::to_string(out) + " Pixel außerhalb");
        }

  printf("%d Prüfungen, %d Fehler\n", checks, failed);
  return failed != 0;
}
