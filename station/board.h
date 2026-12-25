// Pins des LILYGO T-Display-S3 (ESP32-S3R8, 16 MB Flash, 1,9" ST7789 170x320 am
// 8-Bit-Parallelbus), wie in esp32-mini-cpu und esp32-air-traffic-monitor.
#pragma once
#include <sdkconfig.h>
#include <stdint.h>

#if !defined(CONFIG_IDF_TARGET_ESP32S3)
#error "Bitte als Board das LILYGO T-Display-S3 (ESP32-S3) auswaehlen"
#endif

namespace board {
constexpr int LCD_D0 = 39, LCD_D1 = 40, LCD_D2 = 41, LCD_D3 = 42;
constexpr int LCD_D4 = 45, LCD_D5 = 46, LCD_D6 = 47, LCD_D7 = 48;
constexpr int LCD_WR    = 8;
constexpr int LCD_RD    = 9;
constexpr int LCD_DC    = 7;
constexpr int LCD_CS    = 6;
constexpr int LCD_RST   = 5;
constexpr int LCD_BL    = 38;
constexpr int LCD_POWER = 15;           // muss HIGH sein, schaltet das Display ein
constexpr int LCD_PANEL_W  = 170;
constexpr int LCD_OFFSET_X = 35;        // (240 - 170) / 2, Lage im RAM des ST7789
constexpr uint32_t LCD_FREQ = 20000000; // bei Bildfehlern senken, z. B. 16 MHz
constexpr int BTN_BOOT = 0;
constexpr int BTN_KEY  = 14;
}  // namespace board
