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
  float   rain = 0;                // mm in der Stunde VOR diesem Zeitpunkt (wie Open-Meteo)
  uint8_t code = 0;
  bool    day = true;
};

struct Weather {
  static constexpr int HOURS = 25;  // 24 Stunden mit Anfang und Ende
  char    place[48] = "";
  int32_t utcOffset = 0;           // Sekunden, Ortszeit = UTC + utcOffset
  int64_t updated = 0;             // UTC, Zeitpunkt des Abrufs
  bool    sample = false;          // Beispieldaten, wird auf dem Display gekennzeichnet
  Current now;
  float   todayMax = NAN, todayMin = NAN;
  int64_t firstHour = 0;           // UTC der ersten Stunde (angebrochene Stunde)
  int     hours = 0;               // gültige Einträge in hour
  Hour    hour[HOURS];
};
