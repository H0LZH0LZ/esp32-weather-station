#!/usr/bin/env bash
# Prüft Texte, Umrechnung und Layout auf dem PC (braucht nur g++ oder clang++).
set -euo pipefail
cd "$(dirname "$0")/.."
out="$(mktemp -d)"; trap 'rm -rf "$out"' EXIT
"${CXX:-g++}" -std=c++17 -O1 -g -Wall -Wextra -fsanitize=address,undefined -fno-sanitize-recover \
  -o "$out/test" tests/test_station.cpp station/{canvas,format,icons,sample,views}.cpp
"$out/test"
