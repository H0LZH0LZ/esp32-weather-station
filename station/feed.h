// Holt das Wetter für alle gespeicherten Orte im Hintergrund (eigener Task auf Kern 0),
// damit die Anzeige flüssig bleibt und ein Ortswechsel sofort wirkt.
#pragma once
#include <stddef.h>
#include "radar.h"
#include "settings.h"

namespace feed {
enum class State : uint8_t { Waiting, Clock, Loading, Ready, Error };

void  begin();
// Wetter des Orts (updated == 0: noch keins) und Zustand des letzten Abrufs. error darf nullptr sein
State get(const Place& place, Weather& out, char* error, size_t size);
// Radar des Orts, nullptr = noch keins (error leer: wird geladen). Gültig bis zum übernächsten Abruf
const Radar* radarFor(const Place& place, char* error, size_t size);
void  refresh();                           // alle Orte sofort neu laden
}
