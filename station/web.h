// Einstellungsseite des Geräts (webpage.h) und ihre Schnittstelle, in einem eigenen Task zusammen
// mit dem WLAN, damit langsame Verbindungen die Anzeige nicht aufhalten. Gerüst aus esp32-DigitalRain-Matrix (MIT).
//
//   GET  /api/config         {"p":{"lang":[Wert,min,max,Standard],…},"places":[{"name","lat","lon"}],"cur":0}
//   POST /api/config         geänderte Einstellungen, z. B. theme=2&bright=60
//   POST /api/defaults       Einstellungen auf Standard (Orte, WLAN und Sprache bleiben)
//   POST /api/place          name, lat, lon: Ort speichern und anzeigen
//   POST /api/place/select   i
//   POST /api/place/delete   i
//   POST /api/button         k=boot | key, long=1: wie ein Tastendruck am Board
//   POST /api/view           v=0…: diese Ansicht zeigen
//   POST /api/refresh        Wetter sofort neu laden
//   GET  /api/screen         Bild des Displays, 320x170, siehe rle.h. Kopfzeile X-View: gezeigte Ansicht
//                            (-1 = Hinweis oder WLAN-Info) und wählbare Ansichten als Bitmaske, z. B. "2/31"
//   GET  /api/status         WLAN, Wetter, Bildrate, Speicher
//   GET  /api/log            letzte Meldungen: {"log":[[Unixzeit oder 0, Laufzeit in s, Text],…]}
//   GET  /api/scan           Netzsuche starten bzw. mit ?poll Ergebnis abholen
//   POST /api/wifi           ssid, pw: Netz speichern und verbinden
//   POST /api/wifi/delete    ssid
//   POST /api/appass         pw: Passwort des Setup-WLANs, leer = offen
//   POST /api/reset          Werkszustand: alles löschen und neu starten
#pragma once
#include <stdint.h>

namespace web {
void begin();                               // startet den Task, danach läuft auch das WLAN

// Verbindung zur Anzeige (Aufruf aus der Hauptschleife)
enum class Press : uint8_t { None, Boot, Key, BootLong, KeyLong };
Press takePress();
int   takeView();                           // im Browser gewählte Ansicht, -1 = keine
void  offerFrame(const uint16_t* frame, int view, int views);   // nach jedem Bild; kopiert nur, wenn der Browser eines will
void  setFps(float fps);
}
