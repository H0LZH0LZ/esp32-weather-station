#include "feed.h"
#include <Arduino.h>
#include <HTTPClient.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include "certs.h"
#include "config.h"
#include "openmeteo.h"

namespace feed {

static SemaphoreHandle_t lock;             // schützt alles bis zur Leerzeile
static Weather latest;
static bool    fresh = false;
static State   current = State::Wifi;
static char    message[96] = "";

static const char *ssid, *password;
static float latitude, longitude;

static void set(State s, const char* detail) {
  xSemaphoreTake(lock, portMAX_DELAY);
  current = s;
  strlcpy(message, detail, sizeof message);
  xSemaphoreGive(lock);
}

static bool fetch(char* error, size_t size) {
  char url[720];
  openmeteo::buildUrl(url, sizeof url, latitude, longitude);
  WiFiClientSecure tls;
  tls.setCACert(ROOT_CA);
  HTTPClient http;
  http.setConnectTimeout(10000);
  http.setTimeout(10000);
  if (!http.begin(tls, url)) { strlcpy(error, "Adresse ungültig", size); return false; }
  const int status = http.GET();
  if (status <= 0) {
    snprintf(error, size, "Verbindung: %s", HTTPClient::errorToString(status).c_str());
    http.end();
    return false;
  }
  const String body = http.getString();
  http.end();
  static Weather w;                        // zu groß für den Stack; nur dieser Task benutzt es
  xSemaphoreTake(lock, portMAX_DELAY);
  w = latest;                              // wegen des Ortsnamens
  xSemaphoreGive(lock);
  // Auch Fehlerantworten (400, 429) enthalten JSON mit einer Begründung
  if (!openmeteo::parse(body.c_str(), body.length(), time(nullptr), w, error, size)) {
    if (status != 200) {
      const String reason = error;
      snprintf(error, size, "HTTP %d: %s", status, reason.c_str());
    }
    return false;
  }
  xSemaphoreTake(lock, portMAX_DELAY);
  latest = w;
  fresh = true;
  xSemaphoreGive(lock);
  return true;
}

static void run(void*) {
  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);
  WiFi.begin(ssid, password);
  configTime(0, 0, "pool.ntp.org", "time.google.com");   // nur UTC, die Zeitzone kommt mit dem Wetter
  bool loaded = false;
  int failures = 0;
  for (;;) {
    if (WiFi.status() != WL_CONNECTED) {
      if (!loaded) set(State::Wifi, ssid);
      for (int i = 0; i < 40 && WiFi.status() != WL_CONNECTED; i++) delay(500);
      if (WiFi.status() != WL_CONNECTED) { WiFi.disconnect(); WiFi.begin(ssid, password); }
      continue;
    }
    if (time(nullptr) < 1700000000) {       // ohne Uhrzeit lässt sich die Vorhersage nicht einordnen
      if (!loaded) set(State::Clock, "");
      delay(500);
      continue;
    }
    if (!loaded) set(State::Loading, "");
    char error[96] = "";
    if (fetch(error, sizeof error)) {
      loaded = true;
      failures = 0;
      set(State::Ready, "");
      Serial.printf("Wetter geladen, Stack-Reserve %u\n", unsigned(uxTaskGetStackHighWaterMark(nullptr)));
      delay(FETCH_MS);
    } else {
      set(State::Error, error);
      Serial.printf("Abruf fehlgeschlagen: %s\n", error);
      delay(min(FETCH_MS, RETRY_MS << min(failures++, 5)));   // 30 s, 1, 2, 4, 8, dann 15 min
    }
  }
}

void begin(const char* s, const char* p, const char* place, float lat, float lon) {
  lock = xSemaphoreCreateMutex();
  ssid = s;
  password = p;
  latitude = lat;
  longitude = lon;
  strlcpy(latest.place, place, sizeof latest.place);
  xTaskCreatePinnedToCore(run, "wetter", 12288, nullptr, 1, nullptr, 0);
}

bool take(Weather& out) {
  xSemaphoreTake(lock, portMAX_DELAY);
  const bool yes = fresh;
  if (yes) { out = latest; fresh = false; }
  xSemaphoreGive(lock);
  return yes;
}

State state(char* detail, size_t size) {
  xSemaphoreTake(lock, portMAX_DELAY);
  const State s = current;
  strlcpy(detail, message, size);
  xSemaphoreGive(lock);
  return s;
}

}  // namespace feed
