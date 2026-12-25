// Mondphase, auf dem Gerät berechnet (die Wetterdaten enthalten sie nicht).
#pragma once
#include "format.h"

double moonAngle(int64_t utc);           // Winkel Sonne-Mond: 0 Neumond, 90 erstes Viertel, 180 Vollmond, 270 letztes Viertel
double moonIllumination(double angle);   // beleuchteter Anteil, 0..1
const char* moonText(double angle, Lang lang);
