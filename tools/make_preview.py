#!/usr/bin/env python3
"""Erzeugt die Bilder in docs/img/ aus dem Zeichencode der Firmware.

    pip install pillow        (dazu g++ oder clang++)
    python3 tools/make_preview.py
"""
import os
import subprocess
import tempfile
from pathlib import Path

from PIL import Image

ROOT = Path(__file__).resolve().parent.parent
W, H = 320, 170
NOW, HOURS, DAYS, SKY, RADAR = range(5)
SCENES = ["sonne", "wolken", "regen", "schnee", "gewitter", "nebel"]


def frames(exe, view, scene, night=0, en=0, light=0, n=1, ms=0):
    raw = subprocess.run([exe, *map(str, (view, scene, night, en, light, n, ms))], check=True, capture_output=True).stdout
    size = W * H * 2
    out = []
    for i in range(n):
        rgb = bytearray()
        for p in memoryview(raw[i * size:(i + 1) * size]).cast("H"):
            r, g, b = p >> 11, (p >> 5) & 63, p & 31
            rgb += bytes((r << 3 | r >> 2, g << 2 | g >> 4, b << 3 | b >> 2))
        out.append(Image.frombytes("RGB", (W, H), bytes(rgb)))
    return out


def sheet(images, cols, scale=1, gap=8):
    w, h = W * scale, H * scale
    rows = -(-len(images) // cols)
    out = Image.new("RGB", (cols * w + (cols + 1) * gap, rows * h + (rows + 1) * gap), "#59636e")
    for i, img in enumerate(images):
        out.paste(img.resize((w, h), Image.NEAREST), (gap + i % cols * (w + gap), gap + i // cols * (h + gap)))
    return out


def main():
    img = ROOT / "docs/img"
    with tempfile.TemporaryDirectory() as tmp:
        exe = str(Path(tmp, "preview"))
        subprocess.run([os.environ.get("CXX", "g++"), "-std=c++17", "-O2", f"-isystem{ROOT}/.pio/libdeps/t-display-s3/ArduinoJson/src", "-o", exe, ROOT / "tools/preview.cpp",
                        *(ROOT / f"station/{f}.cpp" for f in ("canvas", "format", "icons", "inflate", "moon", "radar", "sample", "views"))], check=True)
        for view, name in ((NOW, "jetzt"), (HOURS, "24-stunden"), (DAYS, "tage"), (SKY, "sonne-und-mond"), (RADAR, "regenradar")):
            for en in (0, 1):
                sheet(frames(exe, view, 2, en=en), 1, 2, 0).save(img / f"{name}{'-en' if en else ''}.png", optimize=True)
            shots = [f for s in range(6) for f in frames(exe, view, s)]
            shots += frames(exe, view, 0, night=1) + frames(exe, view, 1, night=1)
            shots += frames(exe, view, 0, light=1) + frames(exe, view, 2, light=1, en=1)
            sheet(shots, 2, 2).save(img / f"{name}-alle.png", optimize=True)
        # GIF: die Ansichten nacheinander, dann noch einmal mit anderem Wetter
        seq = [f for scene in (2, 0) for view in (NOW, HOURS, RADAR, DAYS, SKY) for f in frames(exe, view, scene, n=25, ms=100)]
        seq = [f.resize((W * 2, H * 2), Image.NEAREST) for f in seq]
        pal = sheet([f.resize((W, H)) for f in seq[::25]], 2).quantize(96)
        seq = [f.quantize(palette=pal, dither=Image.Dither.NONE) for f in seq]
        seq[0].save(img / "vorschau.gif", save_all=True, append_images=seq[1:], duration=100, loop=0, optimize=True)
    for f in sorted(img.iterdir()):
        print(f.name, f.stat().st_size // 1024, "KB")


if __name__ == "__main__":
    main()
