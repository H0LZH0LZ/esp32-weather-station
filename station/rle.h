// Lauflängenkodierung für das Live-Bild: je Lauf ein Byte Länge (1..255) und die Farbe (RGB565, Low-Byte zuerst).
#pragma once
#include <stddef.h>
#include <stdint.h>

// out braucht im ungünstigsten Fall 3 * pixels Bytes
inline size_t rleEncode(const uint16_t* px, size_t pixels, uint8_t* out) {
  uint8_t* p = out;
  for (size_t i = 0; i < pixels;) {
    const uint16_t c = px[i];
    size_t n = 1;
    while (n < 255 && i + n < pixels && px[i + n] == c) n++;
    *p++ = uint8_t(n);
    *p++ = uint8_t(c);
    *p++ = uint8_t(c >> 8);
    i += n;
  }
  return size_t(p - out);
}
