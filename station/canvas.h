// Zeichenfläche: RGB565-Bild mit geglätteten Grundformen und Text.
// Kennt weder Arduino noch Display, läuft unverändert auf Board, PC und im Browser.
#pragma once
#include <stddef.h>
#include <stdint.h>
#include "font.h"

typedef uint16_t Color;
constexpr Color rgb(uint32_t hex) {
  return Color(((hex >> 8) & 0xF800) | ((hex >> 5) & 0x07E0) | ((hex >> 3) & 0x001F));
}
Color mix(Color a, Color b, float t);     // 0 = a, 1 = b

enum class Align : uint8_t { Left, Center, Right };

// Mitschrift der gezeichneten Texte, damit die Tests Überlappungen finden
struct TextLog {
  struct Box { int x, top, w, h; } box[64];
  int n = 0;
};

class Canvas {
public:
  static constexpr int W = 320, H = 170;
  explicit Canvas(uint16_t* pixels) : px_(pixels) {}

  void clear(Color c);
  void blend(int x, int y, Color c, float alpha) {
    if (x < 0 || y < 0 || x >= W || y >= H || alpha <= 0.004f) return;
    uint16_t& p = px_[y * W + x];
    p = alpha >= 0.996f ? c : mix(p, c, alpha);
  }
  void rect(int x, int y, int w, int h, Color c, float alpha = 1);
  void roundRect(float x, float y, float w, float h, float r, Color c, float alpha = 1);
  void disc(float x, float y, float r, Color c, float alpha = 1);
  void line(float x0, float y0, float x1, float y1, float width, Color c, float alpha = 1);
  void arrow(float x, float y, float len, float angle, Color c);   // Mittelpunkt, 0 = oben, im Uhrzeigersinn, Bogenmaß

  // y ist die Grundlinie. Rückgabe: Breite in Pixeln
  int text(int x, int y, const Font& f, const char* utf8, Color c, Align a = Align::Left);
  // Kürzt mit "…", wenn der Text breiter als maxWidth ist
  int textFit(int x, int y, const Font& f, const char* utf8, Color c, int maxWidth);

  TextLog* log = nullptr;            // nur für Tests

private:
  uint16_t* px_;
};

int          textWidth(const Font& f, const char* utf8);
const Glyph* findGlyph(const Font& f, uint32_t cp);   // nullptr = fehlt
