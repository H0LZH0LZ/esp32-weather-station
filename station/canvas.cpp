#include "canvas.h"
#include <math.h>
#include <string.h>
#include "utf8.h"

Color mix(Color a, Color b, float t) {
  const int k = int(t * 256 + 0.5f);
  const int r = (a >> 11) * (256 - k) + (b >> 11) * k;
  const int g = ((a >> 5) & 63) * (256 - k) + ((b >> 5) & 63) * k;
  const int l = (a & 31) * (256 - k) + (b & 31) * k;
  return Color(((r + 128) >> 8) << 11 | ((g + 128) >> 8) << 5 | ((l + 128) >> 8));
}

static float clamp01(float v) { return v < 0 ? 0 : v > 1 ? 1 : v; }

void Canvas::clear(Color c) {
  for (int i = 0; i < W * H; i++) px_[i] = c;
}

void Canvas::rect(int x, int y, int w, int h, Color c, float alpha) {
  for (int j = y; j < y + h; j++)
    for (int i = x; i < x + w; i++) blend(i, j, c, alpha);
}

void Canvas::roundRect(float x, float y, float w, float h, float r, Color c, float alpha) {
  const float cx = x + w / 2, cy = y + h / 2;
  for (int j = int(floorf(y)); j < int(ceilf(y + h)); j++)
    for (int i = int(floorf(x)); i < int(ceilf(x + w)); i++) {
      const float dx = fabsf(i + 0.5f - cx) - w / 2 + r, dy = fabsf(j + 0.5f - cy) - h / 2 + r;
      const float ox = dx > 0 ? dx : 0, oy = dy > 0 ? dy : 0;
      const float inner = dx > dy ? dx : dy;
      const float d = sqrtf(ox * ox + oy * oy) + (inner < 0 ? inner : 0) - r;
      blend(i, j, c, clamp01(0.5f - d) * alpha);
    }
}

void Canvas::disc(float x, float y, float r, Color c, float alpha) {
  for (int j = int(floorf(y - r - 1)); j <= int(y + r + 1); j++)
    for (int i = int(floorf(x - r - 1)); i <= int(x + r + 1); i++) {
      const float dx = i + 0.5f - x, dy = j + 0.5f - y;
      blend(i, j, c, clamp01(r + 0.5f - sqrtf(dx * dx + dy * dy)) * alpha);
    }
}

void Canvas::line(float x0, float y0, float x1, float y1, float width, Color c, float alpha) {
  const float r = width / 2, dx = x1 - x0, dy = y1 - y0, len2 = dx * dx + dy * dy;
  const float left = fminf(x0, x1) - r - 1, right = fmaxf(x0, x1) + r + 1;
  const float top = fminf(y0, y1) - r - 1, bottom = fmaxf(y0, y1) + r + 1;
  for (int j = int(floorf(top)); j <= int(bottom); j++)
    for (int i = int(floorf(left)); i <= int(right); i++) {
      const float px = i + 0.5f - x0, py = j + 0.5f - y0;
      const float t = len2 > 0 ? clamp01((px * dx + py * dy) / len2) : 0;
      const float ex = px - t * dx, ey = py - t * dy;
      blend(i, j, c, clamp01(r + 0.5f - sqrtf(ex * ex + ey * ey)) * alpha);
    }
}

void Canvas::arrow(float x, float y, float len, float angle, Color c) {
  const float s = sinf(angle), k = cosf(angle), h = len / 2, b = len * 0.36f;
  const float tx = x + s * h, ty = y - k * h;               // Spitze
  line(x - s * h, y + k * h, tx, ty, 1.7f, c);
  line(tx, ty, tx - s * b - k * b, ty + k * b - s * b, 1.7f, c);
  line(tx, ty, tx - s * b + k * b, ty + k * b + s * b, 1.7f, c);
}

const Glyph* findGlyph(const Font& f, uint32_t cp) {
  int lo = 0, hi = f.count - 1;
  while (lo <= hi) {
    const int m = (lo + hi) / 2;
    if (f.glyphs[m].cp == cp) return &f.glyphs[m];
    if (f.glyphs[m].cp < cp) lo = m + 1; else hi = m - 1;
  }
  return nullptr;
}

// Fehlende Zeichen (z. B. kyrillische Ortsnamen) erscheinen als "?"
static const Glyph* glyphOr(const Font& f, uint32_t cp) {
  const Glyph* g = findGlyph(f, cp);
  return g ? g : findGlyph(f, '?');
}

int textWidth(const Font& f, const char* s) {
  int w = 0;
  while (uint32_t cp = nextCodepoint(s))
    if (const Glyph* g = glyphOr(f, cp)) w += g->advance;
  return w;
}

int Canvas::text(int x, int y, const Font& f, const char* s, Color c, Align a) {
  const int width = textWidth(f, s);
  if (a == Align::Center) x -= width / 2;
  if (a == Align::Right) x -= width;
  // Bündig ist, was man sieht: den Leerraum am Rand des ersten bzw. letzten Zeichens abziehen
  const Glyph *first = nullptr, *last = nullptr;
  for (const char* p = s; const uint32_t cp = nextCodepoint(p);)
    if (const Glyph* g = glyphOr(f, cp)) { if (!first) first = g; last = g; }
  if (a == Align::Left && first && first->w) x -= first->x;
  if (a == Align::Right && last && last->w) x += last->advance - last->x - last->w;
  if (log && log->n < 64) log->box[log->n++] = {x, y - f.cap, width, f.cap};
  while (uint32_t cp = nextCodepoint(s)) {
    const Glyph* g = glyphOr(f, cp);
    if (!g) continue;
    const uint8_t* row = f.data + g->offset;
    for (int j = 0; j < g->h; j++, row += (g->w + 1) / 2)
      for (int i = 0; i < g->w; i++) {
        const int v = i & 1 ? row[i / 2] & 15 : row[i / 2] >> 4;
        if (v) blend(x + g->x + i, y + g->y + j, c, v / 15.0f);
      }
    x += g->advance;
  }
  return width;
}

int Canvas::textFit(int x, int y, const Font& f, const char* s, Color c, int maxWidth) {
  if (textWidth(f, s) <= maxWidth) return text(x, y, f, s, c);
  char buf[96];
  const char* p = s;
  size_t end = 0;
  const int room = maxWidth - textWidth(f, "…");
  for (int w = 0; uint32_t cp = nextCodepoint(p);) {
    const Glyph* g = glyphOr(f, cp);
    w += g ? g->advance : 0;
    if (w > room || size_t(p - s) > sizeof(buf) - 4) break;
    end = p - s;
  }
  while (end && s[end - 1] == ' ') end--;
  memcpy(buf, s, end);
  strcpy(buf + end, "…");
  return text(x, y, f, buf, c);
}
