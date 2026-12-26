#!/usr/bin/env python3
"""Erzeugt station/map_data.h: Grenzen, Küsten und Städte für das Regenradar, im Raster des
Radarbilds DE1200 (1 km je Pixel, siehe station/radar.h). Daten: Natural Earth 1:10m, gemeinfrei.

    python3 tools/make_map.py [Ordner für die heruntergeladenen Dateien]
"""
import json
import math
import sys
import urllib.request
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
URL = "https://raw.githubusercontent.com/nvkelso/natural-earth-vector/master/geojson/"
W, H, EDGE = 1100, 1200, 170      # EDGE: so weit reicht der Bildausschnitt über das Raster hinaus
CITIES = 260


def project(lat, lon):
    """Polarstereografisch wie in radar.cpp, dort gegen die Eckpunkte des Rasters geprüft"""
    a, b = 6378137.0, 6356752.3142451802
    e = math.sqrt(1 - b * b / a / a)
    t = lambda p: math.tan(math.pi / 4 - p / 2) / ((1 - e * math.sin(p)) / (1 + e * math.sin(p))) ** (e / 2)
    ts = math.radians(60)
    rho = a * math.cos(ts) / math.sqrt(1 - (e * math.sin(ts)) ** 2) * t(math.radians(lat)) / t(ts)
    d = math.radians(lon - 10)
    return (rho * math.sin(d) + 543196.83521776402) / 1000, (rho * math.cos(d) - 3622588.8619310018) / 1000


def load(name, cache):
    path = cache / f"{name}.json"
    if not path.exists():
        urllib.request.urlretrieve(URL + name + ".geojson", path)
    return json.loads(path.read_text(encoding="utf-8"))["features"]


def simplify(p, tol):
    """Douglas-Peucker"""
    if len(p) < 3:
        return p
    (x0, y0), (x1, y1) = p[0], p[-1]
    n = math.hypot(x1 - x0, y1 - y0)
    dist = [abs((x1 - x0) * (y0 - y) - (x0 - x) * (y1 - y0)) / n if n else math.hypot(x - x0, y - y0) for x, y in p]
    i = max(range(len(p)), key=dist.__getitem__)
    return simplify(p[:i + 1], tol)[:-1] + simplify(p[i:], tol) if dist[i] > tol else [p[0], p[-1]]


def lines(features):
    inside = lambda q: -EDGE < q[0] < W + EDGE and -EDGE < q[1] < H + EDGE
    for f in features:
        g = f["geometry"]
        for part in [g["coordinates"]] if g["type"] == "LineString" else g["coordinates"]:
            run = []
            for lon, lat in [c[:2] for c in part] + [(None, None)]:
                q = project(lat, lon) if lon is not None and -15 < lon < 35 and 35 < lat < 70 else None
                if q and inside(q):
                    run.append(q)
                    continue
                if len(run) > 1:
                    yield run
                run = []


def main():
    cache = Path(sys.argv[1]) if len(sys.argv) > 1 else ROOT / ".pio/naturalearth"
    cache.mkdir(parents=True, exist_ok=True)
    states = [f for f in load("ne_10m_admin_1_states_provinces_lines", cache)
              if (f["properties"].get("ADM0_A3") or f["properties"].get("adm0_a3")) in ("DEU", "AUT", "CHE")]
    layers = [(1, load("ne_10m_admin_0_boundary_lines_land", cache)), (1, load("ne_10m_coastline", cache)), (0, states)]
    index, pts = [], []
    for strong, features in layers:
        for run in lines(features):
            p = [(round(x), round(y)) for x, y in simplify(run, 0.8)]
            p = [q for i, q in enumerate(p) if not i or q != p[i - 1]]
            if len(p) < 2 or (len(p) < 4 and math.dist(p[0], p[-1]) < 3):      # winzige Inseln
                continue
            index.append((len(pts), len(p), strong, *map(min, zip(*p)), *map(max, zip(*p))))
            pts += p
    cities = []
    for f in load("ne_10m_populated_places", cache):
        q = {k.lower(): v for k, v in f["properties"].items()}
        x, y = project(q["latitude"], q["longitude"]) if 40 < q["latitude"] < 60 and -5 < q["longitude"] < 25 else (-9999, 0)
        if -EDGE < x < W + EDGE and -EDGE < y < H + EDGE:
            cities.append((-q["pop_max"], round(x), round(y), q["name_de"] or q["name"], q["name_en"] or q["name"]))
    cities = sorted(cities)[:CITIES]
    s = lambda t: json.dumps(t, ensure_ascii=False)
    out = ["// ERZEUGT von tools/make_map.py aus Natural Earth 1:10m (gemeinfrei) – nicht von Hand ändern.",
           "// Koordinaten in Kilometern im Raster des Radarbilds DE1200, y nach unten.", "#pragma once", "#include <stdint.h>", "",
           "struct MapLine { uint16_t first, count; uint8_t border; int16_t x0, y0, x1, y1; };   // border 0: Bundesland",
           "struct MapCity { int16_t x, y; const char *de, *en; };                              // nach Einwohnern sortiert", ""]
    row = lambda items, n: ["  " + ",".join(items[i:i + n]) + "," for i in range(0, len(items), n)]
    out += ["static const int16_t MAP_POINTS[][2] = {", *row([f"{{{x},{y}}}" for x, y in pts], 16), "};"]
    out += ["static const MapLine MAP_LINES[] = {", *row(["{" + ",".join(map(str, i)) + "}" for i in index], 6), "};"]
    out += ["static const MapCity MAP_CITIES[] = {", *row([f"{{{x},{y},{s(d)},{s(e)}}}" for _, x, y, d, e in cities], 4), "};", ""]
    (ROOT / "station/map_data.h").write_text("\n".join(out), encoding="utf-8")
    print(f"{len(index)} Linien, {len(pts)} Punkte, {len(cities)} Städte, rund {(len(pts) * 4 + len(index) * 14 + len(cities) * 30) // 1024} KB")
    print([c[3] for c in cities[:12]], "…", [c[3] for c in cities[-6:]])


if __name__ == "__main__":
    main()
