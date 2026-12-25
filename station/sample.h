// Beispielwetter für Entwurf, Tests und Demo. Erfundene Werte, auf dem Display gekennzeichnet.
#pragma once
#include "weather.h"

enum class Scene : uint8_t { Sun, Clouds, Rain, Snow, Thunder, Fog, Count };
static constexpr int64_t SAMPLE_NOW = 1781267520;   // 12.06.2026, 14:32 in München (UTC+2)

void sampleWeather(Weather& w, Scene s, bool night);
int64_t sampleTime(bool night);                     // passende Uhrzeit: 14:32 bzw. 23:32
