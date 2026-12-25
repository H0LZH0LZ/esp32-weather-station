// Holt das Wetter im Hintergrund (eigener Task auf Kern 0), damit die Anzeige flüssig bleibt.
#pragma once
#include "weather.h"

namespace feed {
enum class State : uint8_t { Wifi, Clock, Loading, Ready, Error };

void  begin(const char* ssid, const char* password, const char* place, float latitude, float longitude);
bool  take(Weather& out);                  // true: neue Daten übernommen
State state(char* detail, size_t size);    // detail: Fehlermeldung oder WLAN-Name
}
