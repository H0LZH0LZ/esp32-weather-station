#include "state.h"
#include <Arduino.h>
#include <Preferences.h>

namespace state {
namespace {
SemaphoreHandle_t mutex;
Data              data;
uint32_t          unsaved = 0, changedAt = 0;   // ein Bit je Einstellung
constexpr uint32_t PLACES = 1u << 31, CURRENT = 1u << 30;
constexpr const char* SPACE = "ws-set";

struct Lock {
  Lock() { xSemaphoreTake(mutex, portMAX_DELAY); }
  ~Lock() { xSemaphoreGive(mutex); }
};
void touch(uint32_t bits) { unsaved |= bits; changedAt = millis(); }
String key(const char* prefix, int i) { return prefix + String(i); }
}  // namespace

void begin() {
  mutex = xSemaphoreCreateMutex();
  Preferences p;
  p.begin(SPACE);
  for (int i = 0; i < PARAM_COUNT; i++) data.set.set(i, p.getShort(PARAMS[i].key, PARAMS[i].def));
  const int n = min<int>(p.getUChar("places", 0), Places::MAX);
  for (int i = 0; i < n; i++)
    data.places.add(p.getString(key("name", i).c_str(), "").c_str(), p.getFloat(key("lat", i).c_str(), 0), p.getFloat(key("lon", i).c_str(), 0));
  data.places.current = min<int>(p.getUChar("place", 0), max(0, data.places.count - 1));
  p.end();
}

Data get() { Lock l; return data; }

void set(int param, long value) {
  Lock l;
  const int16_t before = data.set.v[param];
  data.set.set(param, value);
  if (data.set.v[param] != before) touch(1u << param);
}

void defaults() {
  Lock l;
  for (int i = 0; i < PARAM_COUNT; i++) if (i != P_LANG) data.set.v[i] = PARAMS[i].def;
  touch((1u << PARAM_COUNT) - 1);
}

bool addPlace(const char* name, float lat, float lon) {
  Lock l;
  if (!data.places.add(name, lat, lon)) return false;
  touch(PLACES | CURRENT);
  return true;
}
bool removePlace(int i) {
  Lock l;
  if (!data.places.remove(i)) return false;
  touch(PLACES | CURRENT);
  return true;
}
bool selectPlace(int i) {
  Lock l;
  if (i < 0 || i >= data.places.count) return false;
  data.places.current = i;
  touch(CURRENT);
  return true;
}
void nextPlace() { Lock l; data.places.next(); touch(CURRENT); }

void loop(uint32_t now) {
  Data copy;
  uint32_t bits;
  {
    Lock l;
    if (!unsaved || now - changedAt < 1500 || int32_t(now - changedAt) < 0) return;
    bits = unsaved;
    unsaved = 0;
    copy = data;
  }
  Preferences p;                          // Schreiben dauert, darum ohne Sperre
  p.begin(SPACE);
  for (int i = 0; i < PARAM_COUNT; i++) if (bits >> i & 1) p.putShort(PARAMS[i].key, copy.set.v[i]);
  if (bits & PLACES) {
    for (int i = 0; i < copy.places.count; i++) {
      p.putString(key("name", i).c_str(), copy.places.list[i].name);
      p.putFloat(key("lat", i).c_str(), copy.places.list[i].lat);
      p.putFloat(key("lon", i).c_str(), copy.places.list[i].lon);
    }
    p.putUChar("places", copy.places.count);
  }
  if (bits & CURRENT) p.putUChar("place", copy.places.current);
  p.end();
}

void erase() {
  Lock l;
  unsaved = 0;
  Preferences p;
  p.begin(SPACE);
  p.clear();
  p.end();
}
}  // namespace state
