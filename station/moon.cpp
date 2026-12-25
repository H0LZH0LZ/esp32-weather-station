#include "moon.h"

// Verkürzte Reihen für die ekliptikale Länge von Sonne und Mond (größte Störungsglieder),
// auf rund ein halbes Grad genau, also etwa eine Stunde
double moonAngle(int64_t utc) {
  const double d = (double(utc) - 946728000.0) / 86400.0, rad = M_PI / 180;   // Tage seit J2000
  const double g = (357.529 + 0.98560028 * d) * rad;       // mittlere Anomalie der Sonne
  const double m = (134.963 + 13.064993 * d) * rad;        // ... des Mondes
  const double sunMean = 280.459 + 0.98564736 * d, moonMean = 218.316 + 13.176396 * d;
  const double e = (moonMean - sunMean) * rad;             // mittlere Elongation
  const double sun = sunMean + 1.915 * sin(g) + 0.020 * sin(2 * g);
  const double moon = moonMean + 6.289 * sin(m) + 1.274 * sin(2 * e - m) + 0.658 * sin(2 * e) + 0.214 * sin(2 * m) - 0.186 * sin(g);
  const double a = fmod(moon - sun, 360);
  return a < 0 ? a + 360 : a;
}

double moonIllumination(double angle) { return (1 - cos(angle * M_PI / 180)) / 2; }

const char* moonText(double angle, Lang lang) {
  static const char* const DE[] = {"Neumond", "Zunehmende Sichel", "Erstes Viertel", "Zunehmender Mond",
                                   "Vollmond", "Abnehmender Mond", "Letztes Viertel", "Abnehmende Sichel"};
  static const char* const EN[] = {"New moon", "Waxing crescent", "First quarter", "Waxing gibbous",
                                   "Full moon", "Waning gibbous", "Last quarter", "Waning crescent"};
  // Die vier Hauptphasen gelten rund einen Tag lang (6 Grad davor und danach)
  const int quarter = int(floor(angle / 90 + 0.5));
  const int i = fabs(angle - quarter * 90) <= 6 ? quarter % 4 * 2 : int(angle / 90) % 4 * 2 + 1;
  return (lang == Lang::De ? DE : EN)[i];
}
