// WLAN, aus esp32-DigitalRain-Matrix (MIT): verbindet sich mit dem stärksten gespeicherten Netz
// (bis zu 8). Klappt keins, öffnet das Board das Setup-WLAN.
// Alle Funktionen gehören dem Netzwerk-Task; nur was unten so markiert ist, darf jeder Task aufrufen.
#pragma once
#include <Arduino.h>
#include "views.h"

namespace net {
constexpr int MAX_NETS = 8;

void begin();
void loop(uint32_t now);

// aus jedem Task:
bool    online();                // im Heimnetz
NetInfo info();                  // Kopie für die Anzeige
void    requestAp();             // Setup-WLAN für 5 Minuten zusätzlich öffnen

// nur im Netzwerk-Task:
bool   apOn();                   // Setup-WLAN läuft
String apPass();                 // leer = offen
bool   setApPass(const String& pw);
void   erase();                  // alle Zugangsdaten löschen

int    count();
String ssid(int i);
bool   validNet(const String& ssid, const String& pw);
bool   add(const String& ssid, const String& pw);   // false = Liste voll
bool   remove(const String& ssid);
void   reconnect();

struct Found { String ssid; int rssi; bool open; };
void         startScan();
bool         scanning();
int          foundCount();
const Found& found(int i);
}
