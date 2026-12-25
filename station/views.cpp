#include "views.h"
#include <stdio.h>
#include <string.h>
#include "fonts/fonts.h"
#include "icons.h"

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
  if (w.sample) snprintf(buf, sizeof buf, "%s", tr(o, "BEISPIEL", "SAMPLE"));
  else if (stale && age < 120) snprintf(buf, sizeof buf, tr(o, "vor %d min", "%d min ago"), int(age));
  else if (stale && age < 2880) snprintf(buf, sizeof buf, tr(o, "vor %d Std.", "%d h ago"), int(age / 60));
  else if (stale) snprintf(buf, sizeof buf, tr(o, "vor %d Tagen", "%d days ago"), int(age / 1440));
  if (w.sample || stale) {
    const int tw = textWidth(FONT_SMALL, buf);
    c.roundRect(right - tw - 12, 5, tw + 12, 17, 4, t.line);
    c.text(right - 6, 18, FONT_SMALL, buf, t.text, Align::Right);
    right -= tw + 22;
  }
  const int titleW = title ? textWidth(FONT_TEXT, title) + 8 : 0;
  const int x = MARGIN + c.textFit(MARGIN, 19, FONT_TEXT, w.place, t.text, right - MARGIN - titleW);
  if (title) c.text(x + 8, 19, FONT_TEXT, title, t.muted);
}

// ---------------------------------------------------------------- Jetzt

// Kleiner Wert unten. angle: Pfeil neben der Überschrift, NAN = keiner
static void cell(Canvas& c, const Theme& t, int i, const char* label, const char* value, const char* unit, float angle) {
  static constexpr int X[4] = {10, 88, 162, 252};            // Luftdruck braucht am meisten Platz
  const int x = X[i];
  const int lw = c.text(x, 133, FONT_SMALL, label, t.muted);
  if (!isnan(angle)) c.arrow(x + lw + 11, 128.5f, 11, angle, t.text);
  const int vw = c.text(x, 158, FONT_VALUE, value, t.text);
  c.text(x + vw + 3, 158, FONT_SMALL, unit, t.muted);
}

static void viewNow(Canvas& c, const Theme& t, const Weather& w, const Options& o, uint32_t ms) {
  const Current& n = w.now;
  char a[32], b[48];
  drawIcon(c, t, codeInfo(n.code).sky, n.day, 14, 25, 74, ms);

  // Das Gradzeichen der Schrift wäre in dieser Größe zu wuchtig, darum ein eigener Ring
  fmtTemp(a, sizeof a, n.temp, o);
  if (char* degree = strstr(a, "°")) *degree = 0;
  const int digits = 104 + c.text(104, 90, FONT_HUGE, a, t.text), tempEnd = digits + 20;
  c.disc(digits + 9, 40, 8, t.text);
  c.disc(digits + 9, 40, 4.6f, t.bg);

  // rechts: was es heute noch wird
  const int x = 240;
  if (tempEnd < x) {
    fmtTemp(a, sizeof a, w.todayMax, o);
    c.arrow(x + 5, 47, 11, 0, t.muted);
    c.text(x + 16, 56, FONT_VALUE, a, t.text);
    fmtTemp(a, sizeof a, w.todayMin, o);
    c.arrow(x + 5, 76, 11, PI_F, t.muted);
    c.text(x + 16, 85, FONT_VALUE, a, t.text);
  }

  const int tw = c.text(MARGIN + 4, 113, FONT_TEXT, skyText(n.code, n.day, o.lang), t.text);
  fmtTemp(a, sizeof a, n.feels, o);
  snprintf(b, sizeof b, "%s %s", tr(o, "gefühlt", "feels like"), a);
  c.text(MARGIN + 4 + tw + 12, 113, FONT_TEXT, b, t.muted);

  c.rect(MARGIN, 119, Canvas::W - 2 * MARGIN, 1, t.line);

  fmtNumber(a, sizeof a, windValue(n.wind, o.wind), 0, o.lang);
  // Der Pfeil zeigt, wohin der Wind weht
  cell(c, t, 0, "Wind", a, windUnit(o.wind), n.windFrom < 0 ? NAN : (n.windFrom + 180) * PI_F / 180);
  fmtNumber(a, sizeof a, n.humidity < 0 ? NAN : n.humidity, 0, o.lang);
  cell(c, t, 1, tr(o, "Feuchte", "Humidity"), a, "%", NAN);
  fmtNumber(a, sizeof a, n.pressure, 0, o.lang);
  // Tendenz: unter 1 hPa in 3 Stunden gilt als gleichbleibend
  const float d = n.pressureChange;
  cell(c, t, 2, tr(o, "Luftdruck", "Pressure"), a, "hPa", isnan(d) ? NAN : d >= 1 ? PI_F / 4 : d <= -1 ? PI_F * 3 / 4 : PI_F / 2);
  fmtNumber(a, sizeof a, n.rainChance < 0 ? NAN : n.rainChance, 0, o.lang);
  cell(c, t, 3, tr(o, "Regen", "Rain"), a, "%", NAN);
}

// ---------------------------------------------------------------- 24 Stunden

namespace chart {
constexpr float X0 = 16, STEP = 12;                          // 24 Schritte bis x = 304
constexpr int TOP = 25, CURVE_TOP = 73, CURVE_BOTTOM = 101, RAIN_TOP = 123, BASE = 149, LABEL = 164;
inline float x(float hour) { return X0 + hour * STEP; }
}

static void viewHours(Canvas& c, const Theme& t, const Weather& w, const Options& o, uint32_t ms) {
  using namespace chart;
  const int n = w.hours;
  char buf[24];
  if (n < 2) {
    c.text(Canvas::W / 2, 95, FONT_TEXT, tr(o, "Keine Vorhersage", "No forecast"), t.muted, Align::Center);
    return;
  }
  const int first = int((((w.firstHour + w.utcOffset) / 3600) % 24 + 24) % 24);

  // Nachtstunden abgesetzt
  for (int i = 0; i + 1 < n; i++)
    if (!w.hour[i].day) c.rect(int(x(i)), CURVE_TOP - 24, int(STEP), BASE - CURVE_TOP + 24, t.night);

  // Symbole und Uhrzeiten alle drei Stunden
  for (int i = 0; i < n; i++) {
    const int h = (first + i) % 24;
    if (h % 3) continue;
    c.rect(int(x(i)), BASE, 1, 3, t.muted);
    fmtHour(buf, sizeof buf, h, o);
    c.text(int(x(i)), LABEL, FONT_SMALL, buf, t.muted, Align::Center);
    drawIcon(c, t, codeInfo(w.hour[i].code).sky, w.hour[i].day, x(i) - 11, TOP, 21, ms);
  }

  // Höchster Niederschlag: Lage der Beschriftung vorab, damit die Temperaturen ausweichen können
  int wet = 0;
  float most = 0;
  for (int i = 1; i < n; i++)
    if (w.hour[i].rain > most) { most = w.hour[i].rain; wet = i; }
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
    if (isnan(w.hour[i].temp)) continue;
    if (hi < 0 || w.hour[i].temp > w.hour[hi].temp) hi = i;
    if (lo < 0 || w.hour[i].temp < w.hour[lo].temp) lo = i;
  }
  if (hi >= 0) {
    // Mindestens 6 Grad Spanne, sonst sieht ein gleichmäßiger Tag wild aus
    const float mid = (w.hour[hi].temp + w.hour[lo].temp) / 2;
    const float span = fmaxf(6, w.hour[hi].temp - w.hour[lo].temp);
    const auto y = [&](float v) { return (CURVE_TOP + CURVE_BOTTOM) / 2.0f - (v - mid) / span * (CURVE_BOTTOM - CURVE_TOP); };
    const auto ok = [&](int i) { return i >= 0 && i < n && !isnan(w.hour[i].temp); };
    // Steigung wie bei monotoner Interpolation: keine Überschwinger über die echten Werte hinaus
    const auto slope = [&](int i) {
      if (!ok(i - 1) || !ok(i + 1)) return 0.0f;
      const float l = w.hour[i].temp - w.hour[i - 1].temp, r = w.hour[i + 1].temp - w.hour[i].temp;
      return l * r <= 0 ? 0.0f : 2 * l * r / (l + r);
    };
    for (int i = 0; i + 1 < n; i++) {
      if (!ok(i) || !ok(i + 1)) continue;                    // Lücke in den Daten bleibt eine Lücke
      const float a = w.hour[i].temp, b = w.hour[i + 1].temp, ma = slope(i), mb = slope(i + 1);
      for (int k = 0; k < int(STEP); k++) {
        const float u = (k + 0.5f) / STEP, u2 = u * u, u3 = u2 * u;
        const float v = (2 * u3 - 3 * u2 + 1) * a + (u3 - 2 * u2 + u) * ma + (3 * u2 - 2 * u3) * b + (u3 - u2) * mb;
        const float dv = (6 * u2 - 6 * u) * (a - b) + (3 * u2 - 4 * u + 1) * ma + (3 * u2 - 2 * u) * mb;
        const float cy = y(v), dy = dv / span * (CURVE_BOTTOM - CURVE_TOP) / STEP;
        const float half = 1.1f * sqrtf(1 + dy * dy);        // Strichstärke quer zur Kurve
        const int px = int(x(i)) + k;
        for (int j = int(cy); j < RAIN_TOP - 6; j++)         // Fläche läuft nach unten aus
          c.blend(px, j, t.temp, 0.30f * (1 - (j - cy) / (RAIN_TOP - 6 - cy)));
        for (int j = int(cy - half - 1); j <= int(cy + half + 1); j++) {
          const float top = fmaxf(cy - half, j), bottom = fminf(cy + half, j + 1);
          c.blend(px, j, t.temp, bottom - top);
        }
      }
    }
    // Beschriftet werden nur Anfang, Höchst- und Tiefstwert
    const auto mark = [&](int i, bool above) {
      const float cy = y(w.hour[i].temp);
      c.disc(x(i), cy, 5.5f, t.bg);
      c.disc(x(i), cy, 3.8f, t.temp);
      fmtTemp(buf, sizeof buf, w.hour[i].temp, o);
      const int half = textWidth(FONT_TEXT, buf) / 2;
      int tx = int(x(i));
      if (tx < MARGIN + half) tx = MARGIN + half;
      if (tx > Canvas::W - MARGIN - half) tx = Canvas::W - MARGIN - half;
      if (!dry && tx + half + 3 > rainX && tx - half - 3 < rainX + rainW) above = true;
      c.text(tx, int(cy) + (above ? -8 : 19), FONT_TEXT, buf, t.text, Align::Center);
    };
    mark(hi, true);
    if (w.hour[hi].temp - w.hour[lo].temp >= 0.5f) mark(lo, false);
    if (ok(0) && hi >= 3 && lo >= 3) mark(0, w.hour[0].temp > mid);
  }

  // Niederschlag: Balken i liegt zwischen Stunde i-1 und i, denn dort ist er gefallen
  c.rect(int(X0), BASE, int(STEP) * (n - 1), 1, t.line);
  if (dry) {
    c.text(Canvas::W / 2, BASE - 6, FONT_SMALL, tr(o, "kein Niederschlag", "no precipitation"), t.muted, Align::Center);
    return;
  }
  const float full = fmaxf(1, most);                         // Nieseln soll nicht wie ein Wolkenbruch aussehen
  for (int i = 1; i < n; i++) {
    if (w.hour[i].rain < 0.05f) continue;
    const float h = fmaxf(1.5f, w.hour[i].rain / full * (BASE - RAIN_TOP)), r = fminf(3, h / 2);
    c.roundRect(x(i - 1) + 2, BASE - h, STEP - 3, h, r, t.rain);
    c.rect(int(x(i - 1)) + 2, BASE - int(h / 2), int(STEP) - 3, int(h / 2), t.rain);   // unten eckig
  }
  const int top = BASE - int(most / full * (BASE - RAIN_TOP));
  c.text(rainX, top - 3, FONT_SMALL, rainText, t.text);
}

void render(Canvas& c, View v, const Weather& w, const Options& o, int64_t nowUtc, uint32_t ms) {
  const Theme& t = theme(o.light);
  c.clear(t.bg);
  switch (v) {
    case View::Hours:
      header(c, t, w, o, nowUtc, tr(o, "24 Stunden", "24 hours"));
      viewHours(c, t, w, o, ms);
      break;
    default:
      header(c, t, w, o, nowUtc, nullptr);
      viewNow(c, t, w, o, ms);
      break;
  }
}
