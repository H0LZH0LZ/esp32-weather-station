// Feste Vorgaben.
#pragma once
#include <stdint.h>

#define FIRMWARE_VERSION "0.2.0"

static constexpr uint32_t FRAME_MS = 40;            // 25 Bilder/s, genug für die ruhigen Symbole
static constexpr int      BRIGHTNESS[] = {255, 140, 60, 15};

static constexpr uint32_t FETCH_MS = 15 * 60 * 1000;   // Abruf alle 15 Minuten
static constexpr uint32_t RETRY_MS = 30 * 1000;        // nach einem Fehler, verdoppelt sich

// Tasten, Zeiten in ms
static constexpr uint32_t BTN_DEBOUNCE_MS  = 30;
static constexpr uint32_t BTN_LONG_MS      = 700;
static constexpr uint32_t BTN_VERY_LONG_MS = 2000;
static constexpr uint32_t BTN_DOUBLE_MS    = 0;     // kein Doppelklick, kurzer Druck wirkt sofort
