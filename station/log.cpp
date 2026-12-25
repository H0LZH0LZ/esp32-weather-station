#include "log.h"
#include <Arduino.h>
#include <stdarg.h>

namespace logbuf {
static SemaphoreHandle_t mutex;
static Line* lines;                       // 5 KB, landet im PSRAM
static int  count = 0, head = 0;

void begin() { lines = new Line[LINES]; mutex = xSemaphoreCreateMutex(); }

void add(const char* format, ...) {
  Line l;
  va_list args;
  va_start(args, format);
  vsnprintf(l.text, sizeof l.text, format, args);
  va_end(args);
  l.up = millis() / 1000;
  const time_t t = time(nullptr);
  if (t > 1700000000) l.utc = t;
  Serial.println(l.text);
  xSemaphoreTake(mutex, portMAX_DELAY);
  lines[head] = l;
  head = (head + 1) % LINES;
  if (count < LINES) count++;
  xSemaphoreGive(mutex);
}

int copy(Line* out) {
  xSemaphoreTake(mutex, portMAX_DELAY);
  const int n = count;
  for (int i = 0; i < n; i++) out[i] = lines[(head - n + i + LINES) % LINES];
  xSemaphoreGive(mutex);
  return n;
}
}  // namespace logbuf
