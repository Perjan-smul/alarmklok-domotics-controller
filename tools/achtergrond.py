#!/usr/bin/env python3
"""Achtergrond voor de bedieningspagina's (stijl D): donker blauwgrijs met twee
zachte lichtvlekken, zoals het HA-dashboard. Eén vaste afbeelding, zodat de klok
geen verloop hoeft uit te rekenen.

Gebruik: python3 tools/achtergrond.py   (schrijft esphome/afbeeldingen/achtergrond.png
voor 480x480 en esphome/afbeeldingen/720/achtergrond.png voor de 4B)
"""
import os
from PIL import Image, ImageDraw, ImageFilter

GROOTTE = 480
BASIS = (14, 17, 24)
VLEKKEN = [(60, 120, 260, (34, 52, 84)), (430, 360, 240, (52, 50, 66))]  # x, y, straal, kleur


def maak(pad, grootte=GROOTTE):
    s = 2 * grootte / GROOTTE  # twee keer zo groot tekenen, daarna verkleinen
    im = Image.new("RGB", (grootte * 2, grootte * 2), BASIS)
    vlek = Image.new("RGB", im.size, (0, 0, 0))
    d = ImageDraw.Draw(vlek)
    for cx, cy, r, k in VLEKKEN:
        d.ellipse([(cx - r) * s, (cy - r) * s, (cx + r) * s, (cy + r) * s], fill=k)
    vlek = vlek.filter(ImageFilter.GaussianBlur(90 * s))
    Image.blend(im, vlek, 0.55).resize((grootte, grootte), Image.LANCZOS).save(pad)


if __name__ == "__main__":
    map_ = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "esphome", "afbeeldingen")
    for sub, grootte in (("", 480), ("720", 720)):
        pad = os.path.join(map_, sub, "achtergrond.png")
        os.makedirs(os.path.dirname(pad), exist_ok=True)
        maak(pad, grootte)
        print(pad)
