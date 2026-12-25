#!/usr/bin/env bash
# Prüft Auswertung, Texte, Umrechnung und Layout auf dem PC (braucht g++ oder clang++ und PlatformIO).
set -euo pipefail
cd "$(dirname "$0")/.."
out="$(mktemp -d)"; trap 'rm -rf "$out"' EXIT
. tests/build.sh "$out/test"
"$out/test"
