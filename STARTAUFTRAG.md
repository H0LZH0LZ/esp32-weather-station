# Startauftrag: Wetterstation (Fork von `weather-micro-station`)

Baue mit mir die [Weather Micro Station](https://github.com/sfrechette/weather-micro-station) von sfrechette zu einer Wetterstation nach meinem Standard aus. Sie läuft auf dem **LILYGO T-Display-S3**.

**Repository:** `H0LZH0LZ/esp32-weather-station`, ein öffentlicher **Fork** der Vorlage (Standard-Branch: `master`)

## Schon entschieden
- Fork statt Neubau: Die Vorlage hat eine MIT-Lizenz und ist für genau dieses Board gebaut. Lizenztext und Urhebervermerk bleiben erhalten.
- Eigenständiges Projekt, ohne Verbindung zu den anderen neuen Projekten.
- Datenquelle wird Open-Meteo statt OpenWeatherMap, damit niemand einen API-Schlüssel braucht.

## Was die Vorlage mitbringt
- PlatformIO, `espressif32@6.8.1`, TFT_eSPI 2.5.43, ArduinoJson 7.1.0, ESP32Time 2.0.6
- `src/weather_api.*` (Abruf), `src/weather_display.*` (Anzeige), `src/weather_data.h`, `src/config.h`, Symbole als RGB565 in `include/weather_icons.h`
- Abruf alle 3 Minuten, Laufzeile mit 40 Bildern pro Sekunde, Helligkeit per Taste

**Schwächen:** WLAN, Schlüssel und Ort stehen in `secrets.h` im Quelltext, nur aktuelles Wetter ohne Vorhersage, keine Weboberfläche, keine Projektseite, nur Englisch.

Prüfe zuerst, ob der Umbau der Anzeige auf hardwareunabhängigen Zeichencode (für Demo und Tests nötig) mit TFT_eSPI sinnvoll geht oder ob wir auf LovyanGFX umsteigen. Nenne mir kurz deine Entscheidung. Prüfe auch Herkunft und Lizenz der Wettersymbole und Schriften, notfalls eigene Symbole zeichnen.

## Ansichten

| Ansicht | Inhalt |
|---|---|
| **Jetzt** | Temperatur, gefühlte Temperatur, Symbol, Wind, Luftfeuchte, Luftdruck mit Tendenz, Regenwahrscheinlichkeit |
| **24 Stunden** | Temperaturkurve mit Regenbalken |
| **Tage** | fünf bis sieben Tage mit Symbol, Höchst- und Tiefstwert, Regen |
| **Sonne und Mond** | Auf- und Untergang, Tageslänge, Mondphase |
| **Regenradar** (später) | Karte um den Standort, eventuell im Stil alter Phosphor-Bildschirme |

Symbole dürfen dezent animiert sein (Regen, Schnee, Wolken, Blitz).

## Datenquelle
- **Open-Meteo:** Vorhersage unter `api.open-meteo.com/v1/forecast`, Ortssuche unter `geocoding-api.open-meteo.com/v1/search`. Nach meinem Stand ohne Schlüssel und für nichtkommerzielle Nutzung kostenlos, mit Nennung der Quelle. Bitte Bedingungen und Felder in der aktuellen Dokumentation prüfen.
- Abruf etwa alle 15 Minuten genügt. Bei Störung die letzten Werte mit ihrem Alter zeigen.
- **Regenradar:** Quelle ist noch offen. Kandidaten sind RainViewer und der Deutsche Wetterdienst, Bedingungen und Datenmenge vorher prüfen. Als Idee dient der [Rain Mode](https://github.com/simon-marshall/cheap-yellow-display-current-rain-mode) für Großbritannien. Dort habe ich keine Lizenz gefunden, also keinen Code übernehmen.
- **Netzwerk der Umgebung:** `api.open-meteo.com` war in meiner bisherigen Umgebung nicht freigegeben, `geocoding-api.open-meteo.com` schon. Beantrage die Freigabe, sobald du sie brauchst. Bis dahin mit gekennzeichneten Beispieldaten arbeiten.

## Bedienung (Vorschlag)

| Taste | kurz | lang |
|---|---|---|
| BOOT | nächste Ansicht | WLAN-Info anzeigen, Setup-WLAN öffnen |
| KEY | nächster gespeicherter Ort | Helligkeit |

## Einstellungen im Browser
- Orte suchen und mehrere speichern
- Ansichten an/aus, automatischer Wechsel
- Einheiten (°C/°F, km/h, m/s, mph, hPa), 12/24 Stunden
- Hell, dunkel oder nach Sonnenstand, Helligkeit, Nachtabsenkung
- Name im Netz: `weather-station.local`

## Demo
Beispielwetter zum Durchschalten: Sonne, Wolken, Regen, Schnee, Gewitter, Nebel, Tag und Nacht. Dazu möglichst echte Werte für einen gesuchten Ort, falls Open-Meteo Abfragen aus dem Browser zulässt.

## Reihenfolge
1. Vorhandene Projekte und die Vorlage ansehen, `CLAUDE.md` anlegen, Vorlage unverändert bauen.
2. Neue Anzeige mit Beispieldaten entwerfen. Mir „Jetzt“ und „24 Stunden“ zeigen.
3. Auf Open-Meteo umstellen, mit Tests für die Auswertung.
4. WLAN-Einrichtung, Ortssuche und Weboberfläche statt `secrets.h`.
5. Projektseite, Demo, READMEs, automatischer Bau. Danach teste ich am Board.
6. Regenradar als eigener späterer Schritt.

**Fertig ist Version 1**, wenn die ersten vier Ansichten mit echten Daten laufen, kein Schlüssel nötig ist, sich die Firmware über die Projektseite installieren lässt und alles in beiden Sprachen vorliegt.

**Beginne jetzt mit Schritt 1 und 2.**
