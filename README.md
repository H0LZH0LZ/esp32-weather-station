# Wetterstation

🇩🇪 **Deutsch** · 🇬🇧 [English](README.en.md)

Wetter und Vorhersage auf dem **LILYGO T-Display-S3** (ESP32-S3): fünf Ansichten, bis zu acht Orte,
eingerichtet im Browser. Die Daten kommen von [Open-Meteo](https://open-meteo.com/), ohne API-Schlüssel und ohne Konto.

<p align="center"><img src="docs/readme/vorschau.gif" width="560" alt="Die Ansichten der Wetterstation"></p>

**[Projektseite mit Installation im Browser](https://h0lzh0lz.github.io/esp32-weather-station/?lang=de)** · **[Demo](https://h0lzh0lz.github.io/esp32-weather-station/demo/?lang=de)**

> **Stand:** Firmware, Anzeige und Seiten sind am PC geprüft, aber noch nicht am Board getestet.

## Funktionen

| Jetzt | 24 Stunden |
|:---:|:---:|
| <img src="docs/readme/jetzt.png" width="400" alt="Jetzt"> | <img src="docs/readme/24-stunden.png" width="400" alt="24 Stunden"> |
| **Regenradar** (Deutschland und Umgebung) | **7 Tage** |
| <img src="docs/readme/regenradar.png" width="400" alt="Regenradar"> | <img src="docs/readme/tage.png" width="400" alt="7 Tage"> |
| **Sonne und Mond** | |
| <img src="docs/readme/sonne-und-mond.png" width="400" alt="Sonne und Mond"> | |

Alle Bilder zeigen Beispielwetter, gezeichnet vom Code der Firmware.

## Installation

**Schnellstart:** zwei Seiten zum Ausdrucken, [Deutsch](docs/Schnellstart.pdf) und [Englisch](docs/Quick-start.pdf)

- **Im Browser (am einfachsten):** [Projektseite](https://h0lzh0lz.github.io/esp32-weather-station/?lang=de#installation) in Chrome oder Edge am PC öffnen, Board anschließen, „Firmware installieren“. Bei einem Update das Löschen nicht ankreuzen, dann bleiben die Einstellungen erhalten.
- **Arduino IDE:** [WeatherStation.zip](https://h0lzh0lz.github.io/esp32-weather-station/arduino/WeatherStation.zip) entpacken, `WeatherStation/WeatherStation.ino` öffnen. Im Boardverwalter „esp32 by Espressif“ installieren (geprüft mit 3.3.12), im Bibliotheksverwalter *LovyanGFX* 1.3.1 und *ArduinoJson* 7.4.2. Board *LilyGo T-Display-S3*, *USB CDC On Boot*: *Enabled*, hochladen.
- **PlatformIO:** Repository klonen, dann `pio run -t upload`.

Board nicht erkannt? `BOOT` halten, `RST` drücken, `BOOT` loslassen und neu versuchen.

Unterstützt wird nur das T-Display-S3 mit 1,9″-LCD (ST7789), nicht die AMOLED-, Pro- oder Long-Version.

### Einrichten

1. Handy mit dem WLAN **Weather-Station** verbinden (ohne Passwort).
2. `http://192.168.4.1` öffnen, unter **WLAN** das eigene Netz eintragen.
3. Zurück im Heimnetz `http://weather-station.local` öffnen und unter **Orte** den Ort suchen oder den aktuellen Standort verwenden.

## Bedienung

| Taste | Kurz | Lang (0,7 s) |
|---|---|---|
| BOOT | nächste Ansicht | WLAN-Info, Setup-WLAN öffnen |
| KEY | nächster gespeicherter Ort | Helligkeit |

### Einstellungen im Browser

Im Heimnetz unter `http://weather-station.local`, im Setup-WLAN unter `http://192.168.4.1`. Ohne Board kannst du alles in der [Demo](https://h0lzh0lz.github.io/esp32-weather-station/demo/?lang=de) ausprobieren. Mehrere Boards im selben Netz nummerieren sich selbst: Das erste heißt `weather-station-1.local`, das zweite `weather-station-2.local`. Auf `weather-station.local` hört das erste.

| Einstellung | Bedeutung | Standard |
|---|---|---|
| Orte | bis zu acht, Suche nach Name oder Postleitzahl | keiner |
| Ansichten | Jetzt, 24 Stunden, Regenradar, 7 Tage, Sonne und Mond, einzeln an oder aus | alle |
| Automatisch wechseln | nächste Ansicht nach bis zu 120 Sekunden | aus |
| Temperatur | °C oder °F | °C |
| Wind | km/h, m/s oder mph | km/h |
| Uhrzeit | 24 oder 12 Stunden | 24 Stunden |
| Farben | dunkel, hell oder nach Sonnenstand (tags hell, nachts dunkel) | dunkel |
| Helligkeit | 5 bis 100 %; am Board mit KEY in vier Stufen: 100, 55, 25, 8 % | 100 % |
| Nachts dunkler | mit Beginn, Ende und Helligkeit (0 = Display aus). Ein Tastendruck macht es für 15 Sekunden hell | ein; 22 bis 6 Uhr, 15 % |
| Bild um 180° drehen | für die USB-Buchse auf der anderen Seite | aus |
| Sprache | Deutsch oder Englisch, wechselt mit der Sprache der Seite | Deutsch |

Oben zeigt die Seite ein Live-Bild des Displays, Wischen wechselt die Ansicht. Jede Änderung wirkt sofort und bleibt gespeichert. „Einstellungen auf Standard“ lässt Orte, WLAN und Sprache stehen, „Alles löschen“ nicht.

**WLAN:** Bis zu 8 Netze lassen sich speichern, das Board nimmt das stärkste. Der ESP32 kann nur 2,4 GHz. Für das Setup-WLAN kannst du ein Passwort festlegen (8 bis 63 Zeichen). Vergessen? `BOOT` lang drücken, das Display zeigt es an.

**Sicherheit:** Die Seite hat kein eigenes Passwort: Wer im selben WLAN ist, kann die Einstellungen ändern. Gespeicherte WLAN-Passwörter zeigt sie nie an.

## Hardware

Gebraucht wird nur das [LILYGO T-Display-S3](https://github.com/Xinyuan-LilyGO/T-Display-S3) und ein USB-C-Datenkabel, zu verdrahten ist nichts. **Nicht geeignet** sind die Versionen AMOLED, Pro und Long, sie haben andere Displays. Die Touch-Version sollte gehen, der Touchscreen wird aber nicht benutzt.

| | |
|---|---|
| Chip | ESP32-S3R8, 16 MB Flash, 8 MB PSRAM |
| Display | 1,9″-LCD, ST7789, 320 × 170 Pixel, 8-Bit-Parallelbus |
| Daten D0 bis D7 | GPIO 39, 40, 41, 42, 45, 46, 47, 48 |
| WR / RD / DC / CS / RST | GPIO 8 / 9 / 7 / 6 / 5 |
| Hintergrundlicht / Display-Strom | GPIO 38 / 15 |
| Tasten BOOT / KEY | GPIO 0 / 14 |

## Technik

- **Ein Zeichencode für alles:** Die Anzeige entsteht in einem Bildspeicher und weiß nichts vom Display. Darum läuft auf dem Board, in den Tests am PC und auf der Projektseite (als WebAssembly) derselbe Code.
- **Flüssig trotz Abruf:** WLAN, Webserver und Abruf laufen getrennt von der Anzeige auf dem zweiten Prozessorkern.
- **Wetterdaten:** [Open-Meteo](https://open-meteo.com/), alle 15 Minuten für jeden gespeicherten Ort, verschlüsselt und mit geprüftem Zertifikat. Bei Fehlern wächst der Abstand bis zum nächsten Versuch von 30 Sekunden auf 15 Minuten.
- **Regenradar:** Daten vom [Deutschen Wetterdienst](https://www.dwd.de/) über [Bright Sky](https://brightsky.dev/), alle 10 Minuten für den angezeigten Ort, nur wenn die Ansicht eingeschaltet ist.
- **Datenschutz:** Das Gerät schickt nur Koordinaten an Open-Meteo und den Kartenausschnitt an Bright Sky und fragt die Uhrzeit bei `pool.ntp.org` und `time.google.com` ab. Die Ortssuche läuft in deinem Browser.
- **Mondphase:** auf dem Gerät berechnet.

## Fehlersuche

| Problem | Abhilfe |
|---|---|
| Board wird beim Installieren nicht gefunden | Datenkabel verwenden (viele USB-C-Kabel laden nur). Sonst `BOOT` halten, `RST` drücken, `BOOT` loslassen und neu versuchen. |
| `weather-station.local` geht nicht | `BOOT` lang drücken und die angezeigte IP-Adresse benutzen. Manche Router und Gastnetze lassen `.local`-Namen nicht durch. |
| Ortssuche meldet kein Internet | Im Setup-WLAN hat das Handy meist kein Internet. Erst das WLAN einrichten, dann im Heimnetz den Ort suchen. |
| Setup-WLAN erscheint wieder | Kein gespeichertes Netz ist erreichbar. Der ESP32 kann nur 2,4 GHz. |
| „Kein Wetter“ oder altes Alter in der Kopfzeile | Unter **Status** und **Protokoll** steht der Grund. „Daily API request limit exceeded“ heißt, dass über deine Internetadresse zu viele Abfragen liefen; am nächsten Tag geht es wieder. |
| Passwort des Setup-WLANs vergessen | `BOOT` lang drücken, das Display zeigt es an. |
| Display bleibt nachts dunkel | Eine Taste drücken. Unter **Display** lässt sich die Nachtabsenkung ändern. |

## Selbst bauen

```bash
pip install platformio ziglang pillow fonttools
pio run                           # Firmware
bash tests/run.sh                 # Auswertung, Regeln und Layout am PC
bash tests/live.sh                # Auswertung mit einer echten Antwort von Open-Meteo
bash tools/build_web.sh           # nach Änderungen an web/ oder der Anzeige
node tests/test_web.js            # Seiten in Chromium (npm install playwright)
python3 tools/make_preview.py     # Bilder dieser README
```

| Pfad | Inhalt |
|---|---|
| `station/` | Firmware: `views` Ansichten, `icons` Wettersymbole, `canvas` Zeichenfläche, `openmeteo` und `radar` Auswertung, `feed` Abruf, `net` WLAN, `web` Schnittstelle, `settings.h` Einstellungen |
| `web/` | Einstellungsseite, simuliertes Gerät für die Demo, Projektseite, ESP Web Tools |
| `emu/` | bindet die Anzeige als WebAssembly an die Seiten an |
| `tests/`, `tools/` | Tests, Schriften, Bilder, Bau der Seiten |
| `src/`, `include/`, `docs/execution_flow.md`, `SECURITY_SETUP.md` | die ursprüngliche Weather Micro Station, unverändert; entfällt später |

GitHub Actions prüft und baut bei jedem Push und veröffentlicht `master` auf der Projektseite.

### Version

Die erste Stelle zeigt den Stand: `0` noch nicht am Board getestet, `1` getestet, `2` getestet und auf einem fremden Projekt aufgebaut. Die mittlere zählt größere Änderungen, die letzte kleinere. Diese zählt von selbst: Jeder Commit mit einer Änderung an Code oder Webseite erhöht sie um eins, reine Text- und Doku-Änderungen nicht. Für eine größere Änderung setzt man die Grundversion `FIRMWARE_VERSION` in `station/config.h` von Hand, zum Beispiel auf `1.3.0`. `python3 tools/version.py` zeigt die aktuelle Nummer. Auf dem Gerät steht sie unter „Status“ auf der Einstellungsseite und in der WLAN-Info auf dem Display (`BOOT` lang).

## Herkunft und Lizenzen

[MIT-Lizenz](LICENSE). Fork der [Weather Micro Station](https://github.com/sfrechette/weather-micro-station) von
Stéphane Fréchette (MIT).

- Wetterdaten: [Open-Meteo.com](https://open-meteo.com/), [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/),
  kostenlos für nichtkommerzielle Nutzung. 
  Radar: [Deutscher Wetterdienst](https://www.dwd.de/) über [Bright Sky](https://brightsky.dev/), CC BY 4.0, bearbeitet.
  Karte: [Natural Earth](https://www.naturalearthdata.com/) (gemeinfrei). Ortsdaten: [GeoNames](https://www.geonames.org/) (CC BY).
- Code aus [esp32-DigitalRain-Matrix](https://github.com/H0LZH0LZ/esp32-DigitalRain-Matrix) und
  [esp32-mini-cpu](https://github.com/H0LZH0LZ/esp32-mini-cpu) (beide MIT)
- [LovyanGFX](https://github.com/lovyan03/LovyanGFX) (FreeBSD), [ArduinoJson](https://github.com/bblanchon/ArduinoJson) (MIT),
  [Arduino-ESP32](https://github.com/espressif/arduino-esp32) (LGPL 2.1)
- Schrift: [Raleway](https://github.com/impallari/Raleway) (SIL OFL 1.1). Wettersymbole: eigene Entwürfe.
- Installation im Browser: [ESP Web Tools](https://github.com/esphome/esp-web-tools) (Apache 2.0), mit deutschen Texten
