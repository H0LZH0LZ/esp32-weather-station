#!/usr/bin/env python3
"""Baut Antworten von Bright Sky nach (Format laut Dokumentation), als Testdaten für radar.cpp."""
import base64
import datetime
import json
import struct
import zlib
from pathlib import Path

NOW = 1781267520        # wie SAMPLE_NOW, 12:32 UTC
START = 1781264100      # 11:35 UTC


def pack(raw, i):       # verschiedene Packarten, damit der Entpacker alle Blocktypen sieht
    level, strategy = [(9, zlib.Z_DEFAULT_STRATEGY), (1, zlib.Z_DEFAULT_STRATEGY), (6, zlib.Z_FIXED), (6, zlib.Z_HUFFMAN_ONLY)][i % 4]
    c = zlib.compressobj(level, zlib.DEFLATED, 15, 8, strategy)
    return base64.b64encode(c.compress(raw) + c.flush()).decode()


def write(name, w, h, frames, value):
    radar = []
    for i in range(frames):
        t = datetime.datetime.fromtimestamp(START + i * 300, datetime.timezone.utc).isoformat()
        raw = b"".join(struct.pack("<h", value(i, x, y)) for y in range(h) for x in range(w))
        radar.append({"timestamp": t, "source": f"RADOLAN::RV::{t}", "precipitation_5": pack(raw, i)})
    out = Path(__file__).parent / "data" / name
    out.write_text(json.dumps({"radar": radar, "geometry": {"type": "Polygon", "coordinates": []}}), encoding="utf-8")
    print(name, out.stat().st_size // 1024, "KB")


# Regenfront: rechts von Spalte 40 + 10 * Bild trocken; in der Mitte (160) regnet es ab Bild 13
write("radar-nachgebaut.json", 320, 122, 25, lambda i, x, y: 0 if x > 40 + 10 * i else 200 if x < 5 else (x * 7 + y * 3) % 9 + 5)
# Ort 60 km vom linken und 20 km vom oberen Rand: der Ausschnitt ragt hinaus
# dazu ein einzelnes Pixel und ein Paar (Störechos) und ein Dreieck (bleibt)
DOTS = {(100, 30), (120, 30), (121, 31), (140, 30), (141, 30), (140, 31)}
write("radar-rand.json", 60 + 160, 20 + 61, 25, lambda i, x, y: 30 if x == 0 or y == 0 or (x, y) in DOTS else 0)
