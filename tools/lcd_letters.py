#!/usr/bin/env python3
"""Maakt het 7-segment-lettertype van de klok Digitaal: esphome/lettertypen/lcd.ttf.

    pip install fonttools shapely
    python3 tools/lcd_letters.py

Dikke segmenten met schuine naden, zoals op een lcd-wekker. Elk cijfer is even
breed; een spatie en een streepje ook, zodat een "88:88" in een donkere kleur
eronder precies de gedoofde segmenten laat zien. De letterhoogte is gelijk aan
de lettergrootte (size in ESPHome = hoogte in pixels).
"""
from pathlib import Path

from fontTools.fontBuilder import FontBuilder
from fontTools.pens.ttGlyphPen import TTGlyphPen
from shapely.affinity import scale, translate
from shapely.geometry import Polygon, box
from shapely.ops import unary_union

H, B, D = 1000, 620, 172    # hoogte, breedte en dikte van de segmenten
NAAD, HOEK, TUSSEN = 9, 85, 78  # halve naad, ronde buitenhoek, ruimte tussen cijfers
M = H / 2

SEGMENTEN = {
    "a": [(0, H), (B, H), (B - D, H - D), (D, H - D)],
    "b": [(B, H), (B, M + D / 5), (B - D / 2, M), (B - D, M + D / 2), (B - D, H - D)],
    "c": [(B, 0), (B, M - D / 5), (B - D / 2, M), (B - D, M - D / 2), (B - D, D)],
    "d": [(0, 0), (B, 0), (B - D, D), (D, D)],
    "e": [(0, 0), (0, M - D / 5), (D / 2, M), (D, M - D / 2), (D, D)],
    "f": [(0, H), (0, M + D / 5), (D / 2, M), (D, M + D / 2), (D, H - D)],
    "g": [(D / 2, M), (D, M + D / 2), (B - D, M + D / 2), (B - D / 2, M), (B - D, M - D / 2), (D, M - D / 2)],
}
CIJFERS = {"0": "abcdef", "1": "bc", "2": "abged", "3": "abgcd", "4": "fgbc", "5": "afgcd",
           "6": "afgedc", "7": "abc", "8": "abcdefg", "9": "abcdfg", "-": "g", " ": ""}
BUITEN = box(HOEK, HOEK, B - HOEK, H - HOEK).buffer(HOEK, quad_segs=8)


def segmenten(namen):
    return unary_union([Polygon(SEGMENTEN[n]).buffer(-NAAD, join_style=2).intersection(BUITEN) for n in namen])


def glyph(vorm):
    pen = TTGlyphPen(None)
    for deel in getattr(vorm, "geoms", [vorm]):
        if deel.is_empty:
            continue
        for ring in [deel.exterior, *deel.interiors]:
            punten = list(ring.coords)[:-1]
            if ring.is_ccw == (ring is deel.exterior):   # TrueType: buitenkant met de klok mee
                punten.reverse()
            pen.moveTo(tuple(map(round, punten[0])))
            for p in punten[1:]:
                pen.lineTo(tuple(map(round, p)))
            pen.closePath()
    return pen.glyph()


def main():
    tekens = {t: (translate(segmenten(s), TUSSEN / 2), B + TUSSEN) for t, s in CIJFERS.items()}
    v = 125
    tekens[":"] = (unary_union([box(45, y - v / 2, 45 + v, y + v / 2) for y in (H * 0.31, H * 0.69)]), v + 90)
    # Graden: vierkant ringetje en een kleine C, bovenaan
    ring = box(0, 0, 240, 240).difference(box(65, 65, 175, 175))
    tekens["°"] = (translate(ring, 30, H - 240), 290)
    tekens["C"] = (translate(scale(segmenten("adef"), 0.62, 0.62, origin=(0, H)), 20), round(B * 0.62) + 40)

    namen = {t: ("space" if t == " " else f"uni{ord(t):04X}") for t in tekens}
    fb = FontBuilder(H, isTTF=True)
    fb.setupGlyphOrder([".notdef", *namen.values()])
    fb.setupCharacterMap({ord(t): n for t, n in namen.items()})
    glyphs = {".notdef": TTGlyphPen(None).glyph()} | {namen[t]: glyph(v) for t, (v, _) in tekens.items()}
    fb.setupGlyf(glyphs)
    links = {n: getattr(g, "xMin", 0) for n, g in glyphs.items()}
    breed = {".notdef": 500} | {namen[t]: round(b) for t, (_, b) in tekens.items()}
    fb.setupHorizontalMetrics({n: (breed[n], links[n]) for n in glyphs})
    fb.setupHorizontalHeader(ascent=H, descent=0)
    fb.setupNameTable({"familyName": "Alarmklok LCD", "styleName": "Regular"})
    fb.setupOS2(sTypoAscender=H, sTypoDescender=0, usWinAscent=H, usWinDescent=0)
    fb.setupPost()
    doel = Path(__file__).parent.parent / "esphome/lettertypen/lcd.ttf"
    doel.parent.mkdir(exist_ok=True)
    fb.save(doel)
    print(doel, doel.stat().st_size, "bytes")


if __name__ == "__main__":
    main()
