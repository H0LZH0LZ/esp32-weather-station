// Wetterstation für das LILYGO T-Display-S3 mit Vorhersage von Open-Meteo.
//
//   Anzeige, ohne Hardware:  views icons canvas format moon openmeteo radar settings.h weather.h
//   Gerät:                   feed (Abruf)  net (WLAN)  web (Einstellungsseite)  state (Speicher)  log  button
//
// Tasks: Anzeige und Tasten in loop() auf Kern 1; WLAN mit Webserver und der Abruf auf Kern 0.
//
// BOOT kurz: nächste Ansicht             · lang: WLAN-Info anzeigen, Setup-WLAN öffnen
// KEY  kurz: nächster gespeicherter Ort  · lang: Helligkeit
#include <Arduino.h>
#include "button.h"
#include "config.h"
#include "feed.h"
#include "lgfx_config.h"
#include "log.h"
#include "net.h"
#include "state.h"
#include "views.h"
#include "web.h"

static LGFX      lcd;
static Button    bootButton(board::BTN_BOOT);
static Button    keyButton(board::BTN_KEY);
static uint16_t* frame = nullptr;
static int       view = 0;
static uint32_t  viewSince = 0, infoUntil = 0, wakeUntil = 0;   // 0 = nicht aktiv
static bool      dimmed = false;
static int       shownView = -1;           // -1: Hinweis oder WLAN-Info

static bool active(uint32_t until, uint32_t now) { return until && int32_t(until - now) > 0; }

static void nextBrightness(int current) {
  int next = BRIGHTNESS[0];
  for (int b : BRIGHTNESS) if (b < current) { next = b; break; }
  state::set(P_BRIGHT, next);
}

static bool hasRadar(const state::Data& d) {
  const Place& p = d.places.list[d.places.current];
  return d.places.count && radar::covers(p.lat, p.lon);
}

// Wählbare Ansichten, ein Bit je Ansicht
static int selectable(const state::Data& d) {
  const int views = d.set[P_VIEWS];
  return hasRadar(d) ? views : views & ~(1 << int(View::Radar));
}

static void buttons(uint32_t now, const state::Data& d) {
  ButtonEvent boot = bootButton.poll(now), key = keyButton.poll(now);
  if (dimmed && !active(wakeUntil, now) && (boot != ButtonEvent::None || key != ButtonEvent::None)) {
    wakeUntil = (now + WAKE_MS) | 1;      // nachts weckt der erste Druck nur das Display
    return;
  }
  if (boot != ButtonEvent::None || key != ButtonEvent::None) wakeUntil = (now + WAKE_MS) | 1;
  switch (web::takePress()) {
    case web::Press::Boot: boot = ButtonEvent::Short; break;
    case web::Press::Key:  key = ButtonEvent::Short; break;
    case web::Press::BootLong: boot = ButtonEvent::Long; break;
    case web::Press::KeyLong:  key = ButtonEvent::Long; break;
    default: break;
  }
  const int wanted = web::takeView();       // im Browser gewischt
  if (wanted >= 0 && selectable(d) >> wanted & 1) {
    view = wanted;
    viewSince = now;
    infoUntil = 0;
  }
  if (boot == ButtonEvent::Short) {
    if (active(infoUntil, now)) infoUntil = 0;   // erst die Info schließen
    else { view = d.set.nextView(view, hasRadar(d)); viewSince = now; }
  } else if (boot != ButtonEvent::None) {
    net::requestAp();
    infoUntil = (now + INFO_MS) | 1;
  }
  if (key == ButtonEvent::Short) state::nextPlace();
  else if (key != ButtonEvent::None) nextBrightness(d.set[P_BRIGHT]);
}

static void draw(Canvas& c, const state::Data& d, uint32_t now) {
  static Weather weather;
  const NetInfo info = net::info();
  const int64_t utc = time(nullptr);
  char error[96] = "";
  feed::State s = feed::State::Waiting;
  if (d.places.count) s = feed::get(d.places.list[d.places.current], weather, error, sizeof error);
  else weather = Weather();
  const Options o = d.set.options(weather, utc);
  const bool de = o.lang == Lang::De;

  // Helligkeit; ohne Wetter ist die Ortszeit unbekannt, dann bleibt es hell
  dimmed = weather.updated && d.set.nightAt(int((utc + weather.utcOffset) / 3600 % 24));
  const int percent = dimmed && !active(wakeUntil, now) ? min(d.set[P_NIGHT_BRIGHT], d.set[P_BRIGHT]) : d.set[P_BRIGHT];
  static int shown = -1;
  if (percent != shown) lcd.setBrightness(255 * (shown = percent) / 100);

  shownView = -1;
  const bool wifiHelp = info.ap && !info.online;           // Ersteinrichtung oder kein Netz erreichbar
  if (active(infoUntil, now) || (wifiHelp && !weather.updated)) {
    renderInfo(c, o, info);
  } else if (weather.updated) {
    const bool covered = hasRadar(d);
    // Radar wird übersprungen, wenn der Ort außerhalb liegt
    if (!d.set.hasView(view) || (view == int(View::Radar) && !covered) || (d.set[P_AUTO] && now - viewSince >= d.set[P_AUTO] * 1000u)) {
      view = d.set.nextView(view, covered);
      viewSince = now;
    }
    char radarError[96] = "";
    RadarInfo radar;
    radar.covered = covered;
    radar.error = radarError;
    if (view == int(View::Radar) && covered) radar.data = feed::radarFor(d.places.list[d.places.current], radarError, sizeof radarError);
    render(c, View(view), weather, o, utc, now, radar);
    shownView = view;
  } else if (!info.online) {
    renderMessage(c, o, de ? "Verbinde mit WLAN …" : "Connecting to Wi-Fi …", "");
  } else if (!d.places.count) {
    char url[64];
    snprintf(url, sizeof url, "http://%s.local   %s", info.host, info.ip);
    renderMessage(c, o, de ? "Jetzt im Browser einen Ort wählen" : "Now choose a place in the browser", url);
  } else if (s == feed::State::Error) {
    renderMessage(c, o, de ? "Kein Wetter, neuer Versuch folgt" : "No weather, will retry", error);
  } else {
    renderMessage(c, o, s == feed::State::Clock ? (de ? "Hole Uhrzeit …" : "Getting time …") : (de ? "Lade Wetter …" : "Loading weather …"), "");
  }
}

void setup() {
  Serial.begin(115200);
  pinMode(board::LCD_POWER, OUTPUT);      // Display-Versorgung einschalten
  digitalWrite(board::LCD_POWER, HIGH);
  logbuf::begin();
  state::begin();
  lcd.init();
  lcd.fillScreen(TFT_BLACK);

  // 106 KB im internen RAM, deutlich schneller als PSRAM. Vor dem WLAN reservieren
  frame = static_cast<uint16_t*>(heap_caps_malloc(Canvas::W * Canvas::H * 2, MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT));
  if (!frame) frame = static_cast<uint16_t*>(heap_caps_malloc(Canvas::W * Canvas::H * 2, MALLOC_CAP_SPIRAM));
  bootButton.begin();
  keyButton.begin();
  logbuf::add("Wetterstation " FIRMWARE_VERSION);
  web::begin();
  feed::begin();
}

void loop() {
  const uint32_t now = millis();
  const state::Data d = state::get();
  buttons(now, d);

  static uint32_t lastFrame = 0, frames = 0, since = 0;
  if (!frame || now - lastFrame < FRAME_MS) { delay(1); return; }
  lastFrame = now;
  static int flip = -1;
  if (flip != d.set[P_FLIP]) lcd.setRotation((flip = d.set[P_FLIP]) ? 3 : 1);
  Canvas canvas(frame);
  draw(canvas, d, now);
  lcd.pushImage(0, 0, Canvas::W, Canvas::H, reinterpret_cast<const lgfx::rgb565_t*>(frame));
  web::offerFrame(frame, shownView, selectable(d));

  frames++;
  if (now - since >= 5000) {
    web::setFps(frames * 1000.0f / (now - since));
    frames = 0;
    since  = now;
  }
}
