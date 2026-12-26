// Wettersymbole, vollständig aus Grundformen gezeichnet (eigene Entwürfe), dezent animiert.
#pragma once
#include "canvas.h"
#include "weather.h"

struct Theme {
  Color bg, panel, line, night;    // Flächen und Linien
  Color text, muted;
  Color temp, rain;                // Datenfarben, mit dem Prüfskript für Farbfehlsichtige geprüft
  Color land, border;              // Regenradar
  Color rainLevel[5];              // schwach bis sehr stark
  Color sun, moon, cloud, cloudDark, snow, bolt;
};
const Theme& theme(bool light);

// Kasten size x size mit linker oberer Ecke x, y. ms = 0: Standbild
void drawIcon(Canvas& c, const Theme& t, Sky sky, bool day, float x, float y, float size, uint32_t ms);
