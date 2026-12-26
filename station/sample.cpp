#include "sample.h"
#include <string.h>

int64_t sampleTime(bool night) { return SAMPLE_NOW + (night ? 9 * 3600 : 0); }

struct Preset {
  const char* place;
  float mean, swing;             // Tagesmittel und halbe Tagesschwankung in °C
  float feels, pressure, change, wind;
  int16_t from;
  int8_t humidity, chance;
  uint8_t code[8];               // je 3 Stunden, beginnend jetzt
  float rain[8];                 // mm je Stunde in diesen 3 Stunden
};

static const Preset PRESETS[] = {
  {"München",       20.5f, 6,    0.4f, 1021, 0.3f,  9, 250, 46,   3, {0, 0, 1, 0, 0, 1, 1, 2},          {}},
  {"Köln",          15,    4,   -0.8f, 1014, -0.6f, 17, 280, 64, 15, {2, 2, 3, 3, 2, 1, 2, 3},          {}},
  {"Hamburg",       12,    2.5f, -2.1f, 1002, -2.4f, 31, 235, 88, 85, {61, 63, 63, 61, 80, 3, 2, 80},   {0.6f, 2.1f, 1.7f, 0.5f, 0.3f, 0, 0, 0.4f}},
  {"Oberstdorf",    -4,    3,   -5.2f, 1008, 1.6f, 14, 20,  91, 90, {73, 73, 75, 71, 3, 2, 85, 71},     {0.7f, 0.9f, 1.3f, 0.3f, 0, 0, 0.4f, 0.2f}},
  {"Freiburg",      23,    7,    1.8f, 1009, -1.9f, 22, 210, 71, 70, {95, 96, 80, 3, 1, 0, 1, 2},       {3.4f, 6.2f, 0.9f, 0, 0, 0, 0, 0}},
  {"Passau",        6,     3,   -1.2f, 1027, 0.1f,  4, 90,  98,   5, {45, 45, 48, 45, 45, 3, 2, 1},     {}},
};

void sampleWeather(Weather& w, Scene s, bool night) {
  const Preset& p = PRESETS[int(s)];
  static const float SHAPE[3] = {0.7f, 1.3f, 1.0f};          // Regen schwankt innerhalb der drei Stunden
  const int64_t now = sampleTime(night);
  w = Weather();
  strcpy(w.place, p.place);
  w.utcOffset = 7200;
  w.updated = now - 240;
  w.sample = true;
  w.firstHour = now - now % 3600;
  w.hours = Weather::HOURS;
  const auto temp = [&](float hour) { return p.mean + p.swing * cosf((hour - 15.5f) * 6.2831853f / 24); };   // wärmste Zeit 15:30
  const int start = int((w.firstHour + w.utcOffset) / 3600 % 24);
  for (int i = 0; i < w.hours; i++) {
    const int h = (start + i) % 24;
    Hour& x = w.hour[i];
    x.temp = temp(h);
    x.day  = h >= 6 && h < 21;
    x.code = p.code[i / 3 % 8];
    x.rain = i ? p.rain[(i - 1) / 3 % 8] * SHAPE[i % 3] : 0;
  }
  static const float WARMER[7] = {0, 1.6f, -0.8f, -3.1f, -1.9f, 0.7f, 2.4f};
  static const uint8_t DRY[7] = {0, 1, 3, 80, 2, 1, 0}, WET[7] = {0, 63, 80, 3, 2, 61, 2};
  const bool wet = p.chance > 50;
  w.days = Weather::DAYS;
  for (int i = 0; i < w.days; i++) {
    Day& d = w.day[i];
    d.start = SAMPLE_NOW - (SAMPLE_NOW + w.utcOffset) % 86400 + i * 86400;
    d.max = p.mean + p.swing + WARMER[i];
    d.min = p.mean - p.swing + WARMER[(i + 1) % 7] * 0.6f - 1;
    d.code = i ? (wet ? WET : DRY)[i] : p.code[0];
    if (p.mean < 0 && d.code >= 61) d.code = d.code == 80 ? 85 : 73;
    d.rain = d.code < 61 ? 0 : i ? 1.3f * (i % 3 + 1) : 12.6f;
    d.sunrise = d.start + 5 * 3600 + 14 * 60 - i * 10;
    d.sunset = d.start + 21 * 3600 + 13 * 60 + i * 25;
  }
  Current& n = w.now;
  n.temp = w.hour[0].temp;
  n.feels = n.temp + p.feels;
  n.pressure = p.pressure;
  n.pressureChange = p.change;
  n.wind = p.wind;
  n.windFrom = p.from;
  n.humidity = p.humidity;
  n.rainChance = p.chance;
  n.code = p.code[0];
  n.day = w.hour[0].day;
}

void samplePlace(Scene s, float& lat, float& lon) {
  static const float AT[][2] = {{48.137f, 11.575f}, {50.938f, 6.96f}, {53.551f, 9.993f}, {47.41f, 10.279f}, {47.997f, 7.842f}, {48.567f, 13.432f}};
  lat = AT[int(s)][0];
  lon = AT[int(s)][1];
}

// Weiches Rauschen aus Zufallswerten auf einem Gitter
static float hash(int x, int y) {
  uint32_t h = uint32_t(x) * 374761393u + uint32_t(y) * 668265263u;
  h = (h ^ (h >> 13)) * 1274126177u;
  return float((h ^ (h >> 16)) & 0xFFFF) / 65535;
}
static float noise(float x, float y) {
  const int xi = int(floorf(x)), yi = int(floorf(y));
  float u = x - xi, v = y - yi;
  u = u * u * (3 - 2 * u);
  v = v * v * (3 - 2 * v);
  return (hash(xi, yi) * (1 - u) + hash(xi + 1, yi) * u) * (1 - v) + (hash(xi, yi + 1) * (1 - u) + hash(xi + 1, yi + 1) * u) * v;
}

void sampleRadar(Radar& r, Scene s, bool night, float lat, float lon) {
  radar::place(r, lat, lon);
  const int64_t now = sampleTime(night);
  r.sample = true;
  r.updated = now;
  r.frames = Radar::FRAMES;
  // Schwelle: wie viel Fläche nass ist; Stärke: wie heftig es in den Kernen regnet
  static const float LIMIT[] = {9, 0.66f, 0.46f, 0.44f, 0.60f, 9}, FORCE[] = {0, 40, 62, 30, 420, 0};
  static const int SHIFT[] = {0, 0, 111, 740, 740, 0};   // so gewählt, dass es am Ort gerade regnet
  for (int f = 0; f < r.frames; f++) {
    r.time[f] = now - now % 300 - 3600 + f * 300;
    for (int y = 0; y < Radar::H; y++)
      for (int x = 0; x < Radar::W; x++) {
        const float px = x - f * 2.6f + 500 + SHIFT[int(s)], py = y + f * 0.7f + 300;      // zieht nach Osten
        const float v = 0.60f * noise(px / 46, py / 34) + 0.28f * noise(px / 17, py / 13) + 0.12f * noise(px / 5, py / 5);
        const float over = v - LIMIT[int(s)];
        r.level[f][y * Radar::W + x] = over <= 0 ? 0 : Radar::levelOf(int(2 + over * over * 14 * FORCE[int(s)]));
      }
  }
}
