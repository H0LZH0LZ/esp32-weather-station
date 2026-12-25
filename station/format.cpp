#include "format.h"
#include <stdio.h>
#include <string.h>

// WMO-Wettercodes, wie Open-Meteo sie liefert
static const CodeInfo CODES[] = {
  { 0, Sky::Clear,       "Sonnig",               "Sunny"},
  { 1, Sky::FewClouds,   "Leicht bewölkt",       "Mostly clear"},
  { 2, Sky::Clouds,      "Wolkig",               "Partly cloudy"},
  { 3, Sky::Overcast,    "Bedeckt",              "Overcast"},
  {45, Sky::Fog,         "Nebel",                "Fog"},
  {48, Sky::Fog,         "Nebel mit Reif",       "Rime fog"},
  {51, Sky::Drizzle,     "Leichter Niesel",      "Light drizzle"},
  {53, Sky::Drizzle,     "Nieselregen",          "Drizzle"},
  {55, Sky::Drizzle,     "Starker Niesel",       "Dense drizzle"},
  {56, Sky::Sleet,       "Gefrierender Niesel",  "Freezing drizzle"},
  {57, Sky::Sleet,       "Gefrierender Niesel",  "Freezing drizzle"},
  {61, Sky::Rain,        "Leichter Regen",       "Light rain"},
  {63, Sky::Rain,        "Regen",                "Rain"},
  {65, Sky::Rain,        "Starker Regen",        "Heavy rain"},
  {66, Sky::Sleet,       "Gefrierender Regen",   "Freezing rain"},
  {67, Sky::Sleet,       "Gefrierender Regen",   "Freezing rain"},
  {71, Sky::Snow,        "Leichter Schneefall",  "Light snow"},
  {73, Sky::Snow,        "Schneefall",           "Snow"},
  {75, Sky::Snow,        "Starker Schneefall",   "Heavy snow"},
  {77, Sky::Snow,        "Schneegriesel",        "Snow grains"},
  {80, Sky::Showers,     "Leichte Schauer",      "Light showers"},
  {81, Sky::Showers,     "Regenschauer",         "Rain showers"},
  {82, Sky::Showers,     "Heftige Schauer",      "Violent showers"},
  {85, Sky::SnowShowers, "Schneeschauer",        "Snow showers"},
  {86, Sky::SnowShowers, "Starke Schneeschauer", "Heavy snow showers"},
  {95, Sky::Thunder,     "Gewitter",             "Thunderstorm"},
  {96, Sky::Thunder,     "Gewitter mit Hagel",   "Storm with hail"},
  {99, Sky::Thunder,     "Gewitter mit Hagel",   "Storm with hail"},
};
static const CodeInfo UNKNOWN = {255, Sky::Overcast, "–", "–"};

const CodeInfo& codeInfo(uint8_t wmo) {
  for (const CodeInfo& c : CODES)
    if (c.code == wmo) return c;
  return UNKNOWN;
}

const char* skyText(uint8_t wmo, bool day, Lang lang) {
  if (wmo == 0 && !day) return lang == Lang::De ? "Klar" : "Clear";
  const CodeInfo& c = codeInfo(wmo);
  return lang == Lang::De ? c.de : c.en;
}

void fmtNumber(char* out, size_t n, float v, int decimals, Lang lang) {
  if (isnan(v)) { snprintf(out, n, "–"); return; }
  char num[24];
  const float f = powf(10, decimals);
  snprintf(num, sizeof num, "%.*f", decimals, double(roundf(fabsf(v) * f) / f));   // kaufmännisch gerundet
  const bool zero = strspn(num, "0.") == strlen(num);     // kein "−0"
  if (lang == Lang::De)
    if (char* dot = strchr(num, '.')) *dot = ',';
  snprintf(out, n, "%s%s", v < 0 && !zero ? "−" : "", num);
}

void fmtTemp(char* out, size_t n, float c, const Options& o) {
  char num[24];
  fmtNumber(num, sizeof num, o.fahrenheit ? c * 1.8f + 32 : c, 0, o.lang);
  snprintf(out, n, "%s°", num);
}

void fmtTime(char* out, size_t n, int64_t local, const Options& o) {
  const int s = int(((local % 86400) + 86400) % 86400), h = s / 3600, m = s / 60 % 60;
  if (o.h12) snprintf(out, n, "%d:%02d %s", (h + 11) % 12 + 1, m, h < 12 ? "am" : "pm");
  else       snprintf(out, n, "%02d:%02d", h, m);
}

void fmtHour(char* out, size_t n, int h, const Options& o) {
  if (o.h12) snprintf(out, n, "%d%s", (h + 11) % 12 + 1, h < 12 ? "a" : "p");
  else       snprintf(out, n, "%d", h);
}

float windValue(float kmh, WindUnit u) {
  return u == WindUnit::Ms ? kmh / 3.6f : u == WindUnit::Mph ? kmh / 1.609344f : kmh;
}
const char* windUnit(WindUnit u) {
  return u == WindUnit::Ms ? "m/s" : u == WindUnit::Mph ? "mph" : "km/h";
}
