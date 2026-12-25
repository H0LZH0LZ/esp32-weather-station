// Übergangslösung bis zur WLAN-Einrichtung im Browser (Schritt 4):
// Datei nach station/secrets.h kopieren und ausfüllen. secrets.h landet nicht im Repository.
// Ohne secrets.h zeigt die Firmware Beispielwetter.
#pragma once
#define WIFI_SSID     "MeinWLAN"
#define WIFI_PASSWORD "geheim"
#define PLACE_NAME    "München"
#define PLACE_LAT     48.137f
#define PLACE_LON     11.575f
