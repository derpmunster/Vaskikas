#!/usr/bin/env python3
"""Writes the factory bank, Presets/Factory.jbank.

    python3 tools/make_presets.py            writes it and levels every preset (needs g++; about a minute)
    python3 tools/make_presets.py --keep     writes it with the trims of the last time (tools/preset_trims.json)

A preset is one line: its name, what it changes against the sound it is made from, and what it is for. Only what differs from a
parameter's default is written. New presets go at the end of their group; names never change once they have been released."""
import json, pathlib, subprocess, sys
from xml.sax.saxutils import quoteattr
ROOT = pathlib.Path(__file__).resolve().parent.parent
TRIMS = ROOT / "tools/preset_trims.json"

# ---- Words for numbers (the order of the lists in the engine) ------------------------------------------------------------------
WHO = {n: i for i, n in enumerate("trumpet horn trombone tuba flute oboe clarinet bassoon altosax barisax flugel baritone englishhorn bassclarinet basstrombone sopranosax altoflute piccolo tenorsax".split())}
OTHER = {n: i + 1 for n, i in WHO.items()} | {n: 25 + i for i, n in enumerate("saw square pulse soft glass ah oo bars".split())}
WHO |= dict(trumpets=40, horns=41, trombones=42, brass=43, pophorns=44, saxes=45, saxquartet=46, quintet=47, winds=48, organ=60)
MUTE = dict(open=0, straight=1, cup=2, harmon=3, plunger=4, bucket=5, stopped=6)
FRILL = dict(none=0, feel=1, scoop=2, fall=3, doit=4, shake=5, trill=6, flutter=7, growl=8)
LANE = {n: i for i, n in enumerate("auto tongued soft staccato accented legato slurred double scoop fall doit shake trill flutter growl".split())}
SRC = {n: i for i, n in enumerate("none lfo1 lfo2 modenv velocity pressure slide wheel key random filterenv ampenv breath".split())}
DST = {n: i for i, n in enumerate("none cutoff resonance pitch pan volume drift morph grainpos grains ensemble xyx xyy mute blow".split())}
STOP = {n: i + 1 for i, n in enumerate("bourdon16 principal8 flute8 gedackt8 gamba8 celeste8 octave4 flute4 quint octave2 mixture trumpet8 oboe8 subbass open32 trombone16".split())}

def mods(*rows):
    out = {}
    for i, (a, b, c) in enumerate(rows, 1): out |= {f"mod{i}Src": SRC[a], f"mod{i}Dst": DST[b], f"mod{i}Amt": c}
    return out
def room(mix=.14, size=.5, decay=1.6, damp=.45): return dict(fxRvOn=1, fxRvMix=mix, fxRvSize=size, fxRvDecay=decay, fxRvDamp=damp)
def echo(mix=.16, time=3, feed=.35): return dict(fxDlOn=1, fxDlMix=mix, fxDlTime=time, fxDlFeed=feed, fxDlTone=.5)
def chorus(mix=.35, kind=0, rate=.5): return dict(fxChOn=1, fxChMix=mix, fxChType=kind, fxChRate=rate)
def phaser(mix=.35, rate=.15, depth=.6): return dict(fxPhOn=1, fxPhMix=mix, fxPhRate=rate, fxPhDepth=depth)
def dirt(mix=.3, kind=3, drive=.35): return dict(fxDistOn=1, fxDistMix=mix, fxDistType=kind, fxDistDrive=drive, fxDistTone=.7)
def gate(steps, div=2, length=.7, depth=1.0, release=60):
    out = dict(gateOn=1, gateDiv=div, gateSteps=len(steps), gateLength=length, gateDepth=depth, gateRelease=release)
    return out | {f"gateStep{i+1}": (0 if c == "." else int(c) / 9) for i, c in enumerate(steps)}
def stops(**k): return {f"orgStop{i}": k.get(n, 0) for n, i in STOP.items()}
def env(a, d, s, r): return dict(ampAttack=a, ampDecay=d, ampSustain=s, ampRelease=r)
def fenv(amt, a, d, s, r=.6): return dict(filterEnvAmt=amt, fAttack=a, fDecay=d, fSustain=s, fRelease=r)

ROOM, HALL, CHURCH, CLUB, STUDIO = room(.15, .5, 1.7), room(.22, .75, 2.6), room(.3, .92, 4.4, .5), room(.1, .35, 1.0, .5), room(.07, .3, .8)
# The players alone: no synth, no grains, no ensemble effect.
ALONE = dict(windOn=1, xyY=1, granMix=0, ensMix=0, saturation=0, ampAttack=.02, ampRelease=.3)
# Players and synth together. The pad stands between them.
BOTH = dict(windOn=1, xyY=.5, granMix=0, ensMix=.4, saturation=1, windLungs=.3, hybBreath=.7)

BANK = []
def add(category, genre, character, base, rows):
    for name, change, about in rows: BANK.append(dict(name=name, category=category, genre=genre, character=character, about=about, values=base | change))
def solo(who, **k): return ALONE | dict(windWho=WHO[who], windPlayers=0) | k

exec((ROOT / "tools/preset_list.py").read_text())

def phrases():
    """Every sound finds the phrase that is written for it (tools/bowshots_parts.py) on the Bowshots page, its own or one it shares.
    Bowshots itself stays off, but for the Forges at the end of the list, which are made for it."""
    import re
    sys.path.insert(0, str(ROOT / "tools")); import bowshots_parts
    rows = re.findall(r'^    \{ "([^"]*)", "[^"]*", \d', (ROOT / "Source/DSP/BowshotsLibraryData.h").read_text(), re.M)
    written = {n: rows.index(p["name"]) for p in reversed(bowshots_parts.PHRASES) for n in [p["sound"], *p.get("also", [])]}
    for p in BANK:
        if p["name"] in written: p["values"] |= dict(bowPhrase=written.pop(p["name"]), bowSwell=0, bowLegato=1)
    assert not written, f"phrases for sounds that are not there: {written}"

# ---- Writing -------------------------------------------------------------------------------------------------------------------
TARGET = -17.5                   # dB, the loudest 0.2 s of a chord (tools/preset_stats.cpp)
ORGAN = 3.0                      # dB that an organ gets more: it is low, it does not answer to velocity, and beside a trumpet it was heard as far too quiet
# (their phrases go up to the loudest a player can: room for that, dB)
ROOM = {"Full Brass": -5, "Braam": -5, "Anthem Horn Pad": -4, "Sax Quartet": -2, "Breathing Brass Pad": -2, "Pastoral Quintet": -1, "Breathy Tenor Sax": -4, "Marching Tuba": -3, "Cool Alto Sax": -2, "Hero Horn": -2, "Brass Rubber Bass": -1, "Horn Choir": 1,
        "Swing Forge": -6, "Ska Forge": -5, "March Forge": -4, "Parade Forge": -3, "Doom Forge": -3, "Trance Forge": -1, "Dawn Forge": -1, "Score Forge": -1, "Bass Trombone": -2}

def write(trims):
    out = ['<?xml version="1.0" encoding="UTF-8"?>', '<!-- Vaskikas factory presets. Freeware - free to use, free to share. Written by tools/make_presets.py. -->', '<VaskikasBank name="Factory" version="1">']
    for p in BANK:
        v = p["values"] | dict(outputGain=round(max(-24.0, min(6.0, p["values"].get("outputGain", 0) + trims.get(p["name"], 0))), 2))
        out.append(f'  <VaskikasPreset name={quoteattr(p["name"])} category={quoteattr(p["category"])} genre={quoteattr(p["genre"])} character={quoteattr(p["character"])} version="1"\n                   description={quoteattr(p["about"])}>')
        out += [f'    <Param id="{k}" value="{round(float(x), 5):g}"/>' for k, x in v.items()] + ["  </VaskikasPreset>"]
    (ROOT / "Presets/Factory.jbank").write_text("\n".join(out + ["</VaskikasBank>", ""]))

def checked():
    """Every name must be a parameter, and every value within its range."""
    import re
    fx = {m[1]: (float(m[2]), float(m[3])) for m in re.finditer(r'\{ *"(fx\w+)", *"[^"]*", *"[^"]*", *FxKind::\w+, *(-?[\d.]+)f?, *(-?[\d.]+)f?', (ROOT / "Source/DSP/FxParams.h").read_text())}
    code = (ROOT / "Source/Plugin/Parameters.cpp").read_text(); header = (ROOT / "Source/Plugin/Parameters.h").read_text()
    names = set(re.findall(r'"(\w+)"', header + code + (ROOT / "Source/DSP/FxParams.h").read_text()))
    ranges = {m[1]: (float(m[2]), float(m[3])) for m in re.finditer(r'addFloat \((\w+), +"[^"]*", +(?:Range|skewed|logRange) \((-?[\d.]+)f?, *(-?[\d.]+)f?', code)} | fx
    wrong = []
    for p in BANK:
        for k, x in p["values"].items():
            if not (k in names or re.sub(r"\d+", "", k) in ("modSrc", "modDst", "modAmt", "gateStep", "orgStop", "windLane", "lfoRate", "lfoDiv", "lfoSync", "lfoShape")): wrong.append(f"{p['name']}: no parameter {k}")
            lo, hi = ranges.get(k, (-1e9, 1e9))
            if not lo <= x <= hi: wrong.append(f"{p['name']}: {k} = {x} is outside {lo} to {hi}")
    assert not wrong, "\n".join(wrong)
    print(len(ranges), "ranges checked")

def measured():
    subprocess.run(["g++", "-std=c++20", "-O2", str(ROOT / "tools/preset_stats.cpp"), "-o", "/tmp/preset_stats", "-lpthread"], check=True)
    subprocess.run(["/tmp/preset_stats", str(ROOT / "Presets/Factory.jbank"), "/tmp/stats.csv"], check=True)
    rows = [l.split("\t") for l in open("/tmp/stats.csv").read().splitlines()][1:]
    return {r[0]: dict(peak=float(r[1]), loud=float(r[2]), low=float(r[3]), bright=float(r[4]), attack=float(r[5]), ok=r[7] == "1") for r in rows}

if __name__ == "__main__":
    names = [p["name"] for p in BANK]; twice = {n for n in names if names.count(n) > 1}
    assert not twice, f"two presets with one name: {twice}"
    phrases(); checked()
    trims = json.loads(TRIMS.read_text()) if TRIMS.exists() else {}
    if "--keep" not in sys.argv:
        organs = {p["name"] for p in BANK if p["category"] == "Pipe Organ"}
        for turn in range(4):
            write(trims); got = measured()
            for n, s in got.items():
                want = TARGET + (ORGAN if n in organs else 0) + ROOM.get(n, 0) - s["loud"]; want = min(want, -2.0 - s["peak"])          # (and nothing runs into the limiter)
                trims[n] = round(max(-24.0, min(6.0, trims.get(n, 0) + (1.0 if turn == 0 else .8) * want)), 2)
        trims = {n: trims[n] for n in names}; TRIMS.write_text(json.dumps(trims, indent=0) + "\n")
    write(trims)
    kinds = {}
    for p in BANK: kinds[p["category"]] = kinds.get(p["category"], 0) + 1
    print(len(BANK), "presets:", kinds)
