# Weather Station

🇩🇪 [Deutsch](README.md) · 🇬🇧 **English**

Current weather and forecast on the **LILYGO T-Display-S3** (ESP32-S3): five views, up to eight places,
set up in the browser. The data comes from [Open-Meteo](https://open-meteo.com/), no API key and no account needed.

<p align="center"><img src="docs/img/vorschau.gif" width="480" alt="The views of the weather station"></p>

**Project page** with demo and browser install: <https://h0lzh0lz.github.io/esp32-weather-station/?lang=en>

| Now | 24 hours |
|:---:|:---:|
| <img src="docs/img/jetzt-en.png" width="320" alt="Now"> | <img src="docs/img/24-stunden-en.png" width="320" alt="24 hours"> |
| **7 days** | **Sun and moon** |
| <img src="docs/img/tage-en.png" width="320" alt="7 days"> | <img src="docs/img/sonne-und-mond-en.png" width="320" alt="Sun and moon"> |
| **Rain radar** (Germany and surroundings) | |
| <img src="docs/img/regenradar-en.png" width="320" alt="Rain radar"> | |

All pictures show sample weather, drawn by the firmware's own code.

> **Status:** firmware, display and pages are checked on a PC and in the browser, but have not been tested on a
> real T-Display-S3 yet.

## Install

- **In the browser:** open the [project page](https://h0lzh0lz.github.io/esp32-weather-station/?lang=en#installation) in
  Chrome or Edge on a computer, *Install firmware*. For an update, leave *Erase device* unticked to keep your settings.
- **PlatformIO:** `pio run -t upload`

Only the T-Display-S3 with the 1.9″ LCD (ST7789) is supported, not the AMOLED, Pro or Long version.

## Set up

1. Connect your phone to the Wi-Fi **Weather-Station** (no password).
2. Open `http://192.168.4.1` and enter your own network under **Wi-Fi**.
3. Back in your home network, open `http://weather-station.local` and search for your place or use your current location under **Places**.

## Operation

| Button | Short | Long (0.7 s) |
|---|---|---|
| BOOT | next view | Wi-Fi info, open setup Wi-Fi |
| KEY | next saved place | brightness |

On the settings page: places, views and automatic switching, units (°C/°F, km/h, m/s, mph, 12/24 hours),
dark, light or following the sun, brightness, dimming at night, up to 8 Wi-Fi networks, live view (swipe to change the view), status, log, reset.
[Demo without a board](https://h0lzh0lz.github.io/esp32-weather-station/demo/?lang=en)

The page has no password of its own: anyone on the same Wi-Fi can change the display.

## Development

```bash
pip install platformio ziglang pillow fonttools
pio run                           # firmware
bash tests/run.sh                 # parsing, rules and layout on a PC
bash tests/live.sh                # parsing with a real answer from Open-Meteo
bash tools/build_web.sh           # after changes to web/ or the display
node tests/test_web.js            # pages in Chromium (npm install playwright)
python3 tools/make_preview.py     # pictures of this README
```

| Path | Content |
|---|---|
| `station/` | Firmware: `views`, `icons` weather icons, `canvas` drawing, `openmeteo` and `radar` parsing, `feed` download, `net` Wi-Fi, `web` interface, `settings.h` settings |
| `web/` | Settings page, simulated device for the demo, project page, ESP Web Tools |
| `emu/` | connects the display to the pages as WebAssembly |
| `tests/`, `tools/` | Tests, fonts, pictures, building the pages |
| `src/`, `include/`, `docs/execution_flow.md`, `SECURITY_SETUP.md` | the original Weather Micro Station, unchanged; will be removed later |

GitHub Actions checks and builds every push and publishes `master` to the project page. Code comments are in German.

## Origin and licenses

[MIT license](LICENSE). Fork of the [Weather Micro Station](https://github.com/sfrechette/weather-micro-station) by
Stéphane Fréchette (MIT).

- Weather data: [Open-Meteo.com](https://open-meteo.com/), [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/),
  free for non-commercial use. 
  Radar: [Deutscher Wetterdienst](https://www.dwd.de/) via [Bright Sky](https://brightsky.dev/), CC BY 4.0, processed.
  Map: [Natural Earth](https://www.naturalearthdata.com/) (public domain). Place data: [GeoNames](https://www.geonames.org/) (CC BY).
- Code from [esp32-DigitalRain-Matrix](https://github.com/H0LZH0LZ/esp32-DigitalRain-Matrix) and
  [esp32-mini-cpu](https://github.com/H0LZH0LZ/esp32-mini-cpu) (both MIT)
- [LovyanGFX](https://github.com/lovyan03/LovyanGFX) (FreeBSD), [ArduinoJson](https://github.com/bblanchon/ArduinoJson) (MIT),
  [Arduino-ESP32](https://github.com/espressif/arduino-esp32) (LGPL 2.1)
- Font: [Raleway](https://github.com/impallari/Raleway) (SIL OFL 1.1). Weather icons: original drawings.
- Browser install: [ESP Web Tools](https://github.com/esphome/esp-web-tools) (Apache 2.0), with German texts added
