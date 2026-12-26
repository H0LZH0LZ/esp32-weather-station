#include "icons.h"

static const Theme DARK = {
  rgb(0x0B1118), rgb(0x141D27), rgb(0x2B3846), rgb(0x03060F),
  rgb(0xFFFFFF), rgb(0x9AA9B8),
  rgb(0xD98A1E), rgb(0x3987E5),
  rgb(0x33424F), rgb(0x6B7D8E),
  {rgb(0x123A66), rgb(0x1F62A8), rgb(0x3F94F0), rgb(0x92C6FF), rgb(0xF2F8FF)},
  rgb(0xFFC23D), rgb(0xE9E3C4), rgb(0xDCE5EE), rgb(0x8495A7), rgb(0xFFFFFF), rgb(0xFFD23D)};
static const Theme LIGHT = {
  rgb(0xF3F5F7), rgb(0xE4E9EE), rgb(0xC3CCD5), rgb(0xDDE3EA),
  rgb(0x14202B), rgb(0x506070),
  rgb(0xC76A00), rgb(0x1F6FD1),
  rgb(0xCBD3DB), rgb(0x8595A5),
  {rgb(0xC4DDF7), rgb(0x86B9EE), rgb(0x3E86D6), rgb(0x1B56A0), rgb(0x0B2547)},
  rgb(0xF2A000), rgb(0x8C86B8), rgb(0xA9B8C7), rgb(0x73869A), rgb(0x5E9BD6), rgb(0xE08A00)};
const Theme& theme(bool light) { return light ? LIGHT : DARK; }

static constexpr float TAU = 6.2831853f;

// Alle Formen in Einheiten eines 100er-Kastens
struct Pen {
  Canvas& c; const Theme& t; float x, y, k; uint32_t ms;
  bool small() const { return k < 0.4f; }
  float phase(uint32_t period, float shift = 0) const {      // 0..1
    const float p = float(ms % period) / period + shift;
    return p - floorf(p);
  }
  void disc(float cx, float cy, float r, Color col, float a = 1) { c.disc(x + cx * k, y + cy * k, r * k, col, a); }
  void line(float x0, float y0, float x1, float y1, float w, Color col, float a = 1) {
    const float px = w * k;
    c.line(x + x0 * k, y + y0 * k, x + x1 * k, y + y1 * k, px < 1.3f ? 1.3f : px, col, a);
  }
};

static void sun(Pen& p, float cx, float cy, float r) {
  p.disc(cx, cy, r, p.t.sun);
  const float turn = p.phase(24000) * TAU / 8;               // eine Achteldrehung in 24 s, nahtlos
  for (int i = 0; i < 8; i++) {
    const float a = i * TAU / 8 + turn, s = sinf(a), k = cosf(a);
    p.line(cx + s * r * 1.38f, cy - k * r * 1.38f, cx + s * r * 1.75f, cy - k * r * 1.75f, r * 0.2f, p.t.sun);
  }
}

static void moon(Pen& p, float cx, float cy, float r, bool stars) {
  // Sichel: Scheibe ohne die versetzte zweite Scheibe, je Pixel gerechnet (deckt nichts zu)
  const float X = p.x + cx * p.k, Y = p.y + cy * p.k, R = r * p.k;
  const float X2 = X + R * 0.5f, Y2 = Y - R * 0.32f, R2 = R * 0.86f;
  for (int j = int(Y - R - 1); j <= int(Y + R + 1); j++)
    for (int i = int(X - R - 1); i <= int(X + R + 1); i++) {
      const float a = R + 0.5f - hypotf(i + 0.5f - X, j + 0.5f - Y);
      const float b = hypotf(i + 0.5f - X2, j + 0.5f - Y2) - R2 + 0.5f;
      p.c.blend(i, j, p.t.moon, fmaxf(0, fminf(1, fminf(a, b))));
    }
  if (!stars || p.small()) return;
  static const float STAR[3][3] = {{78, 22, 2.6f}, {90, 46, 1.9f}, {64, 40, 1.7f}};
  for (int i = 0; i < 3; i++)
    p.disc(STAR[i][0], STAR[i][1], STAR[i][2], p.t.moon, 0.6f + 0.4f * sinf(TAU * p.phase(4000, i / 3.0f)));
}

// Wolke, Mitte cx, Unterkante base, Breite w. Rand in Hintergrundfarbe trennt sie von dem, was dahinter liegt
static void cloud(Pen& p, float cx, float base, float w, Color col, bool gap) {
  const float u = w * p.k, X = p.x + (cx - w / 2) * p.k, B = p.y + base * p.k;
  struct { float x, y, r; } d[4] = {{0.20f, 0.20f, 0.20f}, {0.42f, 0.36f, 0.25f}, {0.67f, 0.28f, 0.20f}, {0.83f, 0.17f, 0.17f}};
  const float margin = gap ? fmaxf(1.5f, 3.5f * p.k) : 0;
  for (int j = int(B - u * 0.64f - margin - 1); j <= int(B + margin + 1); j++)
    for (int i = int(X - margin - 1); i <= int(X + u + margin + 1); i++) {
      const float px = (i + 0.5f - X) / u, py = (B - j - 0.5f) / u;
      float dist = 9;                                        // Abstand zur Vereinigung aller Teile
      for (auto& s : d) dist = fminf(dist, hypotf(px - s.x, py - s.y) - s.r);
      const float bx = fmaxf(fmaxf(0.20f - px, px - 0.83f), 0), by = fmaxf(-py, py - 0.2f);
      dist = fminf(dist, bx > 0 ? hypotf(bx, fmaxf(by, 0)) : by) * u;
      if (gap) p.c.blend(i, j, p.t.bg, fmaxf(0, fminf(1, margin + 0.5f - dist)));
      p.c.blend(i, j, col, fmaxf(0, fminf(1, 0.5f - dist)));
    }
}

static void drops(Pen& p, int n, float left, float right, float len, uint32_t period) {
  for (int i = 0; i < n; i++) {
    const float f = p.phase(period, i * 0.382f), top = 68 + f * (30 - len);
    const float cx = left + (right - left) * i / (n - 1) - f * 5;
    const float a = p.ms ? fminf(1, fminf(f, 1 - f) * 6) : 1;  // am Anfang und Ende weich
    p.line(cx, top, cx - len * 0.28f, top + len, 5, p.t.rain, a);
  }
}

static void flakes(Pen& p, int n, float left, float right, uint32_t period) {
  for (int i = 0; i < n; i++) {
    const float f = p.phase(period, i * 0.382f);
    const float cx = left + (right - left) * i / (n - 1) + 3 * sinf(TAU * (f + i * 0.3f)), cy = 71 + f * 24;
    const float a = p.ms ? fminf(1, fminf(f, 1 - f) * 6) : 1;
    if (p.small()) { p.disc(cx, cy, 6, p.t.snow, a); continue; }
    for (int s = 0; s < 3; s++) {
      const float w = s * TAU / 6 + f * 1.5f, dx = 5.5f * sinf(w), dy = 5.5f * cosf(w);
      p.line(cx - dx, cy - dy, cx + dx, cy + dy, 1.8f, p.t.snow, a);
    }
  }
}

static void light(Pen& p, bool day, float cx, float cy, float r) {
  if (day) sun(p, cx, cy, r); else moon(p, cx, cy, r * 1.35f, false);
}

void drawIcon(Canvas& c, const Theme& t, Sky sky, bool day, float x, float y, float size, uint32_t ms) {
  Pen p{c, t, x, y, size / 100, ms};
  const float drift = 1.8f * sinf(TAU * p.phase(9000));      // Wolken ziehen kaum merklich
  switch (sky) {
    case Sky::Clear:
      if (day) sun(p, 50, 50, 25); else moon(p, 46, 52, 35, true);
      break;
    case Sky::FewClouds:
      light(p, day, 45, 43, 23);
      cloud(p, 68 + drift, 86, 52, t.cloud, true);
      break;
    case Sky::Clouds:
      light(p, day, 67, 33, 18);
      cloud(p, 46 + drift, 86, 82, t.cloud, true);
      break;
    case Sky::Overcast:
      cloud(p, 66 - drift, 62, 58, t.cloudDark, false);
      cloud(p, 45 + drift, 84, 82, t.cloud, true);
      break;
    case Sky::Fog:
      cloud(p, 50, 60, 76, t.cloud, false);
      for (int i = 0; i < 3; i++) {
        const float s = 4 * sinf(TAU * p.phase(7000, i * 0.33f)), in = i == 1 ? 4 : 13;
        p.line(in + s, 71 + i * 11, 100 - in + s, 71 + i * 11, 5, t.cloudDark);
      }
      break;
    case Sky::Drizzle:
      cloud(p, 50 + drift, 62, 82, t.cloud, false);
      drops(p, p.small() ? 3 : 4, 27, 78, 8, 1700);
      break;
    case Sky::Rain:
      cloud(p, 50 + drift, 62, 82, t.cloud, false);
      drops(p, p.small() ? 3 : 5, 25, 80, 16, 1000);
      break;
    case Sky::Showers:
      light(p, day, 70, 26, 15);
      cloud(p, 47 + drift, 62, 74, t.cloud, true);
      drops(p, p.small() ? 3 : 4, 26, 74, 16, 1000);
      break;
    case Sky::Sleet:
      cloud(p, 50 + drift, 62, 82, t.cloud, false);
      drops(p, 2, 28, 58, 16, 1200);
      flakes(p, 2, 44, 78, 3600);
      break;
    case Sky::Snow:
      cloud(p, 50 + drift, 62, 82, t.cloud, false);
      flakes(p, p.small() ? 3 : 4, 23, 78, 4200);
      break;
    case Sky::SnowShowers:
      light(p, day, 70, 26, 15);
      cloud(p, 47 + drift, 62, 74, t.cloud, true);
      flakes(p, 3, 24, 72, 4200);
      break;
    case Sky::Thunder: {
      cloud(p, 50 + drift, 62, 82, t.cloudDark, false);
      drops(p, 2, 24, 80, 14, 1000);
      const float f = p.phase(3600);                         // kurz doppelt aufleuchten, sonst ruhig
      const float a = !ms || f < 0.04f || (f > 0.08f && f < 0.16f) ? 1 : 0.62f;
      const Color b = mix(t.cloudDark, t.bolt, a);
      p.line(56, 56, 44, 75, 6, b);
      p.line(44, 75, 57, 75, 6, b);
      p.line(57, 75, 47, 96, 6, b);
      break;
    }
  }
}
