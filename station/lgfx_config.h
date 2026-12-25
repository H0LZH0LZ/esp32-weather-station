// LovyanGFX-Konfiguration für das LILYGO T-Display-S3, Pins aus board.h.
#pragma once
#define LGFX_USE_V1
#include <LovyanGFX.hpp>
#include "board.h"

class LGFX : public lgfx::LGFX_Device {
  lgfx::Panel_ST7789  _panel;
  lgfx::Bus_Parallel8 _bus;
  lgfx::Light_PWM     _light;

public:
  LGFX() {
    {
      auto cfg = _bus.config();
      cfg.freq_write = board::LCD_FREQ;
      cfg.pin_wr = board::LCD_WR;
      cfg.pin_rd = board::LCD_RD;
      cfg.pin_rs = board::LCD_DC;
      cfg.pin_d0 = board::LCD_D0; cfg.pin_d1 = board::LCD_D1;
      cfg.pin_d2 = board::LCD_D2; cfg.pin_d3 = board::LCD_D3;
      cfg.pin_d4 = board::LCD_D4; cfg.pin_d5 = board::LCD_D5;
      cfg.pin_d6 = board::LCD_D6; cfg.pin_d7 = board::LCD_D7;
      _bus.config(cfg);
      _panel.setBus(&_bus);
    }
    {
      auto cfg = _panel.config();
      cfg.pin_cs        = board::LCD_CS;
      cfg.pin_rst       = board::LCD_RST;
      cfg.pin_busy      = -1;
      cfg.memory_width  = 240;
      cfg.memory_height = 320;
      cfg.panel_width   = board::LCD_PANEL_W;
      cfg.panel_height  = 320;
      cfg.offset_x      = board::LCD_OFFSET_X;
      cfg.offset_y      = 0;
      cfg.readable      = false;
      cfg.invert        = true;    // falls Farben negativ: false
      cfg.rgb_order     = false;   // falls Rot und Blau vertauscht: true
      cfg.dlen_16bit    = false;
      cfg.bus_shared    = false;
      _panel.config(cfg);
    }
    {
      auto cfg = _light.config();
      cfg.pin_bl      = board::LCD_BL;
      cfg.invert      = false;
      cfg.freq        = 44100;
      cfg.pwm_channel = 0;
      _light.config(cfg);
      _panel.setLight(&_light);
    }
    setPanel(&_panel);
  }
};
