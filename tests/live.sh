#!/usr/bin/env bash
# Prüft die Auswertung mit einer echten Antwort von Open-Meteo. Aufruf: tests/live.sh [Breite Länge]
set -euo pipefail
cd "$(dirname "$0")/.."
out="$(mktemp -d)"; trap 'rm -rf "$out"' EXIT
. tests/build.sh "$out/test"
query="$(sed -n '/snprintf(out, n,/,/HOST/p' station/openmeteo.cpp | grep -o '"[^"]*"' | tr -d '"\n')"   # dieselbe Abfrage wie die Firmware
url="$(printf "$query" api.open-meteo.com "${1:-48.137}" "${2:-11.575}" 49 7)"
curl -sS -m 30 "$url" -o "$out/antwort.json"
"$out/test" "$out/antwort.json"
