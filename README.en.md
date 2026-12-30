# Weather Station

🇩🇪 [Deutsch](README.md) · 🇬🇧 **English**

Current weather and forecast on the **LILYGO T-Display-S3** (ESP32-S3): five views, up to eight places,
set up in the browser. The data comes from [Open-Meteo](https://open-meteo.com/), no API key and no account needed.

<p align="center"><img src="docs/readme/vorschau.gif" width="560" alt="The views of the weather station"></p>

**[Project page with browser installation](https://h0lzh0lz.github.io/esp32-weather-station/?lang=en)** · **[Demo](https://h0lzh0lz.github.io/esp32-weather-station/demo/?lang=en)**

> **Status:** firmware, display and pages are checked on a PC, but not yet tested on the board.

## Features

| Now | 24 hours |
|:---:|:---:|
| <img src="docs/readme/jetzt-en.png" width="400" alt="Now"> | <img src="docs/readme/24-stunden-en.png" width="400" alt="24 hours"> |
| **Rain radar** (Germany and surroundings) | **7 days** |
| <img src="docs/readme/regenradar-en.png" width="400" alt="Rain radar"> | <img src="docs/readme/tage-en.png" width="400" alt="7 days"> |
| **Sun and moon** | |
| <img src="docs/readme/sonne-und-mond-en.png" width="400" alt="Sun and moon"> | |

All pictures show sample weather, drawn by the firmware's own code.

## Installation

**Quick start:** two pages for printing, [English](docs/Quick-start.pdf) and [German](docs/Schnellstart.pdf)

- **In the browser (easiest):** open the [project page](https://h0lzh0lz.github.io/esp32-weather-station/?lang=en#installation) in Chrome or Edge on a PC, connect the board, “Install firmware”. When updating, leave the erase box unticked to keep your settings.
- **Arduino IDE:** unpack [WeatherStation.zip](https://h0lzh0lz.github.io/esp32-weather-station/arduino/WeatherStation.zip), open `WeatherStation/WeatherStation.ino`. Install “esp32 by Espressif” in the Boards Manager (checked with 3.3.12) and *LovyanGFX* 1.3.1 and *ArduinoJson* 7.4.2 in the Library Manager. Board *LilyGo T-Display-S3*, *USB CDC On Boot*: *Enabled*, upload.
- **PlatformIO:** clone the repository, then `pio run -t upload`.

Board not detected? Hold `BOOT`, press `RST`, release `BOOT` and try again.

Only the T-Display-S3 with the 1.9″ LCD (ST7789) is supported, not the AMOLED, Pro or Long version.

### Set up

1. Connect your phone to the Wi-Fi **Weather-Station** (no password).
2. Open `http://192.168.4.1` and enter your own network under **Wi-Fi**.
3. Back in your home network, open `http://weather-station.local` and search for your place or use your current location under **Places**.

## Operation

| Button | Short | Long (0.7 s) |
|---|---|---|
| BOOT | next view | Wi-Fi info, open setup Wi-Fi |
| KEY | next saved place | brightness |

### Settings in the browser

In your home network at `http://weather-station.local`, in the setup Wi-Fi at `http://192.168.4.1`. Without a board you can try everything in the [demo](https://h0lzh0lz.github.io/esp32-weather-station/demo/?lang=en). Several boards on the same network number themselves: the first is called `weather-station-1.local`, the second `weather-station-2.local`. The first one also answers to `weather-station.local`.

| Setting | Meaning | Default |
|---|---|---|
| Places | up to eight, search by name or postcode | none |
| Views | now, 24 hours, rain radar, 7 days, sun and moon, each on or off | all |
| Switch automatically | next view after up to 120 seconds | off |
| Temperature | °C or °F | °C |
| Wind | km/h, m/s or mph | km/h |
| Time | 24 or 12 hours | 24 hours |
| Colours | dark, light or following the sun (light by day, dark at night) | dark |
| Brightness | 5 to 100 %; on the board with KEY in four steps: 100, 55, 25, 8 % | 100 % |
| Dim at night | with start, end and brightness (0 = display off). Pressing a button brightens it for 15 seconds | on; 22:00 to 6:00, 15 % |
| Rotate image by 180° | for the USB socket on the other side | off |
| Language | German or English, follows the language of the page | German |

At the top the page shows a live picture of the display, swiping changes the view. Every change takes effect at once and stays saved. “Settings to defaults” keeps places, Wi-Fi and language, “Erase everything” does not.

**Wi-Fi:** up to 8 networks can be saved, the board picks the strongest. The ESP32 only supports 2.4 GHz. You can set a password for the setup Wi-Fi (8 to 63 characters). Forgotten? Long-press `BOOT`, the display shows it.

**Security:** the page has no password of its own: anyone on the same Wi-Fi can change the settings. It never shows saved Wi-Fi passwords.

## Hardware

You only need the [LILYGO T-Display-S3](https://github.com/Xinyuan-LilyGO/T-Display-S3) and a USB-C data cable, no wiring. The AMOLED, Pro and Long versions are **not suitable**, they have different displays. The touch version should work, but the touch screen is not used.

| | |
|---|---|
| Chip | ESP32-S3R8, 16 MB flash, 8 MB PSRAM |
| Display | 1.9″ LCD, ST7789, 320 × 170 pixels, 8-bit parallel bus |
| Data D0 to D7 | GPIO 39, 40, 41, 42, 45, 46, 47, 48 |
| WR / RD / DC / CS / RST | GPIO 8 / 9 / 7 / 6 / 5 |
| Backlight / display power | GPIO 38 / 15 |
| Buttons BOOT / KEY | GPIO 0 / 14 |

## How it works

- **One drawing code for everything:** the picture is drawn into a frame buffer that knows nothing about the display. So the board, the tests on a PC and the project page (as WebAssembly) all run the same code.
- **Smooth while loading:** Wi-Fi, web server and downloads run apart from the display on the second processor core.
- **Weather data:** [Open-Meteo](https://open-meteo.com/), every 15 minutes for each saved place, encrypted and with a verified certificate. After errors the wait before the next attempt grows from 30 seconds to 15 minutes.
- **Rain radar:** data from [Deutscher Wetterdienst](https://www.dwd.de/) via [Bright Sky](https://brightsky.dev/), every 10 minutes for the place shown, only while the view is switched on.
- **Privacy:** the device only sends coordinates to Open-Meteo and the map section to Bright Sky, and gets the time from `pool.ntp.org` and `time.google.com`. The place search runs in your browser.
- **Moon phase:** calculated on the device.

## Troubleshooting

| Problem | Fix |
|---|---|
| Board not found while installing | Use a data cable (many USB-C cables only charge). Otherwise hold `BOOT`, press `RST`, release `BOOT` and try again. |
| `weather-station.local` does not work | Long-press `BOOT` and use the IP address shown. Some routers and guest networks block `.local` names. |
| Place search reports no internet | On the setup Wi-Fi your phone usually has no internet access. Set up the Wi-Fi first, then search from your home network. |
| The setup Wi-Fi shows up again | No saved network is in range. The ESP32 only supports 2.4 GHz. |
| “No weather” or an old age in the header | **Status** and **Log** give the reason. “Daily API request limit exceeded” means that too many requests came from your internet address; it works again the next day. |
| Forgot the setup Wi-Fi password | Long-press `BOOT`, the display shows it. |
| Display stays dark at night | Press a button. Dimming at night can be changed under **Display**. |

## Building it yourself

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

### Version

The first digit shows the status: `0` not yet tested on the board, `1` tested, `2` tested and based on someone else’s project. The middle one counts larger changes, the last one smaller ones. It counts by itself: every commit that changes code or web pages raises it by one, pure text and documentation changes do not. For a larger change, set the base version `FIRMWARE_VERSION` in `station/config.h` by hand, for example to `1.3.0`. `python3 tools/version.py` shows the current number. On the device it is listed under “Status” on the settings page and in the Wi-Fi info on the display (hold `BOOT`).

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
