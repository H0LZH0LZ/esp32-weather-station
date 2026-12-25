#pragma once
#include <stdint.h>

// Nächstes Zeichen eines UTF-8-Texts, 0 am Ende
static inline uint32_t nextCodepoint(const char*& p) {
  const uint8_t c = uint8_t(*p);
  if (!c) return 0;
  p++;
  if (c < 0x80) return c;
  int extra = c >= 0xF0 ? 3 : c >= 0xE0 ? 2 : 1;
  uint32_t cp = c & (0x3F >> extra);
  while (extra-- && *p) cp = (cp << 6) | (uint8_t(*p++) & 0x3F);
  return cp;
}
