// Entpackt zlib-Daten (RFC 1950/1951). Kleine eigene Umsetzung, damit Board, Tests und Browser
// denselben Code benutzen. Die Prüfsumme wird nicht geprüft, jede Bereichsverletzung schon.
#pragma once
#include <stddef.h>
#include <stdint.h>

// true, wenn genau size Bytes herauskommen
bool zlibInflate(const uint8_t* in, size_t length, uint8_t* out, size_t size);
