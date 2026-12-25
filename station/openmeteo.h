// Vorhersage von Open-Meteo (https://open-meteo.com/, Daten CC BY 4.0): Adresse und Auswertung.
// Ohne Netzwerkzugriff, damit es am PC testbar ist.
#pragma once
#include <stddef.h>
#include "weather.h"

namespace openmeteo {
constexpr const char* HOST = "api.open-meteo.com";

void buildUrl(char* out, size_t n, float latitude, float longitude);

// Füllt out (Ort bleibt erhalten). false = Antwort unbrauchbar, out bleibt unverändert, error nennt den Grund
bool parse(const char* json, size_t length, int64_t nowUtc, Weather& out, char* error, size_t errorSize);
}  // namespace openmeteo
