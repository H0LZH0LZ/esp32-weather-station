# Baut das Testprogramm nach $1. Wird von run.sh und live.sh eingebunden.
# Die abgeschaltete Warnung ist ein Fehlalarm von GCC in ArduinoJson.
json=.pio/libdeps/t-display-s3/ArduinoJson/src
[ -d "$json" ] || "${PIO:-pio}" pkg install -e t-display-s3 -l bblanchon/ArduinoJson@7.2.1 >/dev/null
"${CXX:-g++}" -std=c++17 -O1 -g -Wall -Wextra -fsanitize=address,undefined -fno-sanitize-recover -Wno-maybe-uninitialized -isystem "$json" \
  -o "$1" tests/test_station.cpp station/{canvas,format,icons,inflate,moon,openmeteo,radar,sample,views}.cpp
