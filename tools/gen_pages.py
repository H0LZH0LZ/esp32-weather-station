#!/usr/bin/env python3
"""Baut aus web/ alles, was der Browser bekommt:

  station/webpage.h   Einstellungsseite des Geräts (gzip) und Schrift, gehört ins Repository
  site/               Projektseite, dazu demo/ (dieselbe Einstellungsseite mit simuliertem Gerät)
                      und standort/ (Standortsuche für das Gerät)

Aufruf:  python3 tools/gen_pages.py emu.wasm    (macht tools/build_web.sh)
"""
import base64
import gzip
import hashlib
import re
import shutil
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
SITE = ROOT / "site"
NOTE = "ERZEUGT von tools/gen_pages.py, nicht von Hand ändern."
DEMO_WEATHER = """<div class="dw">
<div><label for="dweather" data-i="dw">Wetter in der Demo</label>
<select id="dweather"><option value="live" data-i="dlive">Echte Werte</option><option value="0" data-i="d0">Sonne</option><option value="1" data-i="d1" selected>Wolken</option><option value="2" data-i="d2">Regen</option><option value="3" data-i="d3">Schnee</option><option value="4" data-i="d4">Gewitter</option><option value="5" data-i="d5">Nebel</option></select></div>
<div id="dtime"><label for="dnight" data-i="dt">Tageszeit</label>
<select id="dnight"><option value="0" data-i="dday">Tag</option><option value="1" data-i="dnight">Nacht</option></select></div>
</div>"""


def read(p):
    return (ROOT / p).read_text(encoding="utf-8")


def c_array(name, data):
    rows = (",".join(map(str, data[i:i + 32])) for i in range(0, len(data), 32))
    return f"static const uint8_t {name}[] PROGMEM = {{\n" + ",\n".join(rows) + f"\n}};\nstatic const size_t {name}_LEN = {len(data)};\n"


def unpack(text):
    """Seite und Schrift aus einer vorhandenen webpage.h"""
    arrays = [bytes(map(int, a.replace("\n", "").split(","))) for a in re.findall(r"PROGMEM = \{\n(.*?)\n\};", text, re.S)]
    return (gzip.decompress(arrays[0]), arrays[1]) if len(arrays) == 2 else None


def main():
    page = read("web/index.html")
    device = re.sub(r"<!--.*?-->\n?", "", page.replace("<script>/*MOCK*/</script>\n", ""), flags=re.S)
    gz = gzip.compress(device.encode(), 9, mtime=0)
    font = (ROOT / "web/font.woff2").read_bytes()
    header = ROOT / "station/webpage.h"
    text = (f"// {NOTE}\n// Quelle: web/index.html; Schrift Raleway, SIL Open Font License (web/font-OFL.txt)\n"
            "#pragma once\n#include <Arduino.h>\n\n" + c_array("PAGE_GZ", gz) + c_array("FONT_WOFF2", font))
    # gzip packt je nach zlib-Version anders. Bei gleichem Inhalt bleibt die Datei, wie sie ist
    if not header.exists() or unpack(header.read_text(encoding="utf-8")) != (device.encode(), font):
        header.write_text(text, encoding="utf-8")

    display = read("web/display.js").replace("/*WASM*/", base64.b64encode(Path(sys.argv[1]).read_bytes()).decode())
    demo = page.replace("/*MOCK*/", display + read("web/mock-api.js")).replace("<!--DEMOWEATHER-->", DEMO_WEATHER).replace(
        "<!--DEMO-->", '<p class="demo" data-i="demo"><b>Demo:</b> Das ist die Seite, die dein Board ausliefert. Das Gerät ist simuliert. Ortssuche und echte Werte kommen von Open-Meteo, das echte Radar von Bright Sky, alles andere bleibt in diesem Browser.</p>')
    (SITE / "demo").mkdir(parents=True, exist_ok=True)
    screen = re.search(r'<div class="pcb">.*?</div>', demo).group()   # beim Wischen bleibt das Bild im Rahmen des Displays
    demo = demo.replace(screen, '<div class="board">' + screen + "</div>")
    demo = demo.replace("</head>", "<style>\n" + read("web/board.css") + "</style></head>", 1)
    demo = demo.replace("</body>", "<script src=\"tasten.js\"></script>\n<script>boardKeys.demo('.board','.btns [data-k=boot]','.btns [data-k=key]')</script>\n</body>", 1)
    (SITE / "demo/index.html").write_text(demo, encoding="utf-8")
    shutil.copy(ROOT / "web/tasten.js", SITE / "demo/tasten.js")   # Tasten am gezeichneten Board, auch für die Projektseite
    (SITE / "standort").mkdir(exist_ok=True)
    (SITE / "standort/index.html").write_text(read("web/locate.html"), encoding="utf-8")
    (SITE / "display.js").write_text(display, encoding="utf-8")
    # Versionskennung, damit Browser nach einer Änderung nicht die alte Datei benutzen
    tag = hashlib.sha256(display.encode()).hexdigest()[:8]
    (SITE / "index.html").write_text(read("web/project.html").replace("display.js?v=0", f"display.js?v={tag}"), encoding="utf-8")
    for d in (SITE, SITE / "demo"):
        shutil.copy(ROOT / "web/font.woff2", d / "font.woff2")
    shutil.copytree(ROOT / "web/ewt", SITE / "ewt", dirs_exist_ok=True)
    print(f"Einstellungsseite: {len(device.encode())} Bytes, komprimiert {len(gz)}; Demo {len(demo.encode()) // 1024} KB")


if __name__ == "__main__":
    main()
