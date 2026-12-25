// Die Ansichten. Zeichnen ein vollständiges Bild (320x170) aus den Wetterdaten.
#pragma once
#include "canvas.h"
#include "format.h"
#include "weather.h"

enum class View : uint8_t { Now, Hours, Days, Sky, Count };

// nowUtc: aktuelle Zeit (Sekunden), ms: laufende Zeit für die Animation
void render(Canvas& c, View v, const Weather& w, const Options& o, int64_t nowUtc, uint32_t ms);

// Hinweis, solange es noch keine Wetterdaten gibt
void renderMessage(Canvas& c, const Options& o, const char* title, const char* detail);

// Ab diesem Alter steht das Alter der Werte in der Kopfzeile
static constexpr int STALE_MINUTES = 40;
