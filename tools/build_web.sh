#!/usr/bin/env bash
# Baut Anzeige als WebAssembly, Einstellungsseite (station/webpage.h) und Demo (docs/demo/).
#
#   pip install ziglang
#   bash tools/build_web.sh
set -euo pipefail
cd "$(dirname "$0")/.."
tmp="$(mktemp -d)"; trap 'rm -rf "$tmp"' EXIT
${ZIG:-python3 -m ziglang} c++ -target wasm32-wasi -O2 -std=c++17 -fno-exceptions -fno-rtti -mexec-model=reactor \
  -Wall -Wl,--strip-all -o "$tmp/emu.wasm" emu/emu.cpp station/{canvas,format,icons,moon,sample,views}.cpp
python3 tools/gen_pages.py "$tmp/emu.wasm"
