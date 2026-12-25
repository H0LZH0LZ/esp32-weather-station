// Gemeinsamer Zustand: Einstellungen und Orte. Anzeige und Webserver laufen in verschiedenen Tasks,
// darum gibt es nur Kopien und Änderungen über diese Funktionen. Gespeichert wird im NVS.
#pragma once
#include "settings.h"

namespace state {
struct Data { Settings set; Places places; };

void begin();
Data get();
void set(int param, long value);
void defaults();                          // Sprache und Orte bleiben
bool addPlace(const char* name, float lat, float lon);
bool removePlace(int i);
bool selectPlace(int i);
void nextPlace();
void loop(uint32_t now);                  // speichert, sobald 1,5 s Ruhe ist
void erase();                             // alles löschen (danach neu starten)
}
