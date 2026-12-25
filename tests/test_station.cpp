// Prüft Texte, Umrechnung und Layout ohne Hardware.
#include <cstdio>
#include <cstring>
#include <string>
#include "../station/fonts/fonts.h"
#include "../station/icons.h"
#include "../station/sample.h"
#include "../station/utf8.h"
#include "../station/views.h"

static int checks = 0, failed = 0;
static void check(bool ok, const std::string& what) {
  checks++;
  if (!ok) { failed++; printf("FEHLER: %s\n", what.c_str()); }
}
static void same(const char* got, const char* want) { check(!strcmp(got, want), std::string(got) + " statt " + want); }

static uint16_t px[Canvas::W * Canvas::H];

static void layout(const Weather& w, const Options& o, int64_t now, const std::string& what) {
  for (int v = 0; v < int(View::Count); v++) {
    TextLog log;
    Canvas c(px);
    c.log = &log;
    render(c, View(v), w, o, now, 1234);
    const std::string where = what + ", Ansicht " + std::to_string(v) + ", Text ";
    check(log.n > 0 && log.n < 64, where + "Anzahl");
    for (int i = 0; i < log.n; i++) {
      const auto& a = log.box[i];
      check(a.x >= 5 && a.x + a.w <= Canvas::W - 5 && a.top >= 3 && a.top + a.h <= Canvas::H - 4, where + std::to_string(i) + " ragt hinaus");
      for (int k = 0; k < i; k++) {
        const auto& b = log.box[k];
        check(a.x >= b.x + b.w || b.x >= a.x + a.w || a.top >= b.top + b.h || b.top >= a.top + a.h,
              where + std::to_string(k) + " und " + std::to_string(i) + " überlappen");
      }
    }
  }
}

int main() {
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
      w.now.temp = w.now.feels = w.todayMin = -42;
      w.todayMax = -31;
      w.now.wind = 188;
      w.now.humidity = w.now.rainChance = 100;
      w.now.pressure = 1052;
      layout(w, o, w.updated + 47 * 3600, "Kälte");
      w.now.temp = w.now.feels = w.todayMax = 48;
      layout(w, o, w.updated + 600, "Hitze");
      // höchster Regen und tiefste Temperatur an jeder Stelle
      for (int i = 1; i < w.hours; i++)
        for (int k = 0; k < w.hours; k++) {
          for (int j = 0; j < w.hours; j++) { w.hour[j].rain = j == i ? 38.4f : 0.2f; w.hour[j].temp = j == k ? -12 : 38 - j * 0.01f; }
          layout(w, o, w.updated, "Regen " + std::to_string(i) + ", Tiefstwert " + std::to_string(k));
        }
    }
  layout(Weather(), de, 0, "ohne Daten");
  sampleWeather(w, Scene::Rain, false);
  for (int i = 5; i < 9; i++) w.hour[i].temp = NAN;
  layout(w, de, SAMPLE_NOW, "Lücke");
  w.hours = 7;
  layout(w, de, SAMPLE_NOW, "kurze Vorhersage");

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
