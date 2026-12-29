#!/usr/bin/env python3
"""Writes the factory bank, Presets/Factory.jbank.

    python3 tools/make_presets.py            writes it and levels every preset (needs g++; about a minute)
    python3 tools/make_presets.py --last 30  the same, but only the last thirty move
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
WHO |= dict(trumpets=40, horns=41, trombones=42, brass=43, pophorns=44, saxes=45, saxquartet=46, quintet=47, winds=48, marching=49, street=50, organ=60)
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
# The players alone: no synth, no grains, no ensemble effect. (Nor an envelope on the filter: who turns Cutoff down wants a darker player, not one who opens late.)
ALONE = dict(windOn=1, xyY=1, filterEnvAmt=0, granMix=0, ensMix=0, saturation=0, ampAttack=.02, ampRelease=.3)
# Players and synth together. The pad stands between them.
BOTH = dict(windOn=1, xyY=.5, granMix=0, ensMix=.4, saturation=1, windLungs=.3, hybBreath=.7)

BANK = []
def add(category, genre, character, base, rows):
    for name, change, about in rows:
        values = base | change
        if values.get("xyY", 1) < 1 and values.get("filterEnvAmt") == 0 and "filterEnvAmt" not in change: del values["filterEnvAmt"]     # (an organ with the synth beneath it: that one has its envelope)
        BANK.append(dict(name=name, category=category, genre=genre, character=character, about=about, values=values))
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

# ---- What was approved by ear, carried over to the rest ------------------------------------------------------------------------
# The key presets of the listening rounds (all 25 approved, 28 Dec 2026). Nothing may change them; the rest is based on them.
KEY = set("""Lyrical Trumpet; Flugelhorn Ballad; Hero Horn; Noble Trombone; Marching Tuba; Concert Flute; Singing Oboe; Swing Clarinet; Comic Bassoon; Cool Alto Sax; Breathy Tenor Sax;
Horn Choir; Full Brass; Pop Horns; Sax Quartet; Pastoral Quintet; Hymn Organ; Toccata Organ; Meditation; Breathing Brass Pad; Anthem Horn Pad; House Sax Stabs; Trumpet Saw Lead; Brass Rubber Bass; Braam""".replace("\n", " ").split("; "))
# How much an instrument rings: from the tuba, flugelhorn, bassoon, alto and tenor sax that were approved with it, and their nearest relatives.
RING = dict(tuba=.65, baritone=.5, basstrombone=.4, flugel=.3, barisax=.65, tenorsax=.6, altosax=.4, sopranosax=.25, bassoon=.35, bassclarinet=.35, saxes=.4)

# (deep notes at full strength would be 15 dB over the rest of these: less of the range between soft and hard)
HELD = {"Trombones of Doom", "Menacing Bass Trombone", "Growling Bari", "Rolling Reed Bass", "Honking Tenor Sax", "Barking Bass Clarinet"}

# (basses for fast lines: the note before does not ring into the next one)
QUICK = {"Tuba and Saw"}

def carried():
    named = {n: w for w, n in WHO.items()}
    for p in BANK:
        v = p["values"]
        if p["name"] in KEY or p["category"] == "Forgeruns" or not v.get("windOn") or v["windWho"] == WHO["organ"]: continue
        who = named[v["windWho"]]
        # A loud note must get to the level at which the tone opens up. What is soft on purpose stays soft.
        if v.get("windDynamics", .6) >= .5 and p["name"] not in HELD: v["windDynamics"] = max(v.get("windDynamics", 0), 1.0 if (RING.get(who, 0) >= .6 and v.get("windPlayers", 0) == 0 and v.get("xyY", 1) == 1) or p["category"] == "Basses" else .8)
        # Large instruments ring. Close to a microphone in a dry room, less of it is heard.
        if who in RING and "windChamber" not in v: v["windChamber"] = round(RING[who] * (.6 if v.get("windStage", .3) <= .12 and p["category"] != "Basses" else 1), 2)
        # The players of a bass go on for a moment after the key, without their lows: it stays tight, and nobody is cut off.
        if p["category"] == "Basses" and v.get("windEnds", 0) > 0 and p["name"] not in QUICK: v |= dict(windEnds=max(.6, v["windEnds"]), windEndsThin=1)

# ---- Writing -------------------------------------------------------------------------------------------------------------------
TARGET = -19.0                   # dB, the loudest 0.2 s of a chord (tools/preset_stats.cpp)
ORGAN = 3.0                      # dB that an organ gets more: it is low, it does not answer to velocity, and beside a trumpet it was heard as far too quiet
# (their phrases go up to the loudest a player can: room for that, dB)
ROOM = {"Full Brass": -5, "Braam": -5, "Anthem Horn Pad": -4, "Sax Quartet": -2, "Breathing Brass Pad": -2, "Pastoral Quintet": -1, "Breathy Tenor Sax": -4, "Marching Tuba": -3, "Cool Alto Sax": -2, "Hero Horn": -2, "Brass Rubber Bass": -1, "Horn Choir": 1,
        "Swing Forge": -6, "Ska Forge": -5, "March Forge": -4, "Parade Forge": -3, "Doom Forge": -3, "Trance Forge": -3, "Polka Forge": -4, "Jungle Forge": -3, "Liquid Forge": -2, "Dawn Forge": -1, "Score Forge": -1, "Bass Trombone": -2}

def write(trims, some=None, to=ROOT / "Presets/Factory.jbank"):
    out = ['<?xml version="1.0" encoding="UTF-8"?>', '<!-- Vaskikas factory presets. Freeware - free to use, free to share. Written by tools/make_presets.py. -->', '<VaskikasBank name="Factory" version="1">']
    for p in some or BANK:
        v = p["values"] | dict(outputGain=round(max(-24.0, min(6.0, p["values"].get("outputGain", 0) + trims.get(p["name"], 0))), 2))
        out.append(f'  <VaskikasPreset name={quoteattr(p["name"])} category={quoteattr(p["category"])} genre={quoteattr(p["genre"])} character={quoteattr(p["character"])} version="1"\n                   description={quoteattr(p["about"])}>')
        out += [f'    <Param id="{k}" value="{round(float(x), 5):g}"/>' for k, x in v.items()] + ["  </VaskikasPreset>"]
    to.write_text("\n".join(out + ["</VaskikasBank>", ""]))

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
            if not (k in names or re.sub(r"\d+", "", k) in ("modSrc", "modDst", "modAmt", "gateStep", "orgStop", "windLane", "lfoRate", "lfoDiv", "lfoSync", "lfoShape") or k[:-1] in ("ampCurve", "fCurve", "modCurve")): wrong.append(f"{p['name']}: no parameter {k}")
            lo, hi = ranges.get(k, (-1e9, 1e9))
            if not lo <= x <= hi: wrong.append(f"{p['name']}: {k} = {x} is outside {lo} to {hi}")
    assert not wrong, "\n".join(wrong)
    print(len(ranges), "ranges checked")

PEAK, QUIET, LIFT = 3.0, -27.0, 4.0               # dB (the limiter may hold back the tips of the very loudest notes)
def with_its_phrase(trims):
    """Every preset plays its own Forgerun: the limiter may only touch the tip of it, and none may be much quieter than the rest."""
    sys.path.insert(0, str(ROOT / "tools")); import bowshots_parts, re
    rows = re.findall(r'^    \{ "([^"]*)", "[^"]*", \d', (ROOT / "Source/DSP/BowshotsLibraryData.h").read_text(), re.M)
    pathlib.Path("/tmp/tempos.txt").write_text("".join(f"{rows.index(p['name'])} {p['bpm']} {60 + bowshots_parts.ROOT[p['key']] % 12}\n" for p in bowshots_parts.PHRASES))
    subprocess.run(["/tmp/preset_stats", str(ROOT / "Presets/Factory.jbank"), "/tmp/phrases.csv", "/tmp/tempos.txt"], check=True)
    for name, peak, loud, *_ in [l.split("\t") for l in open("/tmp/phrases.csv").read().splitlines()][1:]:
        change = min(LIFT, max(0.0, QUIET - float(loud))); change = min(change, PEAK - float(peak))
        if change < 0 or change > 0: trims[name] = round(max(-24.0, min(6.0, trims[name] + change)), 2)

built = []
def measured(bank=ROOT / "Presets/Factory.jbank"):
    if not built: subprocess.run(["g++", "-std=c++20", "-O2", str(ROOT / "tools/preset_stats.cpp"), "-o", "/tmp/preset_stats", "-lpthread"], check=True); built.append(1)              # (once a run)
    subprocess.run(["/tmp/preset_stats", str(bank), "/tmp/stats.csv"], check=True)
    rows = [l.split("\t") for l in open("/tmp/stats.csv").read().splitlines()][1:]
    return {r[0]: dict(peak=float(r[1]), loud=float(r[2]), low=float(r[3]), bright=float(r[4]), attack=float(r[5]), ok=r[7] == "1") for r in rows}

if __name__ == "__main__":
    names = [p["name"] for p in BANK]; twice = {n for n in names if names.count(n) > 1}
    assert not twice, f"two presets with one name: {twice}"
    carried(); phrases(); checked()
    trims = json.loads(TRIMS.read_text()) if TRIMS.exists() else {}
    before = dict(trims)
    if any(q.startswith("-") and q not in ("--last", "--only", "--keep") for q in sys.argv[1:]): sys.exit("--last N, --only \"One; Another\" or --keep (without any of them the whole bank is leveled again)")
    last = int(sys.argv[sys.argv.index("--last") + 1]) if "--last" in sys.argv else 0
    if last:                     # levels only the newest ones: whatever is out already keeps its level
        new = names[-last:]; only = sys.argv[sys.argv.index("--only") + 1].split("; ") if "--only" in sys.argv else new      # (--only "One; Another": the rest of them keep theirs)
        assert set(only) <= set(new), "not among the last ones"
        new = only
        for turn in range(4):
            write(trims, [p for p in BANK if p["name"] in new], pathlib.Path("/tmp/new.jbank")); got = measured(pathlib.Path("/tmp/new.jbank"))
            for n in new: trims[n] = round(max(-24.0, min(6.0, trims.get(n, 0) + min(TARGET - got[n]["loud"], -1.0 - got[n]["peak"]))), 2)
        TRIMS.write_text(json.dumps({n: trims[n] for n in names}, indent=0) + "\n")
        for n in new: print(f"{n:28s}", got[n], trims[n])
    elif "--keep" not in sys.argv:
        organs = {p["name"] for p in BANK if p["category"] == "Pipe Organ"}
        for turn in range(2 if len(trims) == len(BANK) else 4):
            write(trims); got = measured()
            for n, s in got.items():
                want = TARGET + (ORGAN if n in organs else 0) + ROOM.get(n, 0) - s["loud"]; want = min(want, -2.0 - s["peak"])          # (and nothing runs into the limiter)
                trims[n] = round(max(-24.0, min(6.0, trims.get(n, 0) + (1.0 if turn == 0 else .8) * want)), 2)
        write(trims); with_its_phrase(trims)
        # (a level that is right within half a decibel stays as it was: what was approved does not move)
        trims = {n: before[n] if abs(before.get(n, 99) - trims[n]) < .5 else trims[n] for n in names}; TRIMS.write_text(json.dumps(trims, indent=0) + "\n")
    write(trims)
    kinds = {}
    for p in BANK: kinds[p["category"]] = kinds.get(p["category"], 0) + 1
    print(len(BANK), "presets:", kinds)
