#include "radar.h"
#include <ArduinoJson.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "inflate.h"

static constexpr int GRID_W = 1100, GRID_H = 1200;

uint8_t Radar::levelOf(int v) {
  // Grenzen in mm/h: 0,25 · 0,6 · 2 · 5 · 15 (Wert * 0,12)
  return v < 2 ? 0 : v < 5 ? 1 : v < 17 ? 2 : v < 42 ? 3 : v < 125 ? 4 : 5;
}

int Radar::nowFrame(int64_t utc) const {
  int at = -1;
  for (int i = 0; i < frames; i++) if (time[i] <= utc) at = i;
  return at >= 0 && utc < time[frames - 1] + 300 ? at : -1;
}

int Radar::here(int f) const {
  int most = 0;
  for (int y = H / 2 - 1; y <= H / 2 + 1; y++)
    for (int x = W / 2 - 1; x <= W / 2 + 1; x++) if (level[f][y * W + x] > most) most = level[f][y * W + x];
  return most;
}

namespace radar {

// Polarstereografische Projektion auf dem WGS84-Ellipsoid, wahre Breite 60°, Mittelmeridian 10°
void project(double lat, double lon, double& x, double& y) {
  static const double A = 6378137.0, B = 6356752.3142451802, RAD = M_PI / 180;
  static const double E = sqrt(1 - B * B / (A * A));
  const auto t = [](double p) { return tan(M_PI / 4 - p / 2) / pow((1 - E * sin(p)) / (1 + E * sin(p)), E / 2); };
  static const double SCALE = A * cos(60 * RAD) / sqrt(1 - E * E * sin(60 * RAD) * sin(60 * RAD)) / t(60 * RAD);
  const double rho = SCALE * t(lat * RAD), d = (lon - 10) * RAD;
  x = (rho * sin(d) + 543196.83521776402) / 1000;
  y = (rho * cos(d) - 3622588.8619310018) / 1000;
}

bool covers(float lat, float lon) {
  if (!(lat > 40 && lat < 60 && lon > -5 && lon < 25)) return false;
  double x, y;
  project(lat, lon, x, y);
  return x >= 0 && x < GRID_W && y >= 0 && y < GRID_H;
}

// Ausschnitt, soweit er im Raster liegt; Ränder einschließlich
struct Box { int top, left, bottom, right; };
static Box boxAt(float lat, float lon, int& left, int& top) {
  double x, y;
  project(lat, lon, x, y);
  left = int(floor(x + 0.5)) - Radar::W / 2;
  top  = int(floor(y + 0.5)) - Radar::H / 2;
  const auto in = [](int v, int hi) { return v < 0 ? 0 : v > hi ? hi : v; };
  return {in(top, GRID_H - 1), in(left, GRID_W - 1), in(top + Radar::H - 1, GRID_H - 1), in(left + Radar::W - 1, GRID_W - 1)};
}

void place(Radar& r, float lat, float lon) { boxAt(lat, lon, r.left, r.top); }

void buildUrl(char* out, size_t n, float lat, float lon) {
  int left, top;
  const Box b = boxAt(lat, lon, left, top);
  // Ohne Zeitangabe: eine Stunde zurück bis eine Stunde voraus
  snprintf(out, n, "https://%s/radar?bbox=%d,%d,%d,%d&format=compressed", HOST, b.top, b.left, b.bottom, b.right);
}

// "2026-06-12T12:30:00+00:00" -> Unixzeit, 0 = ungültig
static int64_t parseTime(const char* s) {
  int y, mo, d, h, mi, sec, oh = 0, om = 0;
  char sign = '+';
  if (!s || sscanf(s, "%d-%d-%dT%d:%d:%d%c%d:%d", &y, &mo, &d, &h, &mi, &sec, &sign, &oh, &om) < 6) return 0;
  if (mo <= 2) { y--; mo += 12; }                            // Tage seit 1970, gregorianisch
  const int64_t days = 365LL * y + y / 4 - y / 100 + y / 400 + (153 * (mo - 3) + 2) / 5 + d - 1 - 719468;
  return days * 86400 + h * 3600 + mi * 60 + sec - (sign == '-' ? -1 : 1) * (oh * 3600 + om * 60);
}

// Base64, Rückgabe: Länge, 0 = ungültig. out braucht drei Viertel der Textlänge
static size_t decode64(const char* s, uint8_t* out) {
  size_t n = 0;
  uint32_t v = 0;
  int bits = 0;
  for (; *s && *s != '='; s++) {
    const char c = *s;
    const int d = c >= 'A' && c <= 'Z' ? c - 'A' : c >= 'a' && c <= 'z' ? c - 'a' + 26 : c >= '0' && c <= '9' ? c - '0' + 52
                : c == '+' ? 62 : c == '/' ? 63 : -1;
    if (d < 0) return 0;
    v = v << 6 | uint32_t(d);
    if ((bits += 6) >= 8) { bits -= 8; out[n++] = uint8_t(v >> bits); }
  }
  return n;
}

// Einzelne Pixel sind meist Störechos: Nass bleibt, was mindestens zwei nasse Nachbarn hat
static void despeckle(uint8_t* level) {
  static uint8_t before[2][Radar::W];                        // unveränderte Zeilen darüber und aktuell
  memset(before, 0, sizeof before);
  for (int y = 0; y < Radar::H; y++) {
    uint8_t* row = level + y * Radar::W;
    const uint8_t* below = y + 1 < Radar::H ? row + Radar::W : nullptr;
    memcpy(before[1], row, Radar::W);
    for (int x = 0; x < Radar::W; x++) {
      if (!row[x]) continue;
      int wet = 0;
      for (int i = x > 0 ? x - 1 : 0; i <= x + 1 && i < Radar::W; i++)
        wet += (before[0][i] > 0) + (i != x && before[1][i]) + (below && below[i]);
      if (wet < 2) row[x] = 0;
    }
    memcpy(before[0], before[1], Radar::W);
  }
}

bool parse(const char* json, size_t length, float lat, float lon, int64_t nowUtc, Radar& out, char* error, size_t errorSize) {
  out.updated = 0;
  out.frames = 0;
  out.sample = false;
  JsonDocument doc;
  if (const DeserializationError e = deserializeJson(doc, json, length)) {
    snprintf(error, errorSize, "JSON: %s", e.c_str());
    return false;
  }
  const JsonArrayConst list = doc["radar"];
  if (!list.size()) {
    snprintf(error, errorSize, "%s", doc["detail"] | "keine Radardaten");
    return false;
  }
  const Box b = boxAt(lat, lon, out.left, out.top);
  const int w = b.right - b.left + 1, h = b.bottom - b.top + 1;
  const size_t bytes = size_t(w) * size_t(h) * 2;
  uint8_t* raw = static_cast<uint8_t*>(malloc(bytes));       // rund 80 KB, auf dem Board im PSRAM
  if (!raw) { snprintf(error, errorSize, "zu wenig Speicher"); return false; }
  memset(out.level, 0, sizeof out.level);
  for (JsonObjectConst f : list) {
    if (out.frames == Radar::FRAMES) break;
    const int64_t at = parseTime(f["timestamp"]);
    // Nicht an Ort und Stelle dekodieren: ArduinoJson legt gleiche Texte (trockene Bilder) nur einmal ab
    const char* text = f["precipitation_5"] | "";
    uint8_t* zipped = static_cast<uint8_t*>(malloc(strlen(text) * 3 / 4 + 3));
    const size_t n = zipped ? decode64(text, zipped) : 0;
    const bool ok = at && n && zlibInflate(zipped, n, raw, bytes);
    free(zipped);
    if (!ok) {
      free(raw);
      snprintf(error, errorSize, "Radarbild %d unlesbar", out.frames);
      out.frames = 0;
      return false;
    }
    uint8_t* level = out.level[out.frames];
    for (int y = 0; y < h; y++)
      for (int x = 0; x < w; x++) {
        const uint8_t* p = raw + (y * w + x) * 2;
        level[(y + b.top - out.top) * Radar::W + x + b.left - out.left] = Radar::levelOf(int16_t(p[0] | p[1] << 8));
      }
    despeckle(level);
    out.time[out.frames++] = at;
  }
  free(raw);
  if (out.nowFrame(nowUtc) < 0) {
    out.frames = 0;
    snprintf(error, errorSize, "Radarbilder passen nicht zur Uhrzeit");
    return false;
  }
  out.updated = nowUtc;
  return true;
}

}  // namespace radar
