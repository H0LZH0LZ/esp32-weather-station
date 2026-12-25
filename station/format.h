// Texte in zwei Sprachen, Einheiten, Uhrzeit.
#pragma once
#include <stddef.h>
#include "weather.h"

enum class Lang : uint8_t { De, En };
enum class WindUnit : uint8_t { Kmh, Ms, Mph };

struct Options {
  Lang     lang = Lang::De;
  bool     fahrenheit = false;
  WindUnit wind = WindUnit::Kmh;
  bool     h12 = false;
  bool     light = false;
};

struct CodeInfo { uint8_t code; Sky sky; const char *de, *en; };
const CodeInfo& codeInfo(uint8_t wmo);                 // unbekannte Codes: "–"
const char* skyText(uint8_t wmo, bool day, Lang lang);  // Code 0 heißt nachts "Klar"

void fmtTemp(char* out, size_t n, float celsius, const Options& o);   // "−3°"
void fmtNumber(char* out, size_t n, float v, int decimals, Lang lang); // echtes Minus, Dezimalkomma
void fmtTime(char* out, size_t n, int64_t localSeconds, const Options& o);   // "14:32" / "2:32 pm"
void fmtHour(char* out, size_t n, int hour, const Options& o);         // "15" / "3p"
float windValue(float kmh, WindUnit u);
const char* windUnit(WindUnit u);
