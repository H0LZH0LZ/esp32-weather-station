// Wetterdaten, unabhängig von der Quelle. Einheiten hier immer °C, km/h, hPa, mm; umgerechnet
// wird erst beim Anzeigen (format.h). NAN bzw. -1 = Wert fehlt.
#pragma once
#include <math.h>
#include <stdint.h>

enum class Sky : uint8_t {   // was das Symbol zeigt
  Clear, FewClouds, Clouds, Overcast, Fog, Drizzle, Rain, Showers, Sleet, Snow, SnowShowers, Thunder
};

struct Current {
  float   temp = NAN, feels = NAN;
  float   pressure = NAN;          // auf Meereshöhe
  float   pressureChange = NAN;    // gegenüber vor 3 Stunden
  float   wind = NAN;
  int16_t windFrom = -1;           // Grad, aus dieser Richtung weht der Wind
  int8_t  humidity = -1;
  int8_t  rainChance = -1;         // nächste Stunde
  uint8_t code = 0;                // WMO-Wettercode
  bool    day = true;
};

struct Hour {
  float   temp = NAN;
  float   rain = NAN;              // mm in der Stunde VOR diesem Zeitpunkt (wie Open-Meteo)
  uint8_t code = 0;
  bool    day = true;
};

struct Day {
  int64_t start = 0;               // 0 Uhr Ortszeit, in UTC
  float   max = NAN, min = NAN;
  float   rain = NAN;              // mm
  int64_t sunrise = 0, sunset = 0; // UTC, 0 = fehlt (Polartag, Polarnacht)
  uint8_t code = 0;
};

struct Weather {
  static constexpr int HOURS = 49;  // Vorrat: auch bei einer Störung bleiben 24 Stunden übrig
  static constexpr int DAYS = 7;
  char    place[48] = "";
  int32_t utcOffset = 0;           // Sekunden, Ortszeit = UTC + utcOffset
  int64_t updated = 0;             // UTC, Zeitpunkt des Abrufs
  bool    sample = false;          // Beispieldaten, wird auf dem Display gekennzeichnet
  Current now;
  int64_t firstHour = 0;           // UTC der ersten Stunde (angebrochene Stunde)
  int     hours = 0;               // gültige Einträge in hour
  Hour    hour[HOURS];
  int     days = 0;
  Day     day[DAYS];

  // Index des Tages bzw. der angebrochenen Stunde, -1 = nicht in den Daten
  int dayAt(int64_t utc) const {
    for (int i = days - 1; i >= 0; i--)
      if (utc >= day[i].start) return utc < day[i].start + 26 * 3600 ? i : -1;
    return -1;
  }
  int hourAt(int64_t utc) const {
    const int64_t i = utc < firstHour ? 0 : (utc - firstHour) / 3600;
    return i < hours ? int(i) : -1;
  }
};
