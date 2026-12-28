#!/usr/bin/env python3
"""Checks the Dark and the Light look for contrast, from the colors in VaskikasLookAndFeel.h:

    python3 tools/bench/contrast.py

Words 7 to 1 with all they can stand on, words that are switched off 4.5 to 1, lines and marks that mean something 3 to 1."""
import re, sys
from pathlib import Path

code = (Path(__file__).resolve().parents[2] / "Source/Plugin/VaskikasLookAndFeel.h").read_text()
names = re.search(r"struct Palette\s*\{\s*juce::Colour (.*?);", re.sub(r"//.*", "", code), re.S)[1]
names = [n.strip() for n in names.split(",") if n.strip()]
rows = [[int(x, 16) & 0xffffff for x in re.findall(r"0x[0-9a-f]{8}", r)] for r in re.search(r"kPalettes\[\]\[\d+\] = \{(.*?)\} \};", code, re.S)[1].split("}")]

def light(c):
    parts = [(c >> s & 255) / 255 for s in (16, 8, 0)]
    r, g, b = [p / 12.92 if p <= .04045 else ((p + .055) / 1.055) ** 2.4 for p in parts]
    return .2126 * r + .7152 * g + .0722 * b
def contrast(a, b):
    a, b = sorted((light(a), light(b))); return (b + .05) / (a + .05)

ground = "panel plate well stripe"
RULES = [(7.0, "print", ground + " raised careful"), (7.0, "soft", ground), (4.5, "off", ground), (7.0, "onIvory", "ivory"), (7.0, "ivory", "disc"), (4.5, "onGold", "gold"), (4.5, "soft", "raised"),
         (3.0, "line rule bar gold red ember glow", "panel well"), (3.0, "pointer", "knob raised"), (3.0, "name nameFoot", "plate"), (3.0, "gold", "stripe plate"), (3.0, "ivory", "panel") , (3.0, "line", "knob ivory")]
bad = 0
for look, row in zip(("Dark", "Light"), rows[1:]):
    assert len(row) == len(names), (look, len(row), len(names)); c = dict(zip(names, row))
    for least, over, under in RULES:
        for a in over.split():
            for b in under.split():
                if look == "Light" and (a, b) == ("ivory", "panel"): continue          # (a white key on paper is told by the line round it)
                k = contrast(c[a], c[b])
                if k < least: bad += 1; print(f"{look}: {a} on {b} is {k:.1f}, and should be {least:g}")
print("contrast is as it should be" if not bad else f"{bad} too low"); sys.exit(bad > 0)
