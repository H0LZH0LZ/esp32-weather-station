// Feste Vorgaben.
#pragma once
#include <stdint.h>

#define FIRMWARE_VERSION "0.12.0"
// Grundversion, die letzte Stelle zählt der Bau selbst hoch: tools/version.py
#ifdef BUILD_VERSION
#define VERSION_TEXT_(x) #x
#define VERSION_TEXT(x) VERSION_TEXT_(x)
#undef FIRMWARE_VERSION
#define FIRMWARE_VERSION VERSION_TEXT(BUILD_VERSION)
#endif

static constexpr const char* AP_NAME  = "Weather-Station";   // Setup-WLAN
static constexpr const char* HOSTNAME = "weather-station";   // http://weather-station.local

static constexpr uint32_t FRAME_MS = 40;            // 25 Bilder/s, genug für die ruhigen Symbole
static constexpr int      BRIGHTNESS[] = {100, 55, 25, 8};   // Stufen der Taste KEY in Prozent
static constexpr uint32_t INFO_MS = 60000;          // WLAN-Info auf dem Display
static constexpr uint32_t WAKE_MS = 15000;          // Tastendruck bei Nachtabsenkung: so lange hell

static constexpr uint32_t FETCH_MS = 15 * 60 * 1000;   // Abruf alle 15 Minuten
static constexpr uint32_t RETRY_MS = 30 * 1000;        // nach einem Fehler, verdoppelt sich
static constexpr uint32_t RADAR_MS = 10 * 60 * 1000;   // Radar des angezeigten Orts (reicht eine Stunde voraus)

// Tasten, Zeiten in ms
static constexpr uint32_t BTN_DEBOUNCE_MS  = 30;
static constexpr uint32_t BTN_LONG_MS      = 700;
static constexpr uint32_t BTN_VERY_LONG_MS = 2000;
static constexpr uint32_t BTN_DOUBLE_MS    = 0;     // kein Doppelklick, kurzer Druck wirkt sofort
