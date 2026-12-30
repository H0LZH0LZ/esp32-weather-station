# CLAUDE.md – esp32-weather-station

Wetterstation für das LILYGO T-Display-S3, Fork von sfrechette/weather-micro-station.

**Stand:** Alle sechs Schritte aus [`STARTAUFTRAG.md`](STARTAUFTRAG.md) gebaut (Version 0.12.0). Auswertung von Wetter und Radar
mit echten Antworten geprüft (26.12.2026, `bash tests/live.sh`; Radar bisher nur bei trockenem Wetter). Offen bis Version 1.0:
**Bestätigung am Board durch den Nutzer.** Danach den Hinweis „noch nicht getestet“ in beiden READMEs und
`web/project.html` ändern und die alte Vorlage (`src/`, `include/`, `docs/execution_flow.md`, `docs/images/`, `SECURITY_SETUP.md`,
`generate_callgraph.py`, `tools/trace_functions.h`, Umgebung `lilygo-t-display-s3`) löschen.
Den Auftrag vor der Arbeit lesen und diesen Stand nach jedem Schritt aktualisieren. Standard-Branch ist `master`,
nicht `main`; das gilt auch für den automatischen Bau.

## Aufbau
- `station/` – neue Firmware (Umgebung `t-display-s3`, Standard). `canvas`, `icons`, `format`, `views`, `moon`,
  `openmeteo`, `radar`, `inflate`, `map_data.h`, `sample`, `settings.h`, `rle.h` und `weather.h` kennen weder Arduino noch Display; nur `main.cpp`, `feed.*`, `net.*`, `web.*`, `state.*`, `log.*`, `button.*`, `board.h` und `lgfx_config.h` tun das.
- `web/index.html` (Einstellungsseite), `web/mock-api.js` (simuliertes Gerät), `web/project.html` (Projektseite),
  `web/display.js` und `emu/emu.cpp` (Anzeige als WebAssembly). Schnittstelle des Geräts: `station/web.h`.
  Danach immer `bash tools/build_web.sh`: erzeugt `station/webpage.h` (committen, der automatische Bau prüft das) und `site/`
  (nicht im Repository).
- `web/ewt/` – ESP Web Tools auf Deutsch, gebaut mit `tools/ewt-de/`, übernommen aus esp32-mini-cpu.
- `.github/workflows/web.yml` – prüft und baut jeden Push, veröffentlicht nur `master`. Version: zählt selbst, siehe unten.
- Neue Einstellung: Zeile in `PARAMS` (`station/settings.h`), Bedienelement mit gleichem Schlüssel in `web/index.html`.
- `src/`, `include/` – unveränderte Vorlage (Umgebung `lilygo-t-display-s3`, braucht `include/secrets.h`). Löschen, sobald
  die neue Firmware am Board bestätigt ist.
- `bash tests/run.sh` – Tests am PC, finden auch überlappende und hinausragende Texte.
  `bash tests/live.sh` prüft die Auswertung mit einer echten Antwort. `tests/data/` enthält nachgebaute (`tests/make_radar.py`).
- `node tests/test_web.js [Bilderordner]` – Projektseite, Demo und Einstellungsseite in Chromium: Handy/Desktop, hell/dunkel, beide Sprachen.
- `python3 tools/make_preview.py` – Bilder und GIF in `docs/img/`. `python3 tools/make_fonts.py` – Schriften neu erzeugen.

## Entscheidungen
- **LovyanGFX statt TFT_eSPI:** Gezeichnet wird mit eigenem Code in einen RGB565-Bildspeicher, die Bibliothek schiebt nur
  das fertige Bild aufs Display. LovyanGFX ist mit diesem Board bewährt und braucht keine Pin-Einstellungen über Build-Flags.
- **Schrift Raleway (SIL OFL)** auf Wunsch wie in der Weboberfläche, mit gleich hohen Ziffern (`lnum`) und vergrößertem
  Gradzeichen. Die Vorlage bettet Agency FB ein, eine kommerzielle Schrift. Nicht übernehmen.
- **Symbole selbst gezeichnet** (`icons.cpp`): Für die Symbole der Vorlage ist keine Herkunft angegeben. Nicht übernehmen.
- Intern immer °C, km/h, hPa, mm, UTC; umgerechnet wird erst beim Anzeigen.
- **Ruhiges Raster:** „Jetzt“ hat vier gleich breite Kacheln, daneben eine kleine Tabelle; „24 Stunden“ beschriftet nur
  Höchst- und Tiefstwert, Symbole alle vier Stunden. Weitere Ansichten im gleichen Raster, Kästen nur für Wichtiges.
- **„Jetzt“ ausgerichtet:** Symbol, Temperatur und Tabelle haben dieselbe Mitte (y = 72), die Tabelle steht bündig über der
  vierten Kachel. `Canvas::text` richtet nach dem ersten bzw. letzten sichtbaren Pixel aus.
- **Reihenfolge der Ansichten** (Wunsch des Nutzers): Jetzt, 24 Stunden, Regenradar, 7 Tage, Sonne und Mond. Sie steht in
  `VIEW_ORDER` (`station/views.h`) und `ORDER` (`web/index.html`); die Nummern der Ansichten bleiben fest, weil sie gespeichert sind.
- **Tasks:** Anzeige und Tasten auf Kern 1, WLAN mit Webserver und Abruf je ein Task auf Kern 0. Gemeinsame Daten nur als
  Kopie über `state::`, `feed::get`, `net::info`. `net::` sonst nur aus dem Netzwerk-Task aufrufen.
- Alle gespeicherten Orte werden geladen (höchstens 8 × 96 Abfragen am Tag), ein Ortswechsel wirkt dadurch sofort.
- Die Ortssuche läuft im Browser, nicht auf dem Gerät. Im Setup-WLAN fehlt dem Handy meist das Internet: erst WLAN, dann Ort.
- **Aktueller Standort:** Browser geben ihn nur an HTTPS-Seiten. In der Demo direkt, am Gerät (HTTP) über `web/locate.html`
  (veröffentlicht unter `standort/`), das mit `#ort=Breite,Länge` zurückspringt, aber nur zu Adressen im Heimnetz. Auf 0,01 Grad
  gerundet, den Namen vergibt der Nutzer (kein weiterer Dienst für die Rückwärtssuche).
- Änderungen über die Schnittstelle nur von der eigenen Seite (Prüfung des `Origin`-Kopfs). Kein Passwortschutz im Heimnetz.
- **Blättern** auf Projektseite und Einstellungsseite wie bei der Oszilloskop-Uhr: wischen, Punkte, Pfeile, Pfeiltasten, Maus. Das
  Gerät meldet die gezeigte Ansicht mit jedem Live-Bild (`X-View`), gewählt wird sie über `/api/view`.
- Windpfeil zeigt, wohin der Wind weht. Luftdruck gilt unter 1 hPa Änderung in 3 Stunden als gleichbleibend.
- Open-Meteo (geprüft in Dokumentation und Nutzungsbedingungen): ohne Schlüssel, nichtkommerziell, Daten CC BY 4.0 mit Link auf die
  Quelle, unter 10 000 Abfragen am Tag, CORS erlaubt (Abfragen aus der Demo also möglich).
  Der Link muss überall stehen, wo die Daten erscheinen: Weboberfläche, Projektseite, Demo und READMEs (Schritt 4 und 5).
- Es werden 49 Stunden geladen, die Ansicht zeigt 24 ab jetzt. So bleibt sie auch bei einer Störung gefüllt.
- **Regenradar: Bright Sky** (Radarkomposit RV des Deutschen Wetterdienstes, CC BY 4.0, ohne Schlüssel, laut Anbieter frei für alle
  Zwecke, CORS erlaubt). RainViewer schied aus: nur persönliche und Bildungsnutzung, keine Vorhersage mehr. Nur Deutschland und
  Umgebung; für andere Orte wird die Ansicht übersprungen. 1 Pixel = 1 km, Abruf alle 10 Minuten nur für den angezeigten Ort.
  Zwei Radarbilder zu je 1 MB im PSRAM (`feed.cpp`): eins wird gezeigt, eins geladen. Einzelne Pixel gelten als Störechos.
- Karte aus Natural Earth (gemeinfrei): `python3 tools/make_map.py` erzeugt `station/map_data.h`.
- ArduinoJson legt gleiche Texte nur einmal ab: Zeichenketten aus einem `JsonDocument` nie an Ort und Stelle verändern.
- Mondphase wird auf dem Gerät berechnet, sie fehlt in den Wetterdaten. Sichel wie auf der Nordhalbkugel.
- Sommerzeit: Open-Meteo liefert einen festen Versatz je Antwort. Stunden hinter einer Umstellung sind bis zum
  nächsten Abruf nach der Umstellung um eine Stunde verschoben beschriftet.

## Gemeinsamer Standard (gilt für alle meine ESP-Projekte)

### Hardware: LILYGO T-Display-S3
- ESP32-S3R8, 16 MB Flash, 8 MB PSRAM, 1,9"-LCD ST7789 mit 320×170 Pixeln am 8-Bit-Parallelbus. **Nicht** die AMOLED-, Pro- oder Long-Version.
- Pins:

| Funktion | GPIO |
|---|---|
| Daten D0 bis D7 | 39, 40, 41, 42, 45, 46, 47, 48 |
| WR / RD / DC / CS / RST | 8 / 9 / 7 / 6 / 5 |
| Hintergrundlicht | 38 |
| Display-Strom | 15, muss vor dem Start des Displays HIGH sein |
| Tasten | BOOT = 0, KEY = 14 |
| Akku-Messung | 4 |
| Touch (nur Touch-Version) | SDA 18, SCL 17, INT 16, RST 21 |

- Panel: Breite 170, Offset 35, Farben invertiert, Bustakt 20 MHz. Touch höchstens als Zugabe, alles muss mit den zwei Tasten gehen.

### Meine vorhandenen Projekte als Vorbild
Alle sind öffentlich. Bitte zuerst ansehen und bewährten Code aus den MIT-Projekten übernehmen, statt ihn neu zu erfinden:

| Repository | Was dort abzuschauen ist |
|---|---|
| `H0LZH0LZ/esp32-DigitalRain-Matrix` (MIT) | Schlankster Aufbau: Zeichencode ohne Hardware-Abhängigkeit, derselbe Code als WebAssembly (`emu/`, `tools/build_web.sh`), WLAN mit bis zu 8 Netzen (`FormulaRain/net.*`), Weboberfläche (`web/`, `FormulaRain/web.*`), Demo mit nachgebildeter Schnittstelle (`web/mock-api.js`), LovyanGFX-Konfiguration (`FormulaRain/board.h`, `lgfx_config.h`). Noch nicht am Board getestet. |
| `H0LZH0LZ/esp32-mini-cpu` (MIT) | GitHub Actions für Bau und Veröffentlichung (`.github/workflows/web-flasher.yml`), ESP Web Tools auf Deutsch (`tools/ewt-de/`, `web/ewt/`), Projektseite, Regeln in `CLAUDE.md` |
| `H0LZH0LZ/esp32-textdisplay` | Uhrzeit, Segmentschrift, Demo |
| `H0LZH0LZ/esp32-air-traffic-monitor` (**CC BY-NC-SA 4.0**) | Läuft auf dem Board. Vorbild für Aussehen, Bedienung, Weboberfläche und Projektseite, Protokoll, HTTPS mit Zertifikatsprüfung. **Nur ansehen, keinen Code kopieren:** Er baut auf FlightScnr auf und steht unter dessen Lizenz, die sich nicht mit MIT verträgt. |

Das neue Projekt bleibt trotzdem **eigenständig**: Übernommener Code wird hineinkopiert, es gibt keine Abhängigkeit von einem anderen Repository.

### Firmware
- PlatformIO mit Arduino, feste Versionen. Bewährt sind `espressif32@6.9.0` mit Board `lilygo-t-display-s3` und LovyanGFX 1.3.1.
- Zeichencode vom Rest trennen: Er schreibt in einen RGB565-Bildspeicher (320×170) und kennt weder WLAN noch Arduino. So laufen Board, PC-Tests und Browser-Demo mit demselben Code.
- Netzwerk und Zeichnen dürfen sich nicht blockieren, die Animation muss auch während einer Abfrage flüssig bleiben.
- Schriften mit Umlauten und geglätteten Kanten, nur mit freier Lizenz (z. B. SIL OFL).
- Einstellungen dauerhaft speichern (NVS). Keine Zugangsdaten im Quelltext.
- HTTPS-Zertifikate prüfen, nicht mit `setInsecure()` umgehen.

### Weboberfläche am Gerät
- Ohne bekanntes WLAN öffnet das Gerät ein Setup-WLAN mit Einrichtungsseite unter `http://192.168.4.1`. Bis zu 8 Netze speichern, das stärkste nehmen, Suche nach Netzen in Reichweite, optionales Passwort fürs Setup-WLAN.
- Im Heimnetz erreichbar unter einem Namen mit `.local`.
- Live-Bild des Displays, Status, Einstellungen (wirken sofort und werden gespeichert), Protokoll, Zurücksetzen.
- Zugangsdaten werden nie wieder angezeigt. Für Handys optimiert, Tippflächen mindestens 44 px.

### Projektseite (GitHub Pages)
- Adresse `https://h0lzh0lz.github.io/<repository>/`, gleicher Aufbau und gleiches Aussehen wie meine anderen Projektseiten (Code aus `esp32-mini-cpu`): Kopfleiste, Seitenmenü mit Sprache und Darstellung, aufklappbare Abschnitte, Kacheln, hell/dunkel/automatisch, Schrift Raleway.
- Abschnitte: Projekt, Links & Dokumente, Überblick, Hardware, Installation, Bedienung, Technik, Fehlersuche, Herkunft und Lizenzen.
- **Links & Dokumente** in fester Reihenfolge: Demo, GitHub, Schnellstart (PDF), „Installieren“ (Im Browser, Arduino IDE, PlatformIO), „Vorbilder und Quellen“. Die Demo steht nur dort als Kachel, kein eigener Knopf.
- **Schnellstart:** zweiseitige PDFs `docs/Schnellstart.pdf` und `docs/Quick-start.pdf`, Quelle `docs/schnellstart/`, Schrift Raleway. Ändern sich Bedienung oder Einstellungen: Texte dort anpassen und `node tools/make_schnellstart.js` laufen lassen.
- **Querformat ist Standard** (Wunsch des Nutzers): Grundeinstellung, Demo, Bilder und Anleitungen zeigen das Display quer, USB-Buchse rechts, KEY oben, BOOT unten.
- **Musterstandort ist München** (Wunsch des Nutzers): in allen Bildern, auf der Projektseite, im Schnellstart und als erster Ort der Demo.
- **Board in Demo und README:** Die Demo bekommt es über `web/board.css` (nur dort, nicht in der Firmware). README-Bilder liegen mit Board in `docs/readme/`: Bild in `docs/img/` ändern, dann `python3 tools/make_board_images.py`.
- **Menü der Einstellungsseite in allen Projekten gleich** (Wunsch des Nutzers, nur die Oszi-Uhr darf abweichen): Sprache, Darstellung, dann „Abschnitte“ mit dem Eigenen des Projekts, danach WLAN, Status, Protokoll, Zurücksetzen, zuletzt „Hilfe“ mit dem Link zur Projektseite.
- **WLAN in allen Projekten gleich:** bis zu 8 Netze, das stärkste zuerst; ist keins erreichbar, öffnet sich das Setup-WLAN von selbst (Passwort einstellbar, das Display zeigt es). Kein Neustart nach Änderungen.
- **Mehrere Boards im selben Netz nummerieren sich** (Wunsch des Nutzers). `names.h/.cpp` ist in allen Projekten dieselbe Datei: `<Name>-1.local`, `-2.local` …, auf `<Name>.local` hört das erste. Änderungen daran in alle Projekte übernehmen; der Test liegt in `esp32-DigitalRain-Matrix/tests/names/`.
- **Board zeichnen:** T-Display-S3 wie auf den Produktfotos: Platine schwarz, blau ist nur der Streifen am Display. Die Zeichnung steckt als SVG in `docs/schnellstart/*.html` und als CSS-Hintergrund der Anzeige auf der Projektseite, von dort kopieren.
- **Tasten am gezeichneten Board** (Wunsch des Nutzers): Auf Projektseite und Demo bedient man BOOT und KEY direkt am gemalten Board, darunter stehen nur zwei Textzeilen und keine Knöpfe. Das macht `tasten.js`, in allen Projekten dieselbe Datei; Änderungen in alle übernehmen. Auf dem Gerät selbst bleiben die Knöpfe, dort ist kein Board gezeichnet.
- **Schnellstart ohne Installationswege:** Schritt 1 verweist nur auf die Links der Projektseite.
- **Links**, die von der Seite wegführen, öffnen einen neuen Tab, Sprünge innerhalb der Seite nicht.
- **Drei Lademöglichkeiten** immer anbieten, in README und Projektseite: im Browser, Arduino IDE, PlatformIO.
- Das ZIP für die Arduino IDE baut `tools/make_arduino.py`. Der Code muss mit Arduino-Core 3.3.x **und** mit dem Core von PlatformIO laufen; GitHub Actions prüft beides.
- **Installation im Browser** mit ESP Web Tools. Bootloader, Partitionen, boot_app0 und Firmware getrennt schreiben (0x0, 0x8000, 0xE000, 0x10000), damit gespeicherte Einstellungen bei einem Update erhalten bleiben.

### Demo-Seite
- Unter `/demo/`: die echte Einstellungsseite des Geräts mit simuliertem Display und den Tasten BOOT und KEY, ohne Board nutzbar.
- Das Display läuft als WebAssembly aus dem unveränderten Zeichencode der Firmware (Zig: `pip install ziglang`, Ziel `wasm32-wasi`).

### Zwei Sprachen
- Deutsch und Englisch für Projektseite, Demo, Weboberfläche, Display-Texte und README (`README.md` und `README.en.md`, gegenseitig verlinkt).
- Umschaltbar im Menü, `?lang=de` und `?lang=en` in der Adresse erzwingen die Sprache. Jede inhaltliche Änderung in beiden Sprachen.
- Code-Kommentare und Commit-Texte auf Deutsch.

### Automatischer Bau und Tests
- GitHub Actions baut bei jedem Push auf `main` Firmware, Demo und Projektseite und veröffentlicht sie.
- Tests am PC ohne Hardware. Vorschaubilder und ein GIF für die README aus dem echten Zeichencode erzeugen.
- Die Webseiten in Chromium prüfen: Handy und Desktop, hell und dunkel, beide Sprachen, keine JavaScript-Fehler.

### Zusammenarbeit
- Antworte auf Deutsch und eher knapp.
- Kleine Schritte: nach jedem lauffähigen Stand committen und mir ein Bild oder die Demo zeigen.
- Ich teste selbst am Board. Schreibe **nie** „am Gerät getestet“, bevor ich es bestätigt habe.
- Dieser Standard kommt in die `CLAUDE.md` des Repositorys, damit er auch in späteren Sitzungen gilt.
- Lizenz MIT, sofern übernommener Code nichts anderes verlangt. Abschnitt „Herkunft und Lizenzen“ mit allen Vorbildern, Bibliotheken, Schriften und Datenquellen.
- Fertige, geprüfte Änderungen in diesem Repository ohne Rückfrage nach `master` pushen und damit veröffentlichen (Vorgabe des
  Nutzers vom 26.12.2026). Nur als Fast-Forward, nie mit Force-Push.
- Kleine Entscheidungen triffst du selbst und nennst sie kurz. Frage nur, wenn es ohne mich nicht weitergeht.


## Version (gilt für alle ESP-Projekte)
- **Vorne:** `0` = noch nie am Board getestet. Nach dem Test `1` = eigenes Projekt oder `2` = baut auf einem fremden Projekt auf. Umstellen nur, wenn der Nutzer den Test bestätigt hat, die beiden anderen Stellen bleiben dabei. Die Zahl fällt nie zurück, auch wenn später Ungetestetes dazukommt. **Dieses Projekt: `0`, nach dem Test `2`** (baut auf einem fremden Projekt auf).
- **Mitte:** größere Änderung, also etwas Neues, das man bemerkt (neuer Stil, neue Ansicht, neue Einstellung). Dafür in der Grundversion `FIRMWARE_VERSION` in `station/config.h` die mittlere Stelle um eins erhöhen und die letzte auf `0` setzen. Mehrere Neuerungen, die zusammen hochgeladen werden, zählen einmal.
- **Hinten:** kleinere Änderung (Fehler, Aussehen, Texte). `tools/version.py` zählt sie mit jedem Commit an Code oder Webseite selbst hoch. **Nicht von Hand erhöhen.**
- Im Zweifel ist es eine kleinere Änderung.
- **Nummer sichtbar** (Wunsch des Nutzers): Jede Firmware zeigt ihre Nummer an, auf der Webseite des Geräts unter „Status“ und auf dem Display in der WLAN-Info oder beim Einschalten. Immer `FIRMWARE_VERSION` benutzen, nie eine Zahl von Hand eintragen.
- Commits des automatischen Baus enthalten „neu gebaut“ und zählen nicht. Diese Worte sonst in keiner Commit-Nachricht verwenden.
