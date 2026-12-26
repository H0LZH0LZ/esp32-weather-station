// Beispielwetter für Entwurf, Tests und Demo. Erfundene Werte, auf dem Display gekennzeichnet.
#pragma once
#include "radar.h"
#include "weather.h"

enum class Scene : uint8_t { Sun, Clouds, Rain, Snow, Thunder, Fog, Count };
static constexpr int64_t SAMPLE_NOW = 1781267520;   // 12.06.2026, 14:32 in München (UTC+2)

// Musterstandort für alle Bilder (Vorgabe des Nutzers)
static constexpr const char* SAMPLE_PLACE = "München";
static constexpr float SAMPLE_LAT = 48.137f, SAMPLE_LON = 11.575f;

void sampleWeather(Weather& w, Scene s, bool night);
// Erfundenes Radarbild passend zur Szene, für einen beliebigen Ort
void sampleRadar(Radar& r, Scene s, bool night, float latitude, float longitude);
int64_t sampleTime(bool night);                     // passende Uhrzeit: 14:32 bzw. 23:32
