#!/usr/bin/env bash
# Baut Einstellungsseite (station/webpage.h) und Projektseite mit Demo (site/).
# Mit --firmware zusätzlich die Firmware für die Installation im Browser (site/firmware/).
#
#   pip install platformio ziglang
#   bash tools/build_web.sh [--firmware]
set -euo pipefail
cd "$(dirname "$0")/.."
PIO="${PIO:-pio}"
env=t-display-s3
json=.pio/libdeps/$env/ArduinoJson/src
[ -d "$json" ] || $PIO pkg install -e $env

rm -rf site
tmp="$(mktemp -d)"; trap 'rm -rf "$tmp"' EXIT
${ZIG:-python3 -m ziglang} c++ -target wasm32-wasi -O2 -std=c++17 -fno-exceptions -fno-rtti -mexec-model=reactor \
  -Wall -isystem "$json" -Wl,--strip-all -o "$tmp/emu.wasm" emu/emu.cpp station/{canvas,format,icons,inflate,moon,openmeteo,radar,sample,views}.cpp
python3 tools/gen_pages.py "$tmp/emu.wasm"
version="$(sed -n 's/.*FIRMWARE_VERSION "\(.*\)".*/\1/p' station/config.h)"
sed -i.bak "s/__VERSION__/$version/" site/index.html && rm site/index.html.bak
[ "${1:-}" = --firmware ] || exit 0

# Vier Teile statt eines Gesamtimages, so bleiben gespeicherte Einstellungen bei einem Update erhalten
$PIO run -e $env
core="$($PIO system info --json-output | python3 -c 'import json,sys; print(json.load(sys.stdin)["core_dir"]["value"])')"
mkdir -p site/firmware
cp .pio/build/$env/{bootloader,partitions,firmware}.bin site/firmware/
boot_app0="$(find "$core/packages" -path '*framework-arduinoespressif32*/tools/partitions/boot_app0.bin' | head -1)"
cp "$boot_app0" site/firmware/
sed "s/__VERSION__/$version/" web/manifest.json > site/firmware/manifest.json
ls -l site/firmware
