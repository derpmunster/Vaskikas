#!/usr/bin/env python3
"""The demo reel: one piece of music in D minor, 120 BPM, for one horn at first and for everybody at the end. Every sound is Vaskikas
itself, and only key presets that the owner has approved are in it; nothing is added but level. The parts are written and played as
the phrases of tools/bowshots_parts.py are, whose header explains the notation.

    g++ -std=c++20 -O2 tools/render_reel.cpp -o /tmp/render_reel -lpthread
    python3 tools/make_reel.py /tmp/render_reel OUTFOLDER [FROM TO]

FROM and TO, counted from 0, make only those parts, to try something out.
Writes OUTFOLDER/Vaskikas-demo-reel.wav, .mp3 (needs ffmpeg), -timings.txt (what plays when) and .txt (the script, which
tools/make_reel_video.py films).
"""
import os, re, subprocess, sys
from pathlib import Path
HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
from bowshots_parts import part, lead, played

ROOT, TOOL, OUT = HERE.parent, sys.argv[1], Path(sys.argv[2])
OUT.mkdir(parents=True, exist_ok=True)
BPM, BEAT, BAR, TICKS = 120, .5, 2.0, 12
RING, LAST_RING = 4.5, 7.0

class Layer:
    """One preset and what it plays. level: dB beside the others. moves: a knob (id, from bar, to bar, value there, value here).
    swing: how far the second eighth of a beat is late, in beats. how: see `played`."""
    def __init__(self, name, *rows, level=0, moves=(), swing=0, sets=(), **how): self.name, self.rows, self.level, self.moves, self.swing, self.sets, self.how = name, rows, level, moves, swing, sets, how
    def lines(self, bars):
        out = [f"level {self.level:g}"] + [f"set {k} {v:g}" for k, v in self.sets] + [f"ramp {k} {a * BAR:g} {b * BAR:g} {v:g} {w:g} 0" for k, a, b, v, w in self.moves]
        def late(beat):
            whole, x = divmod(beat, 1)
            return whole + (x * (.5 + self.swing) / .5 if x < .5 else .5 + self.swing + (x - .5) * (.5 - self.swing) / .5)
        for t, length, key, v, colour, (at, tail, arm, pan) in sorted(played("reel " + self.name, "Players", BPM, bars, [rows for rows, _ in self.rows], **self.how)):
            a, b = late(t / TICKS) + at / 200, late((t + length) / TICKS) + tail / 200
            out.append(f"note {a * BEAT:.4f} {max(.05, b - a) * BEAT:.4f} {key} {v:.3f} {(colour & 31) - 1} {arm} {0 if pan == 127 else pan}")
        return out

# ---- The parts of the reel ---------------------------------------------------------------------------------------------------
BASS = lambda r, f, s: f"{r}/.75~ {r}/.25 {f}/.5~ {s}/.5 r/.5 {r}/.5~ {f}/.5 {s}/.5"             # a bar on a root, its fifth and its seventh
def bars(*some): return " | ".join(some)
def arp(a, b, c, d): return f"{a}/.5 {b}/.5 {c}/.5 {b}/.5 {d}/.5 {b}/.5 {c}/.5 {b}/.5"
THEME = "d4/1> a4/2~ g4/.5~ a4/.5 | f4/1.5~ e4/.5 d4/2' | bb4/1~ c5/1~ d5/1~ f5/1 | e5/2~ a5/2'"

horn = Layer("Hero Horn", lead("d3/1> a3/2~ g3/.5~ a3/.5 | f3/1.5~ e3/.5 d3/2' | bb3/1~ c4/1~ d4/1~ f4/1 | e4/2~ c#4/1~ a3/1'", 1, .74),
    level=-1, breath=.1, loud=[(0, .6), (3, .5), (7, .3), (8, .4), (12, 1), (14, .8), (16, .35)])
brass = Layer("Full Brass", lead(THEME, 1, .8), part("[f3 a3]/4 | [f3 bb3]/4 | [g3 bb3]/4 | [a3 e4]/2 [a3 c#4]/2", 2, .7), part("d2/2 d3/2 | bb1/2 bb2/2 | g1/2 g2/2 | a1/2 a2/2", 6, .78),
    level=1, breath=.05, loud=[(0, .3), (4, .45), (8, .6), (12, .95), (16, 1)])
trumpet = (Layer("Lyrical Trumpet", lead("c5/2~ f5/1.5~ e5/.5~ | e5/1~ d5/.5~ c5/.5~ g4/2' | a4/1~ d5/1~ f5/1.5~ e5/.5~ | e5/2~ c#5/1~ a4/1'", 1, .72), breath=.12, loud=[(0, .3), (4, .6), (7, .3), (8, .35), (11, .95), (13, .8), (16, .2)]),
    Layer("Breathing Brass Pad", part("[a3 c4 f4]/4~ | [g3 c4 e4]/4' | [a3 d4 f4]/4~ | [a3 c#4 e4]/4'", 1, .6), part("f2/4 | c3/4' | d3/4 | a2/4'", 16, .64), level=-9, apart=.02, loud=[(0, .3), (6, .5), (8, .35), (12, .7), (16, .3)]))
woods = (Layer("Concert Flute", lead("r/4 | r/2 g5/.5~ a5/.5~ bb5/.5~ d6/.5 | c6/1~ bb5/.5~ g5/.5~ e5/.5~ g5/.5~ bb5/.5~ g5/.5~ | a5/1.5~ c6/.5~ f5/2'", 1, .7), level=-2, loud=[(0, .4), (6, .4), (8, .75), (12, .5), (16, .25)]),
    Layer("Singing Oboe", lead("c5/1.5~ d5/.5 c5/.5~ a4/.5~ f4/1 | bb4/1~ a4/.5~ g4/.5 d5/2' | e4/2~ g4/2~ | a4/1~ g4/1~ f4/2'", 1, .7), level=-2, soft=(5, 4)),
    Layer("Comic Bassoon", lead(bars(*(" ".join(f"{k}/.5." for k in b.split()) for b in ("f2 c3 a2 c3 f2 c3 a2 c3", "g2 d3 bb2 d3 g2 d3 bb2 d3", "c3 g2 e3 g2 c3 g2 e3 g2")), "f2/.5. a2/.5. c3/.5. a2/.5. f2/1.> r/1"), 1, .74), level=-4, struck=(1,)))
swing = (Layer("Swing Clarinet", lead("a4/.5 d5/.5 f5/.5 a5/.5~ g5/1.5~ f5/.5 | e5/.5 d5/.5 bb4/.5 g4/.5~ d5/1.5' r/.5 | c#5/.5 e5/.5 g5/.5 bb5/.5~ a5/1~ g5/.5 e5/.5 | f5/.5~ e5/.5~ d5/2' r/1", 1, .74), swing=.14, life=1.2),
    Layer("Cool Alto Sax", lead("f4/3' r/1 | f4/3' r/1 | e4/3' r/1 | r/1 a3/.5 c4/.5 d4/1.> r/1", 1, .56), level=-2, swing=.14, soft=(6, 5)),
    Layer("Marching Tuba", lead("d2/1. f2/1. a2/1. f2/1. | g2/1. bb2/1. d2/1. f2/1. | a1/1. c#2/1. e2/1. g2/1. | d2/1. a1/1. d2/1.> r/1", 1, .8), level=-4, swing=.14, struck=(1,)))
colors = (Layer("Pop Horns", lead("[f4 a4 c5]/.5.:4 r/1 [f4 a4 c5]/.5. r/.5 [a4 c5 f5]/1>:10 r/.5 | r/.5 [f4 b4 d5]/.5.:4 [f4 b4 d5]/.5. r/.5 [a4 b4 e5]/2>:12 |"
                               "r/.5 [f4 a4 c5]/1.5>:9 r/1 [a4 c5 f5]/.5.:4 r/.5 | [g4 c#5 e5]/.5.:4 [g4 c#5 e5]/.5. r/.5 [a4 c#5 g5]/2>:15 r/.5", 4, .84), struck=(4,), slides=False),
    Layer("Brass Rubber Bass", lead(bars(BASS("d2", "a2", "c3"), BASS("g2", "d3", "f3"), BASS("d2", "a2", "c3"), BASS("a1", "e2", "g2")), 1, .8), level=-4, struck=(1,), life=.8))
organ = Layer("Toccata Organ",
    lead("a5/.25 g5/.25 a5/1.5> r/.5 g5/.25 f5/.25 e5/.25 d5/.25 c#5/.25 d5/.25 | r/.5 d5/.25 f5/.25 g5/.25 bb5/.25 d6/.25 bb5/.25 g5/.25 f5/.25 d5/.25 bb4/.25 g4/1 |"
         "a4/.25 c#5/.25 e5/.25 g5/.25 a5/.25 g5/.25 e5/.25 c#5/.25 bb5/.25 g5/.25 e5/.25 c#5/.25 a5/.25 g5/.25 e5/.25 c#5/.25 | d5/.25 f5/.25 a5/.25 d6/.25 a5/.25 f5/.25 d5/.25 a4/.25 d5/2'", 1, .84),
    part("[d3 a3 d4 f4]/2 [d3 a3 d4 f4]/2 | [g2 d4 g4]/4 | [a2 e4 g4]/4 | [d2 d3 a3 d4 f4]/4", 16, .84), apart=.012, life=.4, organ=True, loud=[(0, 1), (3.9, 1), (4, .53), (8, .6), (11.9, 1), (16, 1)])
braam = Layer("Braam", part("[d2 d3 a3 d4]/3.7> r/.3 | [bb1 bb2 f3 bb3 d4]/3.8> r/.2", 5, .9), level=2, loud=[(0, 1), (.8, .75), (2, .6), (3.6, .9), (4, 1), (4.8, .75), (6, .6), (8, .9)])
furnace = Layer("Breathing Brass Pad", part("[a3 d4 f4]/4~ | [g3 c4 e4]/4' | [g3 c4 e4]/4~ | [f3 a3 d4]/4'", 1, .62), part("bb2/4 | c3/4' | a2/4 | d3/4'", 16, .66), lead("r/2 a4/1~ c5/1~ | e5/4' | r/2 c5/1~ e5/1~ | d5/4'", 7, .64),
    apart=.02, loud=[(0, .45), (6, .7), (8, .5), (13, .9), (16, .5)], moves=[("xyY", .5, 3.4, .95, .08)])
house = (Layer("House Sax Stabs", part("[f3 a3 c4 d4]/.5> r/1 [f3 a3 c4 d4]/.5 r/.5 [f3 a3 c4 d4]/.75> r/.75 | r/.5 [f3 a3 c4 d4]/.5 r/1 [g3 bb3 c4 e4]/1.5> r/.5 |"
                                       "[f3 g3 bb3 d4]/.5> r/1 [f3 g3 bb3 d4]/.5 r/.5 [f3 g3 bb3 d4]/.75> r/.75 | r/.5 [f3 g3 bb3 d4]/.5 r/.5 [e3 g3 a3 c#4]/2> r/.5", 2, .8), struck=(2,), life=.9),
    Layer("Brass Rubber Bass", lead(bars(BASS("d2", "a2", "c3"), "d2/.75~ d2/.25 a2/.5~ c3/.5 r/.5 c2/.5~ g2/.5 bb2/.5", BASS("g1", "d2", "f2"), BASS("a1", "e2", "g2")), 1, .8), level=-3, struck=(1,), life=.8))
saws = (Layer("Trumpet Saw Lead", lead("d4/.75 a4/.75 d5/1~ c5/.5~ a4/1 | bb4/.75 d5/.75 f5/1~ e5/.5~ d5/1 | c5/.75 a4/.75 f4/1~ c5/.5~ f5/1 | g4/.75 c5/.75 e5/1.5~ g5/1'", 1, .8), life=.7, breath=0, loud=[(0, .6), (4, .8), (8, .55), (12, .7), (16, 1)]),
    Layer("Anthem Horn Pad", part("[d3 a3 d4 f4]/4 | [bb2 f3 bb3 d4]/4 | [c3 f3 a3 c4]/4 | [c3 g3 c4 e4]/4", 1, .7), level=-7, loud=[(0, .5), (8, .6), (16, 1)]))

# The end: eight bars and a last chord. The bass and the saw begin, the horn joins after two bars, the brass and the organ after four.
WAY = ("d", "bb", "f", "c", "d", "bb", "g", "a")
finale = (
    Layer("Hero Horn", lead("r/4 | r/4 | a3/1~ c4/2~ a3/.5~ c4/.5 | e4/1.5~ d4/.5 c4/2' | d3/1> a3/2~ g3/.5~ a3/.5 | f3/1.5~ e3/.5 d3/2' | bb3/1~ c4/1~ d4/1~ f4/1 | e4/2~ c#4/2 | d4/4~ | d4/4'", 1, .78), level=-3, loud=[(0, .7), (12, .8), (16, .9), (32, 1), (40, .9)]),
    Layer("Full Brass", lead("r/4 | r/4 | r/4 | r/4 | " + THEME.replace("a5/2'", "e5/2") + " | f#5/4~ | f#5/4'", 1, .84),
          part("r/4 | r/4 | r/4 | r/4 | [f3 a3]/4 | [f3 bb3]/4 | [g3 bb3]/4 | [a3 e4]/2 [a3 c#4]/2 | [a3 d4 a4]/4~ | [a3 d4 a4]/4'", 2, .74),
          part("r/4 | r/4 | r/4 | r/4 | d2/2 d3/2 | bb1/2 bb2/2 | g1/2 g2/2 | a1/2 a2/2 | d2/4~ | d2/4'", 6, .8), loud=[(0, .7), (16, .7), (28, .95), (32, 1), (36, .75), (40, 1)]),
    Layer("Toccata Organ", part("r/4 | r/4 | r/4 | r/4 | [d3 f3 a3 d4]/4 | [bb2 f3 bb3 d4]/4 | [g2 g3 bb3 d4]/4 | [a2 g3 c#4 e4]/4 | [d2 d3 a3 d4 f#4 a4 d5]/4~ | [d2 d3 a3 d4 f#4 a4 d5]/4'", 1, .84), level=-5, apart=.008, life=.4, organ=True, loud=[(0, .7), (16, .7), (32, 1), (40, 1)]),
    Layer("Trumpet Saw Lead", lead(bars(*(arp(*c.split()) for c in ("d4 a4 d5 f5", "d4 bb4 d5 f5", "c4 a4 c5 f5", "c4 g4 c5 e5", "d4 a4 d5 f5", "d4 bb4 d5 f5", "d4 g4 bb4 d5", "e4 a4 c#5 e5"))) + " | d5/1.5> r/2.5 | r/4", 1, .74), level=-8, struck=(1,), slides=False),
    Layer("Brass Rubber Bass", lead(bars(*(BASS(*c.split()) for c in ("d2 a2 c3", "bb1 f2 a2", "f2 c3 e3", "c2 g2 bb2", "d2 a2 c3", "bb1 f2 a2", "g1 d2 f2", "a1 e2 g2"))) + " | d2/2.5>' r/1.5 | r/4", 1, .8), level=-5, struck=(1,), life=.8))

REEL = [   # bars, what the line says, and who plays
    (4, "One French horn, alone, with the theme", horn),
    (4, "From tuba to trumpets on one keyboard: every key has the instruments that would play it", brass),
    (4, "A vibrato that comes late, as a player's does", *trumpet),
    (4, "Three soloists in conversation", *woods),
    (4, "Scoops, a grin, and a tuba that walks", *swing),
    (4, "The color of a note chooses how it is played: short, a fall, a shake, a scoop, a growl", *colors),
    (4, "Sixteen stops, and pipes that speak one by one", organ),
    (2, "Players and synth on one breath", braam),
    (4, "The pad goes from the players to the synth, and the fire follows", furnace),
    (4, "Saxes with the attack of a synth, over a bass section", *house),
    (4, "A trumpet with a saw inside, over horns for the breakdown", *saws),
    (10, "All together: five of them at once, from the lone horn's theme to a last chord in major", *finale),
]

def clock(t): return f"{int(t // 60)}:{int(t % 60):02d}"
if len(sys.argv) > 4: REEL = REEL[int(sys.argv[3]):int(sys.argv[4]) + 1]
script, timings, at = [], [], 0.0
for i, (many, says, *layers) in enumerate(REEL):
    for layer in layers: script += [f"seg {at:g} {many * BAR:g} {RING if i + 1 < len(REEL) else LAST_RING:g} {BPM} |{layer.name}"] + layer.lines(many)
    timings.append(f"{clock(at)}  {', '.join(l.name for l in layers)}: {says}.")
    at += many * BAR
total, used = at + LAST_RING, len({l.name for _, _, *layers in REEL for l in layers})
base = str(OUT / "Vaskikas-demo-reel")
Path(base + ".txt").write_text("\n".join(script) + "\n")
subprocess.run([TOOL, str(ROOT / "Presets/Factory.jbank"), base + ".txt", base + "-raw.wav"], check=True)

# Loudness: one gain for the whole reel to -15 LUFS, a limiter for the few peaks above the ceiling.
probe = subprocess.run(["ffmpeg", "-hide_banner", "-i", base + "-raw.wav", "-af", "ebur128", "-f", "null", "-"], capture_output=True, text=True).stderr
loud = float(re.findall(r"I:\s+(-?[\d.]+) LUFS", probe)[-1]); gain = -15.0 - loud
quiet = ["ffmpeg", "-hide_banner", "-loglevel", "error", "-y", "-i"]
subprocess.run(quiet + [base + "-raw.wav", "-af", f"volume={gain:.2f}dB,alimiter=limit=0.89:attack=5:release=80:level=false", "-c:a", "pcm_s24le", base + ".wav"], check=True)
subprocess.run(quiet + [base + ".wav", "-c:a", "libmp3lame", "-b:a", "256k", base + ".mp3"], check=True)
os.remove(base + "-raw.wav")
Path(base + "-timings.txt").write_text("\n".join([f"Vaskikas demo reel: {used} factory presets, {clock(total)}", "Every sound is the synth itself, with no samples.", ""] + timings) + "\n")
print(f"{used} sounds, {clock(total)}, {loud:.1f} LUFS before, gain {gain:+.1f} dB")
