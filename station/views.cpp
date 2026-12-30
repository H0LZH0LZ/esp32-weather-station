#include "views.h"
#include <stdio.h>
#include <string.h>
#include "config.h"
#include "fonts/fonts.h"
#include "icons.h"
#include "map_data.h"
#include "moon.h"

static constexpr int MARGIN = 10;
static constexpr float PI_F = 3.14159265f;

static const char* tr(const Options& o, const char* de, const char* en) { return o.lang == Lang::De ? de : en; }

// Kopfzeile: Ort, Titel der Ansicht, Kennzeichnung bzw. Alter, Uhrzeit
static void header(Canvas& c, const Theme& t, const Weather& w, const Options& o, int64_t nowUtc, const char* title) {
  char buf[32];
  fmtTime(buf, sizeof buf, nowUtc + w.utcOffset, o);
  int right = Canvas::W - MARGIN - c.text(Canvas::W - MARGIN, 19, FONT_TEXT, buf, t.text, Align::Right) - 10;

  const int64_t age = (nowUtc - w.updated) / 60;
  const bool stale = !w.sample && age >= STALE_MINUTES;
  if (w.sample) snprintf(buf, sizeof buf, "%s", tr(o, "Beispiel", "Sample"));
  else if (stale && age < 120) snprintf(buf, sizeof buf, tr(o, "vor %d min", "%d min ago"), int(age));
  else if (stale && age < 2880) snprintf(buf, sizeof buf, tr(o, "vor %d Std.", "%d h ago"), int(age / 60));
  else if (stale) snprintf(buf, sizeof buf, tr(o, "vor %d Tagen", "%d days ago"), int(age / 1440));
  if (w.sample || stale) {
    const int tw = textWidth(FONT_SMALL, buf);
    if (stale) c.roundRect(right - tw - 12, 5, tw + 12, 17, 4, t.line);   // nur Wichtiges bekommt einen Kasten
    c.text(right - 6, 18, FONT_SMALL, buf, stale ? t.text : t.muted, Align::Right);
    right -= tw + 22;
  }
  const int titleW = title ? textWidth(FONT_TEXT, title) + 8 : 0;
  const int x = MARGIN + c.textFit(MARGIN, 19, FONT_TEXT, w.place, t.text, right - MARGIN - titleW);
  if (title) c.text(x + 8, 19, FONT_TEXT, title, t.muted);
}

// ---------------------------------------------------------------- Jetzt

// Raster: vier gleich breite Kacheln, die Spalten darüber richten sich danach
static constexpr int TILE_W = 72, TILE_GAP = 4, TILE_Y = 119, TILE_H = 44;
static constexpr int COL_TEMP = 92, COL_TABLE = MARGIN + 3 * (TILE_W + TILE_GAP), RIGHT = Canvas::W - MARGIN;   // Tabelle über der vierten Kachel

// Wert mittig, darunter Bezeichnung mit Einheit. angle: Pfeil neben dem Wert, NAN = keiner
static void tile(Canvas& c, const Theme& t, int i, const char* value, const char* label, float angle) {
  const int x = MARGIN + i * (TILE_W + TILE_GAP), mid = x + TILE_W / 2;
  c.roundRect(x, TILE_Y, TILE_W, TILE_H, 5, t.panel);
  const bool arrow = !isnan(angle);
  const int vw = textWidth(FONT_VALUE, value), left = mid - (vw + (arrow ? 16 : 0)) / 2;
  c.text(left, TILE_Y + 23, FONT_VALUE, value, t.text);
  if (arrow) c.arrow(left + vw + 10, TILE_Y + 14.5f, 11, angle, t.muted);
  c.text(mid, TILE_Y + 38, FONT_SMALL, label, t.muted, Align::Center);
}

// Zeile der kleinen Tabelle rechts: Bezeichnung links, Wert rechtsbündig
static void row(Canvas& c, const Theme& t, int y, const char* label, float temp, const Options& o) {
  char a[32];
  fmtTemp(a, sizeof a, temp, o);
  c.text(COL_TABLE, y, FONT_SMALL, label, t.muted);
  c.text(RIGHT, y, FONT_TEXT, a, t.text, Align::Right);
}

static void viewNow(Canvas& c, const Theme& t, const Weather& w, const Options& o, int64_t nowUtc, uint32_t ms) {
  const int today = w.dayAt(nowUtc);
  const Current& n = w.now;
  char a[32], b[32];
  // Symbol, Temperatur mit Wetterlage und Tabelle haben dieselbe Mitte (y = 72)
  drawIcon(c, t, codeInfo(n.code).sky, n.day, MARGIN, 36, 72, ms);

  // Das Gradzeichen der Schrift wäre in dieser Größe zu wuchtig, darum ein eigener Ring
  fmtTemp(a, sizeof a, n.temp, o);
  if (char* degree = strstr(a, "°")) *degree = 0;
  const int digits = COL_TEMP + c.text(COL_TEMP, 87, FONT_HUGE, a, t.text);
  c.disc(digits + 9, 43, 7, t.text);
  c.disc(digits + 9, 43, 4, t.bg);
  const char* sky = skyText(n.code, n.day, o.lang);          // lange Wetterlagen kleiner, damit sie neben der Tabelle Platz haben
  c.text(COL_TEMP, 107, textWidth(FONT_TEXT, sky) <= COL_TABLE - COL_TEMP - 6 ? FONT_TEXT : FONT_SMALL, sky, t.text);

  row(c, t, 55, tr(o, "Gefühlt", "Feels"), n.feels, o);
  row(c, t, 77, "Max", today < 0 ? NAN : w.day[today].max, o);
  row(c, t, 99, "Min", today < 0 ? NAN : w.day[today].min, o);

  fmtNumber(a, sizeof a, windValue(n.wind, o.wind), 0, o.lang);
  snprintf(b, sizeof b, "Wind %s", windUnit(o.wind));
  // Der Pfeil zeigt, wohin der Wind weht
  tile(c, t, 0, a, b, n.windFrom < 0 ? NAN : (n.windFrom + 180) * PI_F / 180);
  fmtNumber(a, sizeof a, n.humidity < 0 ? NAN : n.humidity, 0, o.lang);
  tile(c, t, 1, a, tr(o, "Feuchte %", "Humidity %"), NAN);
  fmtNumber(a, sizeof a, n.pressure, 0, o.lang);
  // Tendenz: unter 1 hPa in 3 Stunden gilt als gleichbleibend
  const float d = n.pressureChange;
  tile(c, t, 2, a, tr(o, "Druck hPa", "Air hPa"), isnan(d) ? NAN : d >= 1 ? PI_F / 4 : d <= -1 ? PI_F * 3 / 4 : PI_F / 2);
  fmtNumber(a, sizeof a, n.rainChance < 0 ? NAN : n.rainChance, 0, o.lang);
  tile(c, t, 3, a, tr(o, "Regen %", "Rain %"), NAN);
}

// ---------------------------------------------------------------- 24 Stunden

namespace chart {
constexpr float X0 = 16, STEP = 12;                          // 24 Schritte bis x = 304
constexpr int TOP = 27, CURVE_TOP = 76, CURVE_BOTTOM = 101, RAIN_TOP = 123, BASE = 149, LABEL = 164;
inline float x(float hour) { return X0 + hour * STEP; }
}

static void viewHours(Canvas& c, const Theme& t, const Weather& w, const Options& o, int64_t nowUtc, uint32_t ms) {
  using namespace chart;
  const int start = w.hourAt(nowUtc);                        // vergangene Stunden älterer Daten auslassen
  const int n = start < 0 ? 0 : w.hours - start < 25 ? w.hours - start : 25;
  const Hour* const hour = w.hour + (start < 0 ? 0 : start);
  char buf[24];
  if (n < 2) {
    c.text(Canvas::W / 2, 95, FONT_TEXT, tr(o, "Keine Vorhersage", "No forecast"), t.muted, Align::Center);
    return;
  }
  const int first = int((((w.firstHour + w.utcOffset) / 3600 + start) % 24 + 24) % 24);

  // Symbole und Uhrzeiten alle vier Stunden. Nacht erkennt man am Mond im Symbol
  for (int i = 0; i < n; i++) {
    const int h = (first + i) % 24;
    if (h % 4) continue;
    fmtHour(buf, sizeof buf, h, o);
    c.text(int(x(i)), LABEL, FONT_SMALL, buf, t.muted, Align::Center);
    drawIcon(c, t, codeInfo(hour[i].code).sky, hour[i].day, x(i) - 12, TOP, 24, ms);
  }

  // Höchster Niederschlag: Lage der Beschriftung vorab, damit die Temperaturen ausweichen können
  int wet = 0;
  float most = 0;
  bool known = false;
  for (int i = 1; i < n; i++) {
    if (!isnan(hour[i].rain)) known = true;
    if (hour[i].rain > most) { most = hour[i].rain; wet = i; }
  }
  const bool dry = most < 0.05f;
  char rainText[24], num[16];
  fmtNumber(num, sizeof num, most, 1, o.lang);
  snprintf(rainText, sizeof rainText, "%s mm", num);
  const int rainW = textWidth(FONT_SMALL, rainText);
  int rainX = int(x(wet - 0.5f)) - rainW / 2;
  if (rainX < MARGIN) rainX = MARGIN;
  if (rainX + rainW > Canvas::W - MARGIN) rainX = Canvas::W - MARGIN - rainW;

  // Temperatur
  int hi = -1, lo = -1;
  for (int i = 0; i < n; i++) {
    if (isnan(hour[i].temp)) continue;
    if (hi < 0 || hour[i].temp > hour[hi].temp) hi = i;
    if (lo < 0 || hour[i].temp < hour[lo].temp) lo = i;
  }
  if (hi >= 0) {
    // Mindestens 6 Grad Spanne, sonst sieht ein gleichmäßiger Tag wild aus
    const float mid = (hour[hi].temp + hour[lo].temp) / 2;
    const float span = fmaxf(6, hour[hi].temp - hour[lo].temp);
    const auto y = [&](float v) { return (CURVE_TOP + CURVE_BOTTOM) / 2.0f - (v - mid) / span * (CURVE_BOTTOM - CURVE_TOP); };
    const auto ok = [&](int i) { return i >= 0 && i < n && !isnan(hour[i].temp); };
    // Steigung wie bei monotoner Interpolation: keine Überschwinger über die echten Werte hinaus
    const auto slope = [&](int i) {
      if (!ok(i - 1) || !ok(i + 1)) return 0.0f;
      const float l = hour[i].temp - hour[i - 1].temp, r = hour[i + 1].temp - hour[i].temp;
      return l * r <= 0 ? 0.0f : 2 * l * r / (l + r);
    };
    for (int i = 0; i + 1 < n; i++) {
      if (!ok(i) || !ok(i + 1)) continue;                    // Lücke in den Daten bleibt eine Lücke
      const float a = hour[i].temp, b = hour[i + 1].temp, ma = slope(i), mb = slope(i + 1);
      for (int k = 0; k < int(STEP); k++) {
        const float u = (k + 0.5f) / STEP, u2 = u * u, u3 = u2 * u;
        const float v = (2 * u3 - 3 * u2 + 1) * a + (u3 - 2 * u2 + u) * ma + (3 * u2 - 2 * u3) * b + (u3 - u2) * mb;
        const float dv = (6 * u2 - 6 * u) * (a - b) + (3 * u2 - 4 * u + 1) * ma + (3 * u2 - 2 * u) * mb;
        const float cy = y(v), dy = dv / span * (CURVE_BOTTOM - CURVE_TOP) / STEP;
        const float half = 1.1f * sqrtf(1 + dy * dy);        // Strichstärke quer zur Kurve
        const int px = int(x(i)) + k;
        for (int j = int(cy); j < RAIN_TOP - 6; j++)         // Fläche läuft nach unten aus
          c.blend(px, j, t.temp, 0.16f * (1 - (j - cy) / (RAIN_TOP - 6 - cy)));
        for (int j = int(cy - half - 1); j <= int(cy + half + 1); j++) {
          const float top = fmaxf(cy - half, j), bottom = fminf(cy + half, j + 1);
          c.blend(px, j, t.temp, bottom - top);
        }
      }
    }
    // Beschriftet werden nur Höchst- und Tiefstwert
    const auto mark = [&](int i, bool above) {
      const float cy = y(hour[i].temp);
      c.disc(x(i), cy, 5.5f, t.bg);
      c.disc(x(i), cy, 3.8f, t.temp);
      fmtTemp(buf, sizeof buf, hour[i].temp, o);
      const int half = textWidth(FONT_TEXT, buf) / 2;
      int tx = int(x(i));
      if (tx < MARGIN + half) tx = MARGIN + half;
      if (tx > Canvas::W - MARGIN - half) tx = Canvas::W - MARGIN - half;
      if (!dry && tx + half + 3 > rainX && tx - half - 3 < rainX + rainW) above = true;
      c.text(tx, int(cy) + (above ? -8 : 19), FONT_TEXT, buf, t.text, Align::Center);
    };
    mark(hi, true);
    if (hour[hi].temp - hour[lo].temp >= 0.5f) mark(lo, false);
  }

  // Niederschlag: Balken i liegt zwischen Stunde i-1 und i, denn dort ist er gefallen
  c.rect(int(X0), BASE, int(STEP) * (n - 1), 1, t.line);
  if (dry) {
    c.text(Canvas::W / 2, BASE - 6, FONT_SMALL,
           !known ? "–" : tr(o, "kein Niederschlag", "no precipitation"), t.muted, Align::Center);
    return;
  }
  const float full = fmaxf(1, most);                         // Nieseln soll nicht wie ein Wolkenbruch aussehen
  for (int i = 1; i < n; i++) {
    if (!(hour[i].rain >= 0.05f)) continue;                  // auch bei fehlendem Wert
    const float h = fmaxf(1.5f, hour[i].rain / full * (BASE - RAIN_TOP)), r = fminf(3, h / 2);
    c.roundRect(x(i - 1) + 2, BASE - h, STEP - 3, h, r, t.rain);
    c.rect(int(x(i - 1)) + 2, BASE - int(h / 2), int(STEP) - 3, int(h / 2), t.rain);   // unten eckig
  }
  const int top = BASE - int(most / full * (BASE - RAIN_TOP));
  c.text(rainX, top - 3, FONT_SMALL, rainText, t.text);
}

// ---------------------------------------------------------------- Tage

static void viewDays(Canvas& c, const Theme& t, const Weather& w, const Options& o, int64_t nowUtc, uint32_t ms) {
  static constexpr int ICON = 62, RAIN = 146, LOW = 188, BAR = 196, BAR_W = 76, ROW = 20, Y = 27;
  static const char* const DE[] = {"Do", "Fr", "Sa", "So", "Mo", "Di", "Mi"};      // 1.1.1970 war ein Donnerstag
  static const char* const EN[] = {"Thu", "Fri", "Sat", "Sun", "Mon", "Tue", "Wed"};
  const int first = w.dayAt(nowUtc);
  if (first < 0) {
    c.text(Canvas::W / 2, 95, FONT_TEXT, tr(o, "Keine Vorhersage", "No forecast"), t.muted, Align::Center);
    return;
  }
  float lo = NAN, hi = NAN;                                  // gemeinsame Skala für alle Balken
  for (int i = first; i < w.days; i++) { lo = fminf(lo, w.day[i].min); hi = fmaxf(hi, w.day[i].max); }
  const float span = fmaxf(1, hi - lo);
  char a[32], num[24];
  for (int i = first; i < w.days; i++) {
    const Day& d = w.day[i];
    const int y = Y + (i - first) * ROW, base = y + 16;
    const int weekday = int((d.start + 12 * 3600 + w.utcOffset) / 86400 % 7);      // Mittag: unabhängig von der Zeitumstellung
    c.text(MARGIN, base, FONT_TEXT, i == first ? tr(o, "Heute", "Today") : (o.lang == Lang::De ? DE : EN)[weekday], t.text);
    drawIcon(c, t, codeInfo(d.code).sky, true, ICON, y + 1, 18, ms);
    // Trocken: "0 mm" in Grau, fehlender Wert: Strich, Regen: hervorgehoben
    const bool wet = d.rain >= 0.05f;
    fmtNumber(num, sizeof num, wet ? d.rain : isnan(d.rain) ? NAN : 0, wet ? 1 : 0, o.lang);
    snprintf(a, sizeof a, isnan(d.rain) ? "%s" : "%s mm", num);
    c.text(RAIN, base, FONT_SMALL, a, wet ? t.text : t.muted, Align::Right);
    fmtTemp(a, sizeof a, d.min, o);
    c.text(LOW, base, FONT_TEXT, a, t.muted, Align::Right);
    fmtTemp(a, sizeof a, d.max, o);
    c.text(RIGHT, base, FONT_TEXT, a, t.text, Align::Right);
    c.roundRect(BAR, y + 8, BAR_W, 5, 2.5f, t.panel);
    if (!isnan(d.min) && !isnan(d.max)) {
      const float x0 = (d.min - lo) / span * BAR_W, x1 = (d.max - lo) / span * BAR_W, len = fmaxf(5, x1 - x0);
      c.roundRect(BAR + fminf(x0, BAR_W - len), y + 8, len, 5, 2.5f, t.temp);
    }
  }
}

// ---------------------------------------------------------------- Sonne und Mond

static void drawMoon(Canvas& c, const Theme& t, float cx, float cy, float r, double angle) {
  // Schattengrenze ist eine halbe Ellipse; zunehmend ist (auf der Nordhalbkugel) die rechte Seite hell
  const float k = float(cos(angle * M_PI / 180));
  const bool waxing = angle < 180;
  c.disc(cx, cy, r, t.line);
  for (int j = int(cy - r); j <= int(cy + r); j++) {
    const float dy = j + 0.5f - cy, half = sqrtf(fmaxf(0, r * r - dy * dy));
    for (int i = int(cx - r - 1); i <= int(cx + r + 1); i++) {
      const float dx = (i + 0.5f - cx) * (waxing ? 1 : -1);
      const float edge = fminf(1, fmaxf(0, r + 0.5f - hypotf(dx, dy)));
      c.blend(i, j, t.moon, fminf(edge, fmaxf(0, fminf(1, dx - k * half + 0.5f))));
    }
  }
}

static void viewSky(Canvas& c, const Theme& t, const Weather& w, const Options& o, int64_t nowUtc) {
  static constexpr float CX = 86, RX = 66, HORIZON = 98, RY = 60;
  const int today = w.dayAt(nowUtc);
  const Day d = today < 0 ? Day() : w.day[today];
  const bool known = d.sunrise > 0 && d.sunset > d.sunrise;
  char a[32];

  // Sonnenbahn, der zurückgelegte Teil in Sonnenfarbe
  const float done = !known ? 0 : fmaxf(0, fminf(1, float(nowUtc - d.sunrise) / float(d.sunset - d.sunrise)));
  const auto px = [&](float f) { return CX - RX * cosf(f * PI_F); };
  const auto py = [&](float f) { return HORIZON - RY * sinf(f * PI_F); };
  static constexpr int PARTS = 40;
  for (int i = 0; i < PARTS; i++) {
    const float f0 = float(i) / PARTS, f1 = float(i + 1) / PARTS;
    c.line(px(f0), py(f0), px(f1), py(f1), 2, t.line);
  }
  for (int i = 0; i < PARTS && done > 0; i++) {
    const float f0 = done * i / PARTS, f1 = done * (i + 1) / PARTS;
    c.line(px(f0), py(f0), px(f1), py(f1), 2, t.sun);
  }
  c.rect(MARGIN, int(HORIZON), int(CX - MARGIN) * 2, 1, t.muted);
  if (done > 0 && done < 1) {
    c.disc(px(done), py(done), 11, t.bg);
    c.disc(px(done), py(done), 8, t.sun);
  }
  if (!known) c.text(int(CX), 80, FONT_SMALL, tr(o, "kein Auf- und Untergang", "no rise or set"), t.muted, Align::Center);

  // Mond
  const double angle = moonAngle(nowUtc);
  drawMoon(c, t, 240, 62, 29, angle);
  c.text(240, 109, FONT_SMALL, moonText(angle, o.lang), t.text, Align::Center);

  const auto clock = [&](int64_t utc) {
    if (!known) { snprintf(a, sizeof a, "–"); return; }
    fmtTime(a, sizeof a, utc + w.utcOffset, o);
    if (char* space = strchr(a, ' ')) *space = 0;            // am/pm steht für Auf- und Untergang fest
  };
  clock(d.sunrise);
  tile(c, t, 0, a, tr(o, "Aufgang", "Sunrise"), NAN);
  clock(d.sunset);
  tile(c, t, 1, a, tr(o, "Untergang", "Sunset"), NAN);
  const int len = int(d.sunset - d.sunrise) / 60;
  if (known) snprintf(a, sizeof a, "%d:%02d", len / 60, len % 60); else snprintf(a, sizeof a, "–");
  tile(c, t, 2, a, tr(o, "Tageslänge", "Daylight"), NAN);
  snprintf(a, sizeof a, "%.0f", moonIllumination(angle) * 100);
  tile(c, t, 3, a, tr(o, "Mond %", "Moon %"), NAN);
}

void renderMessage(Canvas& c, const Options& o, const char* title, const char* detail) {
  const Theme& t = theme(o.light);
  c.clear(t.bg);
  c.text(Canvas::W / 2, 82, FONT_TEXT, title, t.text, Align::Center);
  c.textFit(textWidth(FONT_SMALL, detail) > RIGHT - MARGIN ? MARGIN : (Canvas::W - textWidth(FONT_SMALL, detail)) / 2,
            104, FONT_SMALL, detail, t.muted, RIGHT - MARGIN);
}

// ---------------------------------------------------------------- Regenradar

static void drawMap(Canvas& c, const Theme& t, const Radar& r, int top) {
  const int dx = -r.left, dy = top - r.top, bottom = top + Radar::H;
  for (const MapLine& l : MAP_LINES) {
    if (l.x1 + dx < 0 || l.x0 + dx >= Canvas::W || l.y1 + dy < top || l.y0 + dy >= bottom) continue;
    for (int i = l.first; i + 1 < l.first + l.count; i++) {
      const float x0 = MAP_POINTS[i][0] + dx + 0.5f, y0 = MAP_POINTS[i][1] + dy + 0.5f;
      const float x1 = MAP_POINTS[i + 1][0] + dx + 0.5f, y1 = MAP_POINTS[i + 1][1] + dy + 0.5f;
      if (fmaxf(x0, x1) < 0 || fminf(x0, x1) >= Canvas::W || fmaxf(y0, y1) < top || fminf(y0, y1) >= bottom) continue;
      c.line(x0, y0, x1, y1, 1, l.border ? t.border : t.land, l.border ? 0.9f : 0.8f);
    }
  }
}

// Die größten Städte, die ohne Überlappung Platz haben, höchstens sechs
static void drawCities(Canvas& c, const Theme& t, const Radar& r, const Options& o, int top) {
  struct Rect { int x, y, w, h; } used[8] = {{Radar::W / 2 - 12, top + Radar::H / 2 - 12, 24, 24}};   // Mitte frei lassen
  int n = 1;
  for (const MapCity& m : MAP_CITIES) {
    if (n == 7) return;
    const int x = m.x - r.left, y = m.y - r.top + top;
    const char* name = o.lang == Lang::De ? m.de : m.en;
    const int tw = textWidth(FONT_SMALL, name);
    const Rect box = {x - tw / 2 - 2, y - 17, tw + 4, 21};   // Name über dem Punkt
    if (box.x < 4 || box.x + box.w > Canvas::W - 4 || box.y < top + 1 || y > top + Radar::H - 4) continue;
    bool free = true;
    for (int i = 0; i < n; i++)
      free &= box.x >= used[i].x + used[i].w || used[i].x >= box.x + box.w || box.y >= used[i].y + used[i].h || used[i].y >= box.y + box.h;
    if (!free) continue;
    used[n++] = box;
    c.disc(x + 0.5f, y + 0.5f, 2.6f, t.bg);
    c.disc(x + 0.5f, y + 0.5f, 1.6f, t.text);
    // Rand in Hintergrundfarbe, damit der Name auch über starkem Regen lesbar bleibt
    TextLog* const log = c.log;
    c.log = nullptr;
    for (int j = -1; j <= 1; j++) for (int i = -1; i <= 1; i++) if (i || j) c.text(x + i, y - 5 + j, FONT_SMALL, name, t.bg, Align::Center);
    c.log = log;
    c.text(x, y - 5, FONT_SMALL, name, t.text, Align::Center);
  }
}

// "Regen ab 14:50", "Regen bis 15:20" … für den Ort in der Mitte
static void rainOutlook(char* out, size_t n, const Radar& r, int now, const Weather& w, const Options& o) {
  char clock[16];
  const bool wet = r.here(now) > 0;
  int change = -1;
  for (int i = now + 1; i < r.frames && change < 0; i++) if ((r.here(i) > 0) != wet) change = i;
  if (change >= 0) fmtTime(clock, sizeof clock, r.time[change] + w.utcOffset, o);
  if (change >= 0) snprintf(out, n, wet ? tr(o, "Regen bis %s", "Rain until %s") : tr(o, "Regen ab %s", "Rain from %s"), clock);
  else snprintf(out, n, "%s", wet ? tr(o, "Regen hält an", "Rain continues") : tr(o, "Kein Regen in Sicht", "No rain in sight"));
}

static void viewRadar(Canvas& c, const Theme& t, const Weather& w, const Options& o, int64_t nowUtc, uint32_t ms, const RadarInfo& info) {
  static constexpr int TOP = 25, BASE = 163, BAR_X = 62, BAR_W = 100, STEP_MS = 300, HOLD_MS = 1500;
  const Radar* r = info.data;
  const int now = r ? r->nowFrame(nowUtc) : -1;
  if (now < 0) {
    const char* text = !info.covered ? tr(o, "Kein Radar für diesen Ort", "No radar for this place")
                     : *info.error ? tr(o, "Radar nicht erreichbar", "Radar unavailable") : tr(o, "Lade Radar …", "Loading radar …");
    const char* detail = !info.covered ? tr(o, "nur Deutschland und Umgebung", "Germany and surroundings only") : info.error;
    c.text(Canvas::W / 2, 88, FONT_TEXT, text, t.text, Align::Center);
    const int dw = textWidth(FONT_SMALL, detail), room = RIGHT - MARGIN;
    if (*detail) c.textFit(dw > room ? MARGIN : (Canvas::W - dw) / 2, 110, FONT_SMALL, detail, t.muted, room);
    return;
  }
  const int phase = int(ms % uint32_t(r->frames * STEP_MS + HOLD_MS)) / STEP_MS;
  const int f = phase < r->frames ? phase : r->frames - 1;

  const uint8_t* level = r->level[f];
  for (int y = 0; y < Radar::H; y++)
    for (int x = 0; x < Radar::W; x++)
      if (const int v = *level++) c.blend(x, y + TOP, t.rainLevel[v - 1], 1);
  drawMap(c, t, *r, TOP);
  c.rect(0, 0, Canvas::W, TOP, t.bg);                        // überstehende Linien abdecken
  c.rect(0, TOP + Radar::H, Canvas::W, Canvas::H - TOP - Radar::H, t.bg);
  const float cx = Radar::W / 2 + 0.5f, cy = TOP + Radar::H / 2 + 0.5f;
  c.disc(cx, cy, 7, t.bg);
  c.disc(cx, cy, 5.4f, t.temp);
  c.disc(cx, cy, 2, t.bg);
  drawCities(c, t, *r, o, TOP);

  // Zeitleiste: links Vergangenheit, rechts vom Strich Vorhersage
  char buf[40];
  fmtTime(buf, sizeof buf, r->time[f] + w.utcOffset, o);
  if (char* space = strchr(buf, ' ')) *space = 0;
  c.text(MARGIN, BASE, FONT_TEXT, buf, f > now ? t.temp : t.text);
  const float part = float(BAR_W) / fmaxf(1, r->frames - 1), at = BAR_X + f * part, line = BAR_X + now * part;
  c.roundRect(BAR_X, BASE - 7, BAR_W, 4, 2, t.line);
  c.roundRect(BAR_X, BASE - 7, fmaxf(4, fminf(at, line) - BAR_X), 4, 2, t.muted);
  if (at > line) c.roundRect(line, BASE - 7, at - line, 4, 0, t.temp);
  c.rect(int(line), BASE - 11, 2, 12, t.text);
  c.disc(at, BASE - 5, 4, f > now ? t.temp : t.text);
  rainOutlook(buf, sizeof buf, *r, now, w, o);
  c.text(RIGHT, BASE, FONT_SMALL, buf, t.text, Align::Right);
}

void render(Canvas& c, View v, const Weather& w, const Options& o, int64_t nowUtc, uint32_t ms, const RadarInfo& radar) {
  const Theme& t = theme(o.light);
  c.clear(t.bg);
  switch (v) {
    case View::Hours:
      header(c, t, w, o, nowUtc, tr(o, "24 Stunden", "24 hours"));
      viewHours(c, t, w, o, nowUtc, ms);
      break;
    case View::Days:
      header(c, t, w, o, nowUtc, tr(o, "7 Tage", "7 days"));
      viewDays(c, t, w, o, nowUtc, ms);
      break;
    case View::Sky:
      header(c, t, w, o, nowUtc, nullptr);                    // erklärt sich selbst, der Ortsname braucht den Platz
      viewSky(c, t, w, o, nowUtc);
      break;
    case View::Radar:
      viewRadar(c, t, w, o, nowUtc, ms, radar);
      header(c, t, w, o, nowUtc, "Radar");
      break;
    default:
      header(c, t, w, o, nowUtc, nullptr);
      viewNow(c, t, w, o, nowUtc, ms);
      break;
  }
}

void renderInfo(Canvas& c, const Options& o, const NetInfo& n) {
  static constexpr int VALUE = 100;
  const Theme& t = theme(o.light);
  c.clear(t.bg);
  c.text(RIGHT - textWidth(FONT_SMALL, "v" FIRMWARE_VERSION), 21, FONT_SMALL, "v" FIRMWARE_VERSION, t.muted);
  int y = 21;
  const auto title = [&](const char* s) { c.text(MARGIN, y, FONT_TEXT, s, t.text); y += 20; };
  const auto line = [&](const char* label, const char* value) {
    c.text(MARGIN, y, FONT_SMALL, label, t.muted);
    c.textFit(VALUE, y, FONT_SMALL, value, t.text, RIGHT - VALUE);
    y += 17;
  };
  char a[64];
  if (n.ap) {
    title(n.known ? tr(o, "Setup-WLAN offen", "Setup Wi-Fi open") : tr(o, "WLAN einrichten", "Set up Wi-Fi"));
    line(tr(o, "1. WLAN", "1. Wi-Fi"), n.apName);
    if (*n.apPass) {                                         // muss vollständig lesbar sein, notfalls in zwei Zeilen
      char first[34] = "";
      strncpy(first, n.apPass, 33);
      line(tr(o, "Passwort", "Password"), first);
      if (strlen(n.apPass) > 33) line("", n.apPass + 33);
    }
    line(tr(o, "2. Browser", "2. Browser"), "http://192.168.4.1");
    y += 8;
  }
  if (n.online) {
    title(tr(o, "Heimnetz", "Home network"));
    line(tr(o, "WLAN", "Wi-Fi"), n.ssid);
    snprintf(a, sizeof a, "http://%s.local", n.host);
    line("Browser", a);
    if (y < 165) line("", n.ip);                             // bei sehr langem Passwort kein Platz mehr
  } else if (n.known) {
    c.text(MARGIN, y, FONT_SMALL, tr(o, "Kein gespeichertes WLAN in Reichweite", "No saved Wi-Fi in range"), t.muted);
  }
  if (y < 158) c.text(MARGIN, 163, FONT_SMALL, tr(o, "Wetter: Open-Meteo.com, Radar: DWD (CC BY 4.0)", "Weather: Open-Meteo.com, radar: DWD (CC BY 4.0)"), t.muted);
}
