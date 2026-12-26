#!/usr/bin/env python3
"""Erzeugt station/fonts/fonts.h aus Raleway (SIL OFL 1.1, tools/ttf/).

    pip install pillow fonttools
    python3 tools/make_fonts.py

4 Bit Deckkraft je Pixel, zeilenweise, linkes Pixel oben; jede Zeile beginnt auf einem Byte.
"""
from pathlib import Path

from fontTools.ttLib import TTFont
from PIL import Image, ImageDraw, ImageFont

ROOT = Path(__file__).resolve().parent.parent
# Ortsnamen kommen aus der Ortssuche, darum Latin-1 und Latin Extended-A vollständig
LATIN = [*range(0x20, 0x7F), *range(0xA0, 0x180), *map(ord, "ȘșȚț–—‘’“”„…−")]
DIGITS = [ord(c) for c in "0123456789−-–°,."]
FONTS = [  # Name, Strichstärke, Größe, Zeichen
    ("SMALL", 600, 11.5, LATIN),
    ("TEXT", 600, 15, LATIN),
    ("VALUE", 700, 20, DIGITS + [ord(c) for c in ":%"]),
    ("HUGE", 700, 72, DIGITS),
]


def main():
    path = ROOT / "tools/ttf/Raleway-VF.ttf"
    cmap = TTFont(path).getBestCmap()
    out = ["// ERZEUGT von tools/make_fonts.py aus Raleway – nicht von Hand ändern.",
           "// Copyright 2010 The Raleway Project Authors, SIL Open Font License 1.1 (fonts/OFL.txt)",
           "#pragma once", '#include "../font.h"', ""]
    for name, style, size, chars in FONTS:
        # Raleway hat von Haus aus Ziffern mit Unterlängen; "lnum" sind die gleich hohen (braucht Pillow mit raqm)
        font = ImageFont.truetype(str(path), size, layout_engine=ImageFont.Layout.RAQM)
        font.set_variation_by_axes([style])
        # Das Gradzeichen von Raleway ist klein und auf dem Display nur ein Punkt, darum größer
        degree = ImageFont.truetype(str(path), size * 1.5, layout_engine=ImageFont.Layout.RAQM)
        degree.set_variation_by_axes([style])
        regular, cap = font, -font.getbbox("0", anchor="ls", features=["lnum"])[1]
        data, glyphs, missing = [], [], []
        for cp in sorted(set(chars)):
            if cp not in cmap:
                missing.append(chr(cp))
                continue
            ch = chr(cp)
            font = degree if ch == "°" else regular
            x0, y0, x1, y1 = font.getbbox(ch, anchor="ls", features=["lnum"])
            w, h = max(0, x1 - x0), max(0, y1 - y0)
            off = len(data)
            if w and h:
                img = Image.new("L", (w, h))
                ImageDraw.Draw(img).text((-x0, -y0), ch, font=font, fill=255, anchor="ls", features=["lnum"])
                # Leere Ränder abschneiden: canvas.cpp richtet Text nach dem ersten und letzten sichtbaren Pixel aus
                img = img.point(lambda v: round(v / 17))
                box = img.getbbox() or (0, 0, w, h)
                img = img.crop(box)
                x0, y0, w, h = x0 + box[0], y0 + box[1], img.width, img.height
                px = list(img.tobytes())
                for r in range(h):
                    row = px[r * w:(r + 1) * w] + [0] * (w & 1)
                    data += [row[i] << 4 | row[i + 1] for i in range(0, len(row), 2)]
            if ch == "°":
                y0 = -cap                        # oben bündig mit den Ziffern
            glyphs.append(f"{{0x{cp:04X},{off},{x0},{y0},{w},{h},{round(font.getlength(ch, features=["lnum"]))}}}")
        out.append(f"static const Glyph FONT_{name}_GLYPHS[] = {{")
        out += ["  " + ",".join(glyphs[i:i + 6]) + "," for i in range(0, len(glyphs), 6)]
        out += ["};", f"static const uint8_t FONT_{name}_DATA[] = {{"]
        out += ["  " + ",".join(map(str, data[i:i + 40])) + "," for i in range(0, len(data), 40)]
        out += ["};", f"static const Font FONT_{name} = {{FONT_{name}_GLYPHS, FONT_{name}_DATA, {len(glyphs)}, {cap}}};", ""]
        print(f"{name}: {len(glyphs)} Zeichen, {len(data) + 12 * len(glyphs)} Bytes", "fehlt: " + "".join(missing) if missing else "")
    (ROOT / "station/fonts/fonts.h").write_text("\n".join(out), encoding="utf-8")


if __name__ == "__main__":
    main()
