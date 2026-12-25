// Wetterstation für das LILYGO T-Display-S3. Zwischenstand: neue Anzeige mit Beispieldaten,
// noch ohne WLAN.
//
//   views.*   Ansichten           icons.*   Wettersymbole      canvas.*  Zeichenfläche
//   format.*  Texte, Einheiten    sample.*  Beispielwetter     weather.h Wetterdaten
//
// BOOT kurz: nächste Ansicht
// KEY  kurz: nächstes Beispielwetter (später: nächster Ort) · lang: Helligkeit
#include <Arduino.h>
#include "button.h"
#include "config.h"
#include "lgfx_config.h"
#include "sample.h"
#include "views.h"

static LGFX      lcd;
static Button    bootButton(board::BTN_BOOT);
static Button    keyButton(board::BTN_KEY);
static uint16_t* frame = nullptr;
static Weather   weather;
static Options   options;
static int       view = 0, scene = 0, brightness = 0;
static uint32_t  sceneSince = 0;

static bool night() { return scene >= int(Scene::Count); }

static void showScene(int s) {            // erst alle bei Tag, dann alle bei Nacht
  scene = s % (2 * int(Scene::Count));
  sceneSince = millis();
  sampleWeather(weather, Scene(scene % int(Scene::Count)), night());
}

void setup() {
  Serial.begin(115200);
  pinMode(board::LCD_POWER, OUTPUT);      // Display-Versorgung einschalten
  digitalWrite(board::LCD_POWER, HIGH);
  lcd.init();
  lcd.setRotation(1);
  lcd.fillScreen(TFT_BLACK);
  lcd.setBrightness(BRIGHTNESS[brightness]);

  // 106 KB im internen RAM, das ist deutlich schneller als PSRAM
  frame = static_cast<uint16_t*>(heap_caps_malloc(Canvas::W * Canvas::H * 2, MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT));
  if (!frame) Serial.println("FEHLER: kein Speicher fuer das Bild");
  bootButton.begin();
  keyButton.begin();
  showScene(0);
  Serial.println("Wetterstation " FIRMWARE_VERSION);
}

void loop() {
  const uint32_t now = millis();
  if (bootButton.poll(now) == ButtonEvent::Short) view = (view + 1) % int(View::Count);
  switch (keyButton.poll(now)) {
    case ButtonEvent::Short: showScene(scene + 1); break;
    case ButtonEvent::Long:
      brightness = (brightness + 1) % int(sizeof BRIGHTNESS / sizeof *BRIGHTNESS);
      lcd.setBrightness(BRIGHTNESS[brightness]);
      break;
    default: break;
  }

  static uint32_t lastFrame = 0, frames = 0, since = 0;
  if (!frame || now - lastFrame < FRAME_MS) { delay(1); return; }
  lastFrame = now;
  Canvas canvas(frame);
  render(canvas, View(view), weather, options, sampleTime(night()) + (now - sceneSince) / 1000, now);
  lcd.pushImage(0, 0, Canvas::W, Canvas::H, reinterpret_cast<const lgfx::rgb565_t*>(frame));

  frames++;
  if (now - since >= 5000) {
    Serial.printf("%.1f Bilder/s, %u Bytes frei\n", frames * 1000.0f / (now - since), unsigned(ESP.getFreeHeap()));
    frames = 0;
    since  = now;
  }
}
