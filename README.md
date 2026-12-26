# Wetterstation

🇩🇪 **Deutsch** · 🇬🇧 [English](README.en.md)

Wetter und Vorhersage auf dem **LILYGO T-Display-S3** (ESP32-S3): fünf Ansichten, bis zu acht Orte,
eingerichtet im Browser. Die Daten kommen von [Open-Meteo](https://open-meteo.com/), ohne API-Schlüssel und ohne Konto.

<p align="center"><img src="docs/img/vorschau.gif" width="480" alt="Die Ansichten der Wetterstation"></p>

**Projektseite** mit Demo und Installation im Browser: <https://h0lzh0lz.github.io/esp32-weather-station/>

| Jetzt | 24 Stunden |
|:---:|:---:|
| <img src="docs/img/jetzt.png" width="320" alt="Jetzt"> | <img src="docs/img/24-stunden.png" width="320" alt="24 Stunden"> |
| **7 Tage** | **Sonne und Mond** |
| <img src="docs/img/tage.png" width="320" alt="7 Tage"> | <img src="docs/img/sonne-und-mond.png" width="320" alt="Sonne und Mond"> |
| **Regenradar** (Deutschland und Umgebung) | |
| <img src="docs/img/regenradar.png" width="320" alt="Regenradar"> | |

Alle Bilder zeigen Beispielwetter, gezeichnet vom Code der Firmware.

> **Stand:** Firmware, Anzeige und Seiten sind am PC und im Browser geprüft, aber noch nicht auf einem
> echten T-Display-S3 getestet.

## Installieren

- **Im Browser:** [Projektseite](https://h0lzh0lz.github.io/esp32-weather-station/#installation) in Chrome oder Edge am
  Computer öffnen, *Firmware installieren*. Bei einem Update *Gerät löschen* nicht ankreuzen, dann bleiben die Einstellungen erhalten.
- **PlatformIO:** `pio run -t upload`

Unterstützt wird nur das T-Display-S3 mit 1,9″-LCD (ST7789), nicht die AMOLED-, Pro- oder Long-Version.

## Einrichten

1. Handy mit dem WLAN **Weather-Station** verbinden (ohne Passwort).
2. `http://192.168.4.1` öffnen, unter **WLAN** das eigene Netz eintragen.
3. Zurück im Heimnetz `http://weather-station.local` öffnen und unter **Orte** den Ort suchen oder den aktuellen Standort verwenden.

## Bedienung

| Taste | Kurz | Lang (0,7 s) |
|---|---|---|
| BOOT | nächste Ansicht | WLAN-Info, Setup-WLAN öffnen |
| KEY | nächster gespeicherter Ort | Helligkeit |

Auf der Einstellungsseite: Orte, Ansichten und automatischer Wechsel, Einheiten (°C/°F, km/h, m/s, mph, 12/24 Stunden),
dunkel, hell oder nach Sonnenstand, Helligkeit, Nachtabsenkung, bis zu 8 WLANs, Live-Bild (wischen wechselt die Ansicht), Status, Protokoll, Zurücksetzen.
[Demo ohne Board](https://h0lzh0lz.github.io/esp32-weather-station/demo/)

Die Seite hat kein eigenes Passwort: Wer im selben WLAN ist, kann die Anzeige verstellen.

## Entwickeln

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
