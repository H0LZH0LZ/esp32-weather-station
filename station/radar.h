// Regenradar: Komposit RV des Deutschen Wetterdienstes über Bright Sky (https://brightsky.dev/).
// Raster DE1200, 1 km je Pixel, alle 5 Minuten, eine Stunde zurück bis eine Stunde voraus.
// Nur Adresse und Auswertung, ohne Netzwerkzugriff.
#pragma once
#include <stddef.h>
#include <stdint.h>

struct Radar {
  static constexpr int W = 320, H = 122, FRAMES = 25;   // Ausschnitt: ein Kilometer je Displaypixel
  int64_t updated = 0;               // UTC, 0 = keine Daten
  bool    sample = false;
  int     left = 0, top = 0;         // Lage des Ausschnitts im Raster, darf darüber hinausragen
  int     frames = 0;
  int64_t time[FRAMES] = {};
  uint8_t level[FRAMES][W * H] = {}; // Stärke 0..LEVELS, siehe levelOf

  static constexpr int LEVELS = 5;
  static uint8_t levelOf(int value); // value in 0,01 mm je 5 min
  int nowFrame(int64_t utc) const;   // letztes Bild, das nicht in der Zukunft liegt, -1 = Daten passen nicht zur Uhrzeit
  // Stärke am Ort: stärkster Wert der 3x3 Kilometer um die Mitte
  int here(int frame) const;
};

namespace radar {
constexpr const char* HOST = "api.brightsky.dev";
void project(double latitude, double longitude, double& x, double& y);   // Pixel im Raster
bool covers(float latitude, float longitude);                            // liegt der Ort im Raster?
void place(Radar& r, float latitude, float longitude);                   // setzt left und top
void buildUrl(char* out, size_t n, float latitude, float longitude);
// Bei false ist out unbrauchbar (updated = 0) und error nennt den Grund
bool parse(const char* json, size_t length, float latitude, float longitude, int64_t nowUtc, Radar& out, char* error, size_t errorSize);
}  // namespace radar
