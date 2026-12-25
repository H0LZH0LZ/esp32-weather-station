#include "openmeteo.h"
#include <ArduinoJson.h>
#include <stdio.h>
#include <string.h>

namespace openmeteo {

void buildUrl(char* out, size_t n, float latitude, float longitude) {
  // past_hours=3 für die Tendenz des Luftdrucks
  snprintf(out, n,
           "https://%s/v1/forecast?latitude=%.4f&longitude=%.4f&timezone=auto&timeformat=unixtime"
           "&current=temperature_2m,apparent_temperature,relative_humidity_2m,pressure_msl,wind_speed_10m,"
           "wind_direction_10m,weather_code,is_day"
           "&hourly=temperature_2m,precipitation,precipitation_probability,pressure_msl,weather_code,is_day"
           "&daily=weather_code,temperature_2m_max,temperature_2m_min,precipitation_sum,sunrise,sunset"
           "&past_hours=3&forecast_hours=%d&forecast_days=%d",
           HOST, double(latitude), double(longitude), Weather::HOURS, Weather::DAYS);
}

// Fehlende Werte schickt Open-Meteo als null
static float number(JsonVariantConst v) { return v.is<float>() ? v.as<float>() : NAN; }
static int whole(JsonVariantConst v, int missing, int lo, int hi) {
  if (!v.is<float>()) return missing;
  const float f = roundf(v.as<float>());
  return f < lo || f > hi ? missing : int(f);
}
static uint8_t code(JsonVariantConst v) { return uint8_t(whole(v, 255, 0, 99)); }   // 255: Text "–"

bool parse(const char* json, size_t length, int64_t nowUtc, Weather& out, char* error, size_t errorSize) {
  JsonDocument doc;
  if (const DeserializationError e = deserializeJson(doc, json, length)) {
    snprintf(error, errorSize, "JSON: %s", e.c_str());
    return false;
  }
  if (doc["error"] | false) {
    snprintf(error, errorSize, "%s", doc["reason"] | "Open-Meteo: Fehler");
    return false;
  }
  const JsonObjectConst cur = doc["current"], hourly = doc["hourly"], daily = doc["daily"];
  const JsonArrayConst times = hourly["time"], dates = daily["time"];
  if (isnan(number(cur["temperature_2m"])) || !times.size() || !dates.size()) {
    snprintf(error, errorSize, "Antwort unvollständig");
    return false;
  }

  Weather w;
  memcpy(w.place, out.place, sizeof w.place);
  w.utcOffset = doc["utc_offset_seconds"] | 0;
  w.updated = nowUtc;

  // Angebrochene Stunde suchen statt rechnen: In manchen Zeitzonen beginnen Stunden um halb
  int first = -1;
  const int count = int(times.size());
  for (int i = 0; i < count; i++)
    if (times[i].as<int64_t>() <= nowUtc) first = i;
  if (first < 0 || nowUtc - times[first].as<int64_t>() >= 3600) {
    snprintf(error, errorSize, "Vorhersage passt nicht zur Uhrzeit");
    return false;
  }
  w.firstHour = times[first].as<int64_t>();
  const JsonArrayConst temp = hourly["temperature_2m"], rain = hourly["precipitation"], pressure = hourly["pressure_msl"],
                       codes = hourly["weather_code"], light = hourly["is_day"];
  for (int i = first; i < count && w.hours < Weather::HOURS; i++) {
    Hour& h = w.hour[w.hours++];
    h.temp = number(temp[i]);
    h.rain = number(rain[i]);
    h.code = code(codes[i]);
    h.day  = whole(light[i], 1, 0, 1);
  }

  Current& n = w.now;
  n.temp     = number(cur["temperature_2m"]);
  n.feels    = number(cur["apparent_temperature"]);
  n.pressure = number(cur["pressure_msl"]);
  n.wind     = number(cur["wind_speed_10m"]);
  n.windFrom = int16_t(whole(cur["wind_direction_10m"], -1, 0, 360));
  n.humidity = int8_t(whole(cur["relative_humidity_2m"], -1, 0, 100));
  n.code     = code(cur["weather_code"]);
  n.day      = whole(cur["is_day"], 1, 0, 1);
  if (first >= 3) n.pressureChange = number(pressure[first]) - number(pressure[first - 3]);
  // Der Wert einer Stunde gilt für die 60 Minuten davor, für die laufende Stunde also der nächste
  n.rainChance = int8_t(whole(hourly["precipitation_probability"][first + 1], -1, 0, 100));

  for (int i = 0; i < int(dates.size()) && w.days < Weather::DAYS; i++) {
    Day& d = w.day[w.days++];
    d.start   = dates[i].as<int64_t>();
    d.max     = number(daily["temperature_2m_max"][i]);
    d.min     = number(daily["temperature_2m_min"][i]);
    d.rain    = number(daily["precipitation_sum"][i]);
    d.code    = code(daily["weather_code"][i]);
    d.sunrise = daily["sunrise"][i] | int64_t(0);
    d.sunset  = daily["sunset"][i] | int64_t(0);
  }
  out = w;
  return true;
}

}  // namespace openmeteo
