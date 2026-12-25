// Protokoll: serielle Konsole und die letzten Zeilen für die Weboberfläche.
#pragma once
#include <stddef.h>
#include <stdint.h>

namespace logbuf {
constexpr int LINES = 40;
struct Line { int64_t utc = 0; uint32_t up = 0; char text[112] = ""; };   // utc 0 = Uhrzeit war noch unbekannt

void begin();
void add(const char* format, ...) __attribute__((format(printf, 1, 2)));
int  copy(Line* out);                     // älteste zuerst, Rückgabe: Anzahl
}
