#!/usr/bin/env bash
# Prüft die Auswertung mit echten Antworten von Open-Meteo und Bright Sky (Abfragen wie die Firmware)
# und das Radarzertifikat. Aufruf: tests/live.sh [Breite Länge [Bild.ppm]]
set -uo pipefail
cd "$(dirname "$0")/.."
out="$(mktemp -d)"; trap 'rm -rf "$out"' EXIT
. tests/build.sh "$out/test" || exit 1
lat="${1:-48.137}" lon="${2:-11.575}" bad=0
{ read -r weather; read -r radar; } < <("$out/test" url "$lat" "$lon")
curl -sS -m 30 "$weather" -o "$out/wetter.json" && "$out/test" "$out/wetter.json" || bad=1
curl -sS -m 30 "$radar" -o "$out/radar.json" && "$out/test" radar "$out/radar.json" "$lat" "$lon" "${3:-$out/radar.ppm}" || bad=1
exit $bad
