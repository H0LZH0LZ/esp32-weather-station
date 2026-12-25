// Aufbau der erzeugten Schriften (fonts/fonts.h).
#pragma once
#include <stdint.h>

struct Glyph {
  uint16_t cp;        // Unicode
  uint32_t offset;    // in data
  int8_t   x, y;      // linke obere Ecke, bezogen auf Schreibposition und Grundlinie
  uint8_t  w, h;
  uint8_t  advance;
};

struct Font {
  const Glyph*   glyphs;   // nach cp sortiert
  const uint8_t* data;     // 4 Bit je Pixel, Zeilen auf Bytes aufgerundet
  uint16_t       count;
  uint8_t        cap;      // Höhe der Ziffern über der Grundlinie
};
