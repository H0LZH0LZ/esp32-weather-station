// Schreibt Bilder aus dem echten Zeichencode nach stdout (RGB565, 320x170).
// Aufruf: preview Ansicht Szene Nacht Englisch Hell Bilder ms-je-Bild
#include <cstdio>
#include <cstdlib>
#include "../station/sample.h"
#include "../station/views.h"
int main(int argc, char** argv) {
  if (argc < 8) return 1;
  static uint16_t px[Canvas::W * Canvas::H];
  Canvas c(px);
  Weather w;
  const bool night = atoi(argv[3]);
  sampleWeather(w, Scene(atoi(argv[2])), night);
  w.sample = false;      // die README nennt die Werte Beispielwetter
  Options o;
  o.lang = atoi(argv[4]) ? Lang::En : Lang::De;
  o.light = atoi(argv[5]);
  static Radar radar;
  RadarInfo info;
  float lat, lon;
  samplePlace(Scene(atoi(argv[2])), lat, lon);
  if (View(atoi(argv[1])) == View::Radar) { sampleRadar(radar, Scene(atoi(argv[2])), night, lat, lon); info.data = &radar; }
  for (int i = 0; i < atoi(argv[6]); i++) {
    render(c, View(atoi(argv[1])), w, o, sampleTime(night), (info.data ? 5000 : 1000) + i * atoi(argv[7]), info);
    fwrite(px, 2, Canvas::W * Canvas::H, stdout);
  }
}
