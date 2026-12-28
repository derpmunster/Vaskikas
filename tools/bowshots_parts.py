"""
The Bowshots phrases for players (role Players): written by hand, in parts, each for one of the factory sounds.
tools/make_bowshots.py puts them at the end of the library. They are stored by number: add new ones at the END of PHRASES only.

How a part is written (`part`)
  c4/1.5   a note and its beats; [c4 e4 g4]/2 a chord; r/1 a rest. A bar line | is checked against the count.
  ~        slurred into the next note (a tick of overlap: one breath, no tongue)
  .        short    > accented    < lighter    ' room to breathe after it    :5 in note color 5 from here on
Every other note is held for its length less the time a tongue needs.

Colors are the ways of playing the note colors have when the plugin opens (WindBand.h): 1 and 16 read by themselves, 2 tongued,
3 soft, 4 staccato, 5 accented, 6 legato tongue, 7 slurred, 8 double tongue, 9 scoop, 10 fall, 11 doit, 12 shake, 13 trill,
14 flutter, 15 growl. A color is one player (or one desk) while notes overlap, so every part that slurs has a color of its own:
the first part 1, the others 16, 7 and 6.

How a phrase is played (`played`): what is written here is a page, and struck exactly so it is a file read out. So every note
gets a loudness from the phrase, the bar and its neighbors, a start a few milliseconds off the grid, and if it is held, a swell:
it begins under its level, rises and gives way again. phrase() takes what a phrase wants of its own:
  struck   the colors that are short: no swell, and a groove over the eighths instead (groove=)
  soft     by how many dB a held note begins under itself, and ends (a pair, or one for every color)
  build    how much louder the end is than the beginning (1 = from nothing to everything)
  breath   how many beats the end of every four bars takes its time   apart   how far the parts are off each other, in seconds
  level    louder or softer throughout (a number, or one for every color)   lengths   how much shorter a free note may be, 0..1
  ramps    runs that grow or fade: (color, from beat, to beat, loudness there, loudness here)
  slides   False: players who ornament by themselves leave these notes plain
  double   the same music, heard as it was, on a grid of twice the tempo with every note twice as long
  loud     the way from soft to loud, by hand: [(beat, loudness 0..1)], 0 as soft as is still a tone, straight lines between. It takes the place of the shapes above:
           a note is as loud as the loudest place it passes, and begins and ends where the line is (organ=True: the swell pedal).
           {color: line, 0: line}: some parts go a way of their own, 0 is for the rest
  balance  louder or softer by color, whatever else shapes the loudness: so that the tune is heard over the rest
  seats    where each part sits, -100..100, in the order they are written
  laid     behind the beat or before it, by color, in seconds: (notes on the beat, notes between). A soloist in swing is late on the beat and
           together with the band between
  tight    for fast music, by color, in seconds: how much before the beat its notes are blown, so that the sound lands on it (a tuba takes 30 ms to
           speak, and at 174 BPM a sixteenth is 86). No two starts apart but by a millisecond or two, and the notes of a run are short and clear

Loudness is what the reader of the notes goes by: .78 is a plain key. The bar and the phrase give it a shape: the first
beat weighs a little more, a phrase of four bars grows to a place past its middle, a line is louder where it is higher.
"""
import math
import random
import re

TPB, BAR = 12, 48
ROOT = {"c": 48, "c#": 49, "d": 50, "eb": 51, "e": 40, "f": 41, "f#": 42, "g": 43, "ab": 44, "a": 45, "bb": 46, "b": 47}     # bowRootNote
PCS = {"c": 0, "d": 2, "e": 4, "f": 5, "g": 7, "a": 9, "b": 11}
LEADS, DOUBLED = 32, 64
TOKEN = re.compile(r"^(\[[^\]]+\]|[a-gr][#b]?-?\d?)/(\d*\.?\d+)([~.><']*)(?::(\d+))?([~.><']*)$")


def midi(name):
    m = re.match(r"^([a-g])([#b]?)(\d)$", name)
    if not m:
        raise ValueError(f"no such note: {name}")
    return PCS[m[1]] + {"#": 1, "b": -1, "": 0}[m[2]] + 12 * (int(m[3]) + 1)


def part(text, colour=1, loud=.78, leads=False, octaves=False, arc=.05, times=1):
    """[(tick, length, note, loudness 0..1, colour byte)] and how many ticks the part goes on."""
    notes, at = [], 0
    for _ in range(times):
        now = colour
        for tok in re.findall(r"\[[^\]]+\]\S*|\S+", text.replace("|", " | ")):
            if tok == "|":
                if at % BAR:
                    raise ValueError(f"a bar line at beat {at / TPB} of {text[:60]}")
                continue
            m = TOKEN.match(tok)
            if not m:
                raise ValueError(f"cannot read {tok}")
            what, beats, how, col, more = m.groups()
            how += more
            ticks = round(float(beats) * TPB)
            if abs(ticks - float(beats) * TPB) > .05 * TPB:
                raise ValueError(f"{tok} is not on the grid")
            now = int(col) if col else now
            if what[0] != "r":
                length = (ticks + 1 if "~" in how else max(2, min(5, ticks // 2)) if "." in how else 
                          ticks - 1 if ticks >= 3 else ticks)
                if "'" in how:
                    length = max(2, ticks - 3)
                vel = loud + (.12 if ">" in how else 0) - (.12 if "<" in how else 0)
                vel += .03 if at % BAR == 0 else 0 if at % TPB == 0 else -.02
                for name in what.strip("[]").split():
                    notes.append([at, length, midi(name), vel, now, how])
            at += ticks
    middle = sum(n[2] for n in notes) / len(notes)
    flag = (LEADS if leads else 0) | (DOUBLED if octaves else 0)
    out = []
    for t, length, note, vel, now, how in notes:
        x = (t % (4 * BAR)) / (4 * BAR)
        shape = math.sin(.5 * math.pi * x / .62) if x < .62 else math.cos(.5 * math.pi * (x - .62) / .38)
        vel += arc * (shape - .5) + .04 * max(-1, min(1, (note - middle) / 12))
        out.append((t, length, note, max(.15, min(1, vel)), now | flag, how))
    return out, at


def lead(text, colour=1, loud=.8, **kw):
    return part(text, colour, loud, leads=True, **kw)


def twice(rows):
    """The same music with every note twice as long, for a tempo twice as fast: easier to edit, and more to sit in."""
    if isinstance(rows, list):
        return [twice(r) for r in rows]
    notes, end = rows
    return [(2 * t, 2 * length - 1 if "~" in how else 2 * length, n, v, c, how) for t, length, n, v, c, how in notes], 2 * end


GROOVE = (.05, -.07, .0, -.09, .03, -.07, .01, -.05)


def played(name, role, bpm, bars, rows, struck=(), groove=GROOVE, soft=None, build=0, breath=None, apart=None, seats=(), life=1.0, level=0, lengths=0, ramps=(), slides=True, loud=(), organ=False, balance={}, laid={}, tight={}):
    """[(tick, length, note, loudness, color, (late, tail, arm, pan))] of all parts (see the top)."""
    rng, beat = random.Random(name), 60 / bpm
    more = random.Random(name + " lengths")
    end = bars * BAR
    breath = breath if breath is not None else 0 if struck or bpm > 100 else .1
    apart = apart if apart is not None else .006 if struck else .013
    out = []

    ways = {c: [(b, .3 + .7 * v) for b, v in way] for c, way in (loud if isinstance(loud, dict) else {0: loud}).items()}      # (22 dB from the softest to the loudest: a phone on a table still has the soft end)
    given, peaks = ways[0], {}

    def line(t, way):
        b = t / TPB
        for (b0, l0), (b1, l1) in zip(way, way[1:]):
            if b0 <= b < b1:
                return l0 + (l1 - l0) * (b - b0) / (b1 - b0)
        return way[-1][1]

    def slows(t):
        x = t % (4 * BAR) / (4 * BAR)
        return breath * (max(0, x - .8) / .2) ** 2

    for number, some in enumerate(rows):
        if not some:
            continue
        leads = bool(some[0][4] & LEADS)
        nature = 0 if leads else rng.uniform(-1, 1) * apart
        wander = [rng.uniform(-1, 1) * apart * (.5 if leads else .8) for _ in range(bars * 2 + 2)]
        middle = sum(n[2] for n in some) / len(some)
        starts = sorted({n[0] for n in some})
        moods = {t: rng.uniform(-1, 1) for t in starts}
        late, loud, arms = {}, {}, {}
        for i, t in enumerate(starts):
            here = [n for n in some if n[0] == t]
            how, color, long = here[0][5], here[0][4] & 31, max(n[1] for n in here) / TPB * beat
            off = nature + wander[t // (BAR // 2)] + moods[t] * (.003 if color in struck else .005 if leads else .004)
            if color in laid:
                off += laid[color][0 if t % TPB == 0 else 1]
            if color in tight:
                off = moods[t] * .0015 - tight[color]
            late[t] = off / beat + slows(t)
            # loudness: the way of the phrase, of the bar, and no two alike
            x = t / end
            v = build * (x ** 1.3 - .5) + rng.uniform(-1, 1) * (.035 if long > .4 else .05) * life
            four = (t % (4 * BAR)) / (4 * BAR)
            v += (.1 if leads else .06) * life * ((math.sin(.5 * math.pi * four / .62) if four < .62 else math.cos(.5 * math.pi * (four - .62) / .38)) - .6)
            if color in struck or long < .4:
                v += groove[(t // 6) % len(groove)] * life if ">" not in how else 0
                if t % 6:                                       # (the sixteenth between is the way there)
                    v -= .05 * life
            loud[t] = v
        before, goes_on = None, False
        for i, t in enumerate(starts):
            here = [n for n in some if n[0] == t]
            how, color, long = here[0][5], here[0][4] & 31, max(n[1] for n in here) / TPB * beat
            slurred = "~" in how
            if long < .32 or "." in how or color in struck:
                arm = (0, 0)
            else:
                a, b = soft.get(color, soft.get(0, (6, 4))) if isinstance(soft, dict) else soft or ((5, 4) if leads else (4, 3))
                share = min(1, (long - .2) / .7)
                a, b = a * share * (1 + .2 * moods[t]), b * share * (1 - .2 * moods[t])
                if ">" in how:
                    a = min(a, 1)
                if slurred:
                    b = min(b, 2.4)
                if before is not None:                          # (on the same breath: it goes on from where the last note was)
                    a = before
                arm = (max(0, min(15, round(a))), max(0, min(15, round(b))))
            before = arm[1] if slurred else None
            if given:                                           # (32 dB to a whole step of loudness: the presets of these phrases have Dynamics at .8)
                last = t + max(n[1] for n in here)
                way = ways.get(color, given)
                at0, at1 = line(t, way), line(max(t, last - 1), way)
                peaks[t] = max([at0, at1] + [v for b, v in way if t <= b * TPB < last - .5])
                top = 1 if organ else peaks[t]
                swells = 0 if organ or ">" in how or goes_on else 1.5
                gives = 0 if organ or slurred or long < .5 else 2 if ">" in how else 3
                arm = tuple(max(0, min(15, round(q))) for q in (32 * (top - at0) + swells, 32 * (top - at1) + gives)) if organ or long > .3 else (0, 0)
                goes_on = slurred
            arms[t] = arm
        for t, length, note, vel, color, how in some:
            at, i = late[t], starts.index(t)
            following = late[starts[i + 1]] if i + 1 < len(starts) else 0
            tail = following if "~" in how else min(at, following)
            if t == 0:
                at = max(0, at)
            v = vel + loud[t] + .05 * max(-1, min(1, (note - middle) / 12)) * life
            # (a chord is not struck by one hand)
            v += rng.uniform(-.02, .02)
            v += level.get(color & 31, 0) if isinstance(level, dict) else level
            if given:
                v = peaks[t] + (.05 if ">" in how else 0) - (0 if leads else .05) + .03 * max(-1, min(1, (note - middle) / 12)) + rng.uniform(-.025, .025) * life
                v += .6 * groove[(t // 6) % len(groove)] if color in struck else 0
            for c, since, until, low, high in ramps:
                if c == color & 31 and since * TPB - .5 <= t < until * TPB - .5:
                    v = low + (high - low) * (t / TPB - since) / max(.25, until - since - .25) + .3 * loud[t]
            v += balance.get(color & 31, 0)
            if color & 31 in tight and "~" not in how and length <= 6:      # (room for the tongue, or the notes of a run lie over each other in the room)
                tail = at - (0 if "." in how else .012 / beat)
            if lengths and "~" not in how and length > 3:
                tail -= lengths * more.random() * length / TPB
            step = lambda q: max(-127, min(127, round(200 * q)))
            out.append((t, length, note, max(.12 if given else .2, min(1, v)), color, (step(at), step(tail), arms[t][0] << 4 | arms[t][1], 127 if not slides or color & 31 in tight and length <= 6 and not seats else seats[number] if number < len(seats) else 0)))
    return out


PHRASES = []
# (as they stand in BowshotsLibrary.h)
MOVES = ["Nothing", "Cutoff", "Resonance", "Pan", "Volume", "Breath", "Mute opening", "Tone morph", "Granular mix", "Ensemble mix", "Brightness", "Pressure"]
SHAPES = ["Rise", "Fall", "Swell", "Wave", "Step", "Random"]
TIMES = ["Each note", "1 beat", "1 bar", "2 bars", "4 bars", "Whole phrase"]


def phrase(name, genre, mood, role, sound, bpm, key, scale, chords, *parts, swing=0, auto=(), double=False, **how):
    """auto: what the phrase moves besides its notes, up to four of (target, shape, time, amount -1..1) in the words of MOVES, SHAPES
    and TIMES. Only where a phrase asks for it: most sounds play best as they are.
    how: how it is played (see `played`). sound: the preset it is made for; bpm: the tempo it is tried at (both for the presets and the tests)."""
    rows = []
    for p in parts:
        rows += p if isinstance(p, list) else [p]
    ends = {end for _, end in rows}
    bars = max(ends) // BAR
    if any(bars * BAR % e for e in ends) or max(ends) % BAR:
        raise ValueError(f"{name}: parts of {sorted(e / BAR for e in ends)} bars")
    # (a part that is shorter than the phrase goes round again)
    whole = [[(t + k * end, min(length, bars * BAR - t - k * end), n, v, c, h) for k in range(bars * BAR // end) for t, length, n, v, c, h in some] for some, end in rows]
    notes = played(name, role, bpm, bars, whole, **how)
    if double:
        # (seconds stay what they were, so a beat's part of them is twice as much)
        far = lambda q: max(-127, min(127, 2 * q))
        slurred = {(t, n, c) for some in whole for t, _, n, _, c, h in some if "~" in h}
        notes = [(2 * t, 2 * l - (1 if (t, n, c) in slurred else 0), n, v, c, (far(late), far(tail), arm, pan)) for t, l, n, v, c, (late, tail, arm, pan) in notes]
        bpm, bars = 2 * bpm, 2 * bars
    PHRASES.append(dict(name=name, genre=genre, mood=mood, role=role, sound=sound, bpm=bpm, key=key, scale=scale, bars=bars, swing=swing, auto=list(auto),
                        chords=chords, notes=sorted((t, l, n - ROOT[key], round(127 * v), c, touch) for t, l, n, v, c, touch in notes)))


def players(name, genre, mood, *rest, **kw):
    phrase(name, genre, mood, "Players", *rest, **kw)


# ==============================================================================================
# One player alone
# ==============================================================================================
players("Long Way Home", "Cinematic", "Melancholic", "Lyrical Trumpet", 72, "a", "minor", "i VI III VII i iv V i",
    lead("e4/2~ a4/2~ | c5/1.5~ b4/.5~ a4/2' | g4/1~ c5/1~ e5/2~ | d5/3' b4/1 | c5/1.5~ d5/.5~ e5/1~ g5/1~ | a5/2~ g5/.5~ f5/.5~ d5/1' | e5/1~ d5/.5~ c5/.5~ b4/1~ g#4/1 | a4/4'", 1, .7),
        breath=.2, loud=[(0, 0.22), (6, 0.45), (8, 0.3), (14, 0.6), (16, 0.45), (20, 1), (22, 1), (24, 0.6), (28, 0.35), (32, 0.14)])
players("City Gates", "Classical", "Groovy", "Fanfare Trumpet", 104, "c", "major", "I I V I",
    lead("g4/.75> g4/.25 c5/1> g4/.75 c5/.25 e5/1> | c5/.5 e5/.5 g5/2> r/.5 g4/.5 | d5/.75> d5/.25 g5/1> f5/.5 e5/.5 d5/.5 b4/.5 | c5/.333 e5/.333 g5/.334 c6/2>' r/1", 1, .84),
        struck=(1,), build=.1)
players("Blue Hour", "Jazz", "Beautiful", "Harmon Blue", 66, "c", "dorian", "ii V I vi",
    lead("r/.5 g4/.5~ bb4/.5~ d5/.5 f5/1.5~ eb5/.5 | d5/.333~ c5/.333~ bb4/.334~ g4/1.5' r/.5 eb5/1~ | d5/1.5~ bb4/.5~ g4/1~ f4/1 | g4/3' r/1 |"
         "r/.5 bb4/.5~ c5/.5~ eb5/.5 g5/2~ | f5/.5~ eb5/.5~ c5/2' r/1 | bb4/.5~ d5/.5~ f5/1.5~ eb5/.5~ d5/1~ | c5/3.5' r/.5", 1, .62),
        breath=.16, soft=(7, 6), life=1.3)
players("Say It Again", "Jazz", "Groovy", "Plunger Talk Trumpet", 96, "c", "dorian", "i7",
    lead("r/.5 g4/.5 bb4/.25 b4/.25 c5/1.5> r/1 | eb5/.5> c5/.5 bb4/.5 g4/1' r/1.5 | r/.5 g4/.5 bb4/.25 b4/.25 c5/1.5> r/.5 eb5/.5 | f5/.5 f#5/.25 f5/.25 eb5/.5 c5/1' r/1.5", 1, .8),
        swing=60, life=1.3)
players("Three Falls", "Soul", "Groovy", "Falling Trumpet", 108, "a", "minor", "i VII",
    lead("a4/.5. c5/.5. e5/1.5> r/1.5 | r/1 g5/.5. e5/.5. d5/1.5> r/.5 | a4/.5. c5/.5. e5/1.5> r/.5 g5/.5. e5/.5 | a5/2> r/2", 1, .82),
        struck=(1,), life=1.2)
players("Two A.M. Letter", "Pop", "Melancholic", "Soft Bedroom Trumpet", 82, "c", "major", "vi IV I V",
    lead("e4/1~ a4/2~ g4/1 | f4/1.5~ g4/.5~ a4/2' | g4/1~ c5/1.5~ b4/.5~ g4/1 | d4/1~ g4/3'", 1, .5), breath=.2, soft=(7, 6))
players("Last Dance", "Jazz", "Beautiful", "Flugelhorn Ballad", 64, "f", "major", "I vi ii V I IV ii-V I",
    lead("f3/1~ a3/1~ c4/1.5~ bb3/.5 | a3/1~ g3/.5~ e3/.5~ f3/2' | g3/1~ bb3/1~ d4/1.5~ f4/.5 | e4/.5~ g4/.5~ bb4/.5~ a4/.5~ g4/2' |"
         "c4/1~ f4/1~ a4/1~ c5/1 | d5/.5~ f5/.5~ bb5/2.5' a5/.5~ | g5/.5~ d5/.5~ bb4/.5~ g4/.5~ e4/.5~ c4/.5~ bb3/.5~ g3/.5~ | f3/4'", 1, .66), breath=.2,
        loud=[(0, 0.3), (2.5, 0.95), (4, 0.9), (6, 0.35), (8, 0.1), (12, 0.45), (14, 0.7), (16, 0.2), (20, 0.85), (21.5, 1), (23, 1), (26, 0.7), (28, 0.6), (29.5, 1), (30.5, 0.8), (32, 0.1)])
players("Ridge Line", "Cinematic", "Transcendent", "Hero Horn", 80, "d", "major", "I IV vi V I IV V I",
    lead("d2/2> a2/1 d3/1 | g3/1.5~ b3/.5~ d4/2' | f#4/1~ d4/.5~ c#4/.5~ b3/2' | a3/.5~ e3/.5~ c#3/1 a2/2' | a3/1 d4/1~ f#4/1~ a4/1 | d5/2~ e5/.5~ d5/.5~ b4/1' | a4/1~ c#5/1~ e5/2~ | d5/1.5> a4/.5 f#4/.5 d4/.5 d3/1>'", 1, .74),
        breath=.12, loud=[(0, 1), (3.5, 0.8), (4, 0.6), (6, 0.95), (8, 0.12), (11, 0.4), (12, 0.2), (14, 0.7), (15.9, 0.12), (16, 0.45), (20, 1), (22, 0.95), (24, 0.35), (28, 1), (32, 1)])
players("Over the Hedge", "Classical", "Groovy", "Hunting Horn", 116, "d", "major", "I V I",
    lead("d4/.333> d4/.333 d4/.334 f#4/.667 d4/.333 a4/.667> f#4/.333 d4/1 | f#4/.667 a4/.333 d5/2> r/1 | a4/.667 a4/.333 g4/.667 e4/.333 c#4/.667 e4/.333 a3/1 | d4/.333 d4/.333 d4/.334 f#4/.667 a4/.333 d4/2'", 1, .84),
        struck=(1,))
players("Valley Song", "Ambient", "Beautiful", "Horn Over Water", 60, "f", "major", "I iii IV I",
    lead("c4/1~ f4/2' r/1 | e4/1~ a4/2' r/1 | d4/1~ f4/1~ bb4/2~ | a4/3' r/1", 1, .56), breath=.2, soft=(8, 7))
players("Evening Prayer", "Classical", "Transcendent", "Noble Trombone", 66, "eb", "major", "I V vi IV I ii V I",
    lead("g3/2~ bb3/2~ | bb3/1.5~ ab3/.5~ f3/2' | g3/2~ c4/2~ | bb3/1~ ab3/3' | bb3/2~ eb4/2~ | c4/1.5~ bb3/.5~ ab3/2' | g3/1~ ab3/1~ f3/2 | eb3/4'", 1, .66), breath=.2, loud=[(0, 0.2), (6, 0.45), (8, 0.2), (14, 0.4), (16, 0.45), (18.5, 1), (21, 0.95), (24, 0.5), (28, 0.3), (32, 0.13)])
players("Slide Rule", "Jazz", "Groovy", "Sliding Trombone", 112, "bb", "mixolydian", "I7 IV7 I7 V7",
    lead("bb3/1.5~ d4/.5 f4/1.5~ ab4/.5 | g4/.5 f4/.5 eb4/1~ bb3/1.5' r/.5 | bb3/.5 db4/.25~ d4/.75 f4/.5 bb3/1.5~ ab3/.5 | f3/.5 a3/.5 c4/.5 eb4/.5 bb3/1.5' r/.5", 1, .76), swing=55, life=1.3)
players("Echo Yard", "Hip-hop", "Dark", "Dub Trombone", 76, "a", "minor", "i iv",
    lead("e3/.5 a3/1~ c4/.5~ a3/1' r/1 | r/4 | f3/.5 a3/1~ d4/.5~ c4/1' r/1 | r/2.5 g3/.5 e3/1'", 1, .74), life=1.2)
players("Sunday Bandstand", "Folk", "Beautiful", "Sunday Baritone", 92, "bb", "major", "I IV I V I IV V I",
    lead("f3/1 bb3/1~ c4/.5~ d4/.5 bb3/1 | eb4/1.5~ d4/.5 c4/1 g3/1' | f3/1 bb3/1~ d4/1 f4/1~ | c4/3' f3/1 | d4/1.5~ c4/.5 bb3/1 d4/1 | eb4/1~ g4/1~ f4/.5~ eb4/.5 c4/1' | d4/1 bb3/1 c4/1 a3/1 | bb3/3' r/1", 1, .72))
players("Brass Shoes", "Jazz", "Groovy", "Marching Tuba", 100, "d", "major", "I V7 I V7 I V7 IV V-I",
    lead("d2/1. a1/1. d2/1. f#2/.5 g2/.5 | a2/1.> e2/1.> c#2/.5> d2/.5> e2/.5> a1/.5> | d2/1. f#2/1. g2/1. g#2/1. | a2/.5 g2/.5 f#2/.5 e2/.5 d2/1.> r/1 |"
         "d1/3>' a1/1 | a1/1 e1/2>' c#2/.5 b1/.5 | g1/2~ f#1/1~ e1/1' | a1/1> a1/1> d1/2>'", 1, .78), struck=(1,), swing=30,
        loud=[(0, 0.25), (3.9, 0.35), (4, 0.95), (7.9, 0.9), (8, 0.2), (13, 0.7), (14, 1), (16, 1), (16.1, 0.45), (18.9, 0.95), (20, 0.3), (23, 1), (24, 0.15), (27.9, 0.6), (28, 1), (32, 1)])

players("Glass Bridge", "Classical", "Beautiful", "Concert Flute", 88, "d", "major", "I V/3 vi iii IV I ii V",
    lead("a5/2~ f#5/1~ d5/1 | e5/1.5~ f#5/.5~ e5/1~ c#5/1 | d5/.5~ e5/.5~ f#5/1~ b5/2~ | a5/1~ g5/.5~ f#5/.5~ e5/.5~ f#5/.5~ c#5/1' |"
         "b4/1~ d5/1~ g5/1~ b5/1 | a5/1.5~ g5/.5~ f#5/2' | g5/.5~ f#5/.5~ e5/.5~ g5/.5~ b5/1~ g5/1~ | e5/1~ f#5/.5~ g5/.5~ a5/2'", 1, .68), breath=.14, loud=[(0, 0.22), (5, 0.5), (8, 0.25), (11, 0.65), (15, 0.35), (16, 0.3), (19.5, 1), (21, 0.95), (24, 0.5), (26, 0.7), (29, 0.3), (32, 0.13)])
players("Small Wings", "Classical", "Groovy", "March Piccolo", 120, "g", "major", "I V I V-I",
    lead("d6/.5. b5/.25 c6/.25 d6/.5. g6/.5. d6/.5. b5/.5. g5/1. | a5/.5. f#5/.25 g5/.25 a5/.5. d6/.5. c6/.5. a5/.5. f#5/1. | g5/.25 a5/.25 b5/.25 c6/.25 d6/.5. e6/.5. d6/.5. b5/.5. g5/.5. b5/.5. | a5/.25 b5/.25 c6/.25 a5/.25 f#5/.5. d5/.5. g5/1.> r/1", 1, .74), struck=(1,))
players("Still Pond", "Ambient", "Transcendent", "Alto Flute at Dusk", 60, "e", "dorian", "i IV",
    lead("b3/1~ e4/1~ f#4/2~ | g4/1.5~ f#4/.5~ e4/2' | r/1 a4/1~ b4/.5~ a4/.5~ f#4/1~ | e4/3' r/1", 1, .5), breath=.22, soft=(8, 7))
players("Wooden Birds", "Folk", "Melancholic", "Bamboo Alto", 76, "d", "minor", "i VII",
    lead("a4/.5 c5/.5~ d5/2~ c5/.5~ a4/.5 | g4/.5~ a4/.5 f4/.5~ d4/2' r/.5 | d4/.5~ f4/.5~ g4/.5~ a4/1.5~ c5/.5~ a4/.5 | g4/.25~ a4/.25~ g4/.5~ f4/.5~ d4/2' r/.5", 1, .64), breath=.18, life=1.3)
players("Dust in Sunlight", "Classical", "Melancholic", "Singing Oboe", 70, "g", "minor", "i iv VII III VI iv V i",
    lead("d5/2~ bb4/1~ g4/1 | c5/1.5~ d5/.5~ eb5/2' | a4/1~ c5/1~ f5/1.5~ eb5/.5 | d5/3' d5/1 | g5/1.5~ f5/.5~ eb5/1~ bb4/1 | c5/1~ d5/.5~ eb5/.5~ g5/1~ eb5/1 | d5/1~ c5/.5~ bb4/.5~ a4/1~ f#4/1 | g4/4'", 1, .66), breath=.2, soft=(6, 5), build=.05)
players("Basket Dance", "Folk", "Groovy", "Snake Oboe", 100, "e", "phrygian", "i II",
    lead("b4/.5 c5/.25~ b4/.25 a4/.25~ g#4/.25~ a4/.5 b4/1.5~ g#4/.5 | f4/.25~ g#4/.25~ a4/.25~ g#4/.25 f4/.5~ e4/1.5' r/1 | b4/.5 d5/.25~ c5/.25 b4/.25~ a4/.25~ b4/.5 c5/1.5~ a4/.5 | g#4/.25~ a4/.25~ b4/.25~ a4/.25 g#4/.5~ e4/1.5' r/1", 1, .74), life=1.2)
players("Far Fields", "Cinematic", "Melancholic", "Lonely English Horn", 58, "f", "major", "I IV I V I",
    lead("a4/1.5~ c5/.5 c5/2~ | a4/1~ g4/.5~ f4/.5~ d4/2' | f4/1.5~ g4/.5~ a4/1~ c5/1 | g4/4' | a4/1.5~ c5/.5 c5/2~ | d5/1~ c5/.5~ a4/.5~ g4/1~ f4/1 | a4/1~ g4/.5~ d4/.5~ e4/1~ g4/1 | f4/4'", 1, .6), breath=.22, soft=(6, 6))
players("Midnight Barge", "Jazz", "Beautiful", "Swing Clarinet", 126, "c", "major", "I6 VI7 ii7 V7",
    lead("e4/.5 g4/.5 a4/.5 c5/.5~ e5/1.5~ d5/.5 | c#5/.5 a4/.5 e4/.5 g4/.5~ bb4/1.5 a4/.5 | f4/.5 a4/.5 c5/.5 d5/.5~ f5/1 e5/.5 d5/.5 | b4/.333~ c5/.333~ b4/.334 g4/.5 f4/.5 e4/1.5' r/.5 |"
         "e4/.5 g4/.5 c5/.5 e5/.5~ g5/1.5 e5/.5 | bb5/.5 a5/.5 g5/.5 e5/.5 c#5/1 a4/1 | d5/.5 f5/.5 a5/.5 f5/.5 b4/.5 d5/.5 g4/.5 b4/.5 | c5/1.5> g4/.5 c4/1.5' r/.5", 1, .72), swing=62, life=1.2)
players("Under the Stairs", "Cinematic", "Dark", "Bass Clarinet Shadows", 76, "a", "harmonic", "i VI V i",
    lead("a2/1~ c3/1~ e3/1~ d#3/1 | f3/2~ e3/1~ c3/1' | b2/1~ d3/1~ g#3/1~ f3/1 | e3/1~ c3/1~ a2/2'", 1, .5), soft=(7, 5), breath=.16)
players("Clockwork Stairs", "Cinematic", "Groovy", "Bass Clarinet Ostinato", 112, "a", "minor", "i i VI VII",
    lead("a2/.5> e3/.5 a3/.5 e3/.5 c4/.5> e3/.5 b3/.5 e3/.5 | a2/.5> e3/.5 a3/.5 e3/.5 c4/.5> b3/.5 a3/.5 e3/.5 | f2/.5> c3/.5 a3/.5 c3/.5 f3/.5> c3/.5 g3/.5 c3/.5 | g2/.5> d3/.5 b3/.5 d3/.5 g3/.5> d3/.5 b3/.5 d3/.5", 1, .74), struck=(1,), build=.06)
players("Grandfather's Joke", "Classical", "Groovy", "Comic Bassoon", 108, "c", "major", "I V bIII bVII bVI bII V I",
    lead("c3/.5. e3/.5. g3/.5. e3/.5. c3/.5. g2/.5. c3/1.> | b2/.5. d3/.5. g3/.5. b3/.5. d4/1.> g2/1.> | eb3/.5. g3/.5. bb3/.5. g3/.5. eb4/1.5> d4/.5. | bb3/.5. f3/.5. d3/.5. bb2/.5. bb1/2>' |"
         "ab2/.5. c3/.5. eb3/.5. ab3/.5. c4/.5. eb4/.5. ab4/1.> | f4/.5. db4/.5. ab3/.5. f3/.5. db3/2>' | d3/.25 e3/.25 f3/.25 g3/.25 a3/.25 b3/.25 c4/.25 d4/.25 f4/1.> g2/1.> | c3/.5. g2/.5. e2/.5. g2/.5. c2/1.5>' r/.5", 1, .76),
        struck=(1,), loud=[(0, 0.2), (2.9, 0.25), (3, 0.9), (4, 0.6), (6, 1), (8, 1), (8.1, 0.7), (10, 1), (12, 0.9), (16, 1), (16.1, 0.2), (18.9, 0.5), (19, 1), (24, 1), (24.1, 0.25), (26, 1), (28, 1), (28.1, 0.3), (29.9, 0.3), (30, 1), (32, 1)])
players("First Morning", "Classical", "Transcendent", "High Bassoon", 54, "a", "minor", "i",
    lead("c5/2.5~ b4/.25~ c5/.25~ b4/.5~ g4/.5~ | e4/.5~ b4/.5~ a4/3' | c5/1.5~ b4/.25~ c5/.25~ b4/.5~ g4/.5~ e4/.5~ b4/.5~ | a4/2~ g4/1~ a4/1'", 1, .5), breath=.24, soft=(8, 6), life=1.4)

players("Rooftop Slow", "Jazz", "Beautiful", "Smooth Soprano Sax", 78, "e", "minor", "i iv VII III",
    lead("b4/.5~ d5/.5~ e5/2~ f#5/.5~ g5/.5 | e5/.5~ d5/.5~ b4/1~ c5/2' | r/.5 a4/.5~ d5/.5~ f#5/.5 a5/1.5~ g5/.5~ | f#5/.5~ d5/.5~ b4/2.5' r/.5", 1, .68), soft=(6, 5), breath=.14, life=1.2)
players("Olive No. 2", "Jazz", "Beautiful", "Cool Alto Sax", 112, "bb", "major", "ii7 V7 Imaj7 vi7 ii7 V7 Imaj7 Imaj7",
    lead("r/.5 g4/.5 bb4/.5 d5/.5 f5/2~ | eb5/4' | r/.5 d5/.5 c5/.5 a4/.5 f4/2~ | g4/.5~ f4/.5~ d4/3' | r/.5 c4/.5 eb4/.5 g4/.5 bb4/2~ | a4/.5~ c5/.5~ f5/3' | d5/.5~ c5/.5~ a4/.5~ f4/.5 d4/.5 bb3/.5 f3/1~ | d3/4'", 1, .62),
        swing=58, loud=[(0, 0.25), (2, 0.5), (4, 0.75), (6, 1), (8, 0.45), (8.5, 0.2), (12, 0.12), (15.9, 0.3), (16, 0.35), (20, 0.8), (22, 1), (24, 0.9), (27, 0.6), (29, 0.95), (32, 0.12)])
players("Hot Corner", "Jazz", "Groovy", "Bebop Alto Sax", 176, "f", "major", "ii7 V7 I",
    lead("r/.5 d5/.5 f5/.5 a5/.5 g5/.5 f5/.5 e5/.5 d5/.5 | c#5/.5 e5/.5 bb4/.5 a4/.5 b4/.5 d5/.5 f5/.5 e5/.5~ | eb5/.5 db5/.5 bb4/.5 g4/.5 e4/.5 g4/.5 bb4/.5 db5/.5 | c5/.5 a4/.5 f4/.5 g4/.5 a4/1> r/1", 1, .76), swing=50, life=1.4, slides=False)
players("Strut", "Soul", "Groovy", "Funk Alto Sax", 104, "e", "dorian", "i7",
    lead("e4/.5.> g4/.25. a4/.25. r/.25 b4/.5. d5/.25. e5/1> r/.5 d5/.25. b4/.25. | a4/.25 bb4/.25 a4/.25. g4/.25. e4/.5. r/.5 d4/.25. e4/1> r/.75 | e4/.5.> g4/.25. a4/.25. r/.25 b4/.5. d5/.25. e5/.5 g5/.5> e5/.5 d5/.25. b4/.25. | a4/.25. g4/.25. a4/.25. b4/.25. a4/.25. g4/.25. e4/1.5> r/1", 1, .8), struck=(1,), life=1.3)
players("Street Light", "Jazz", "Melancholic", "Breathy Tenor Sax", 60, "c", "minor", "i iv VII V",
    lead("g3/.5~ c4/.5~ eb4/2~ d4/.5~ c4/.5 | ab3/1~ c4/.5~ f4/2' r/.5 | r/.5 bb3/.5~ d4/.5~ f4/.5~ ab4/1.5~ g4/.5~ | f4/.333~ eb4/.333~ d4/.334~ b3/1~ g3/2'", 1, .58), breath=.2, life=1.3, loud=[(0, 0.18), (3, 0.45), (4, 0.4), (5.6, 0.95), (7.5, 0.4), (8, 0.2), (10.5, 1), (12, 0.7), (14, 0.3), (16, 0.12)])
players("Jukebox Riot", "Pop", "Groovy", "Honking Tenor Sax", 150, "g", "mixolydian", "I7 IV7 V7 I7",
    lead("g3/.5> g3/.5. bb3/.25~ b3/.25 d4/.5. e4/.5. d4/.5. b3/.5. g3/.5. | c4/.5> c4/.5. eb4/.25~ e4/.25 g4/.5. a4/.5. g4/.5. e4/.5. c4/.5. | d4/.5> d4/.5. f#4/.5. a4/.5. c5/1> a4/.5. f4/.5. | g4/1> f4/.5. d4/.5. g3/1.5> r/.5", 1, .86), struck=(1,), life=1.3)
players("Basement Riff", "House", "Groovy", "Bari Riff", 122, "a", "minor", "i i VI VII",
    lead("a2/.5.> r/.25 a2/.25. c3/.5. e3/.5. r/.5 d3/.25. c3/.25. a2/.5. g2/.5. | a2/.5.> r/.25 a2/.25. c3/.5. e3/.5. g3/1> e3/.5. r/.5 | f2/.5.> r/.25 f2/.25. a2/.5. c3/.5. r/.5 d3/.25. c3/.25. a2/.5. f2/.5. | g2/.5.> r/.25 g2/.25. b2/.5. d3/.5. f3/.5 e3/.5 d3/.5 b2/.5", 1, .82), struck=(1,))

# ==============================================================================================
# Sections: everybody has a part
# ==============================================================================================
players("Open the Gates", "Classical", "Transcendent", "Trumpet Section", 96, "bb", "major", "I IV V I",
    lead("f5/.75> f5/.25 f5/1 bb5/1.5> a5/.5 | g5/1 eb5/1 bb5/2> | a5/.75> a5/.25 c6/1 a5/1 f5/1 | bb5/4>", 1, .82),
    part("d5/.75> d5/.25 d5/1 f5/1.5> f5/.5 | eb5/1 bb4/1 g5/2> | f5/.75> f5/.25 a5/1 f5/1 c5/1 | f5/4>", 16, .76),
    part("bb4/.75> bb4/.25 bb4/1 d5/1.5> c5/.5 | bb4/1 g4/1 eb5/2> | c5/.75> c5/.25 f5/1 c5/1 a4/1 | d5/4>", 2, .74),
        seats=(0, -30, 30), soft=(2, 3), build=.08)
players("Forest Chorale", "Classical", "Beautiful", "Horn Choir", 66, "f", "major", "I IV-V bIII bVI-bVII bV VII-bII bVI-V I",
    lead("a4/2~ c5/2~ | d5/2~ c5/2' | c5/2~ eb5/2~ | f5/2~ eb5/2~ | d#5/2~ b4/2' | e5/2~ c#5/2~ | c#5/2~ c5/2~ | c5/4'", 1, .66),
    part("f4/4~ | f4/2~ e4/2' | ab4/4~ | ab4/2~ g4/2' | f#4/4' | g#4/2~ f#4/2~ | f4/2~ e4/2~ | f4/4'", 16, .6),
    part("c4/4~ | bb3/2~ g3/2' | eb4/2~ c4/2~ | db4/2~ bb3/2' | b3/4~ | b3/2~ a#3/2' | ab3/2~ bb3/2~ | a3/4'", 7, .6),
    part("f3/4 | bb2/2~ c3/2' | ab2/4' | db3/2~ eb3/2' | b2/4' | e3/2~ f#3/2' | db3/2~ c3/2' | f2/4'", 6, .64),
        breath=.2, seats=(20, -20, 45, -45), loud=[(0, 0.4), (4, 0.55), (8, 0.8), (12, 1), (16, 0.85), (20, 0.95), (22, 1), (24, 0.75), (27, 0.9), (28.5, 1), (32, 0.15)])
players("Mountain Pass", "Cinematic", "Transcendent", "Horns Bells Up", 100, "d", "dorian", "i IV i VII",
    lead("d4/1> a4/2~ g4/.5~ a4/.5 | b4/1.5> a4/.5 g4/1 d4/1' | d4/1> a4/2~ c5/1~ | c5/1 b4/.5 a4/.5 g4/2>'", 1, .86),
    part("d3/2 f3/2 | g3/2 b3/2 | d3/2 a3/2 | c4/2 e4/2'", 16, .74), build=.08, level=-.12)
players("Procession in Stone", "Classical", "Dark", "Solemn Trombones", 58, "d", "minor", "i V i iv VI iv V i",
    lead("a3/2 a3/2 | a3/1.5~ g3/.5 e3/2' | f3/1 a3/1 d4/2~ | d4/1 c4/1 bb3/2' | d4/2 c4/1 bb3/1 | bb3/1.5~ a3/.5 g3/2' | a3/1 g3/1 e3/1 c#3/1 | d3/4'", 1, .64),
    part("f3/2 f3/2 | e3/2 c#3/2' | d3/2 f3/2 | g3/2 g3/2' | f3/2 f3/2 | g3/2 d3/2' | e3/2 c#3/1 a2/1 | a2/4'", 16, .58),
    part("d2/4 | a2/4' | d3/2 d3/1 c3/1 | bb2/2 g2/2' | bb2/2 a2/1 bb2/1 | g2/4' | a2/4 | d2/4'", 2, .64),
        breath=.2, soft=(4, 4))
players("The Hour Strikes", "Cinematic", "Dark", "Trombones of Doom", 92, "a", "phrygian", "i II i",
    part("[a1 a2 e3]/1> r/1 [a1 a2 e3]/.5> [a1 a2 e3]/.5> r/1 | [bb1 bb2 f3]/2> r/2 | [a1 a2 e3]/1> r/1 [a1 a2 e3]/.5> [a1 a2 e3]/.5> r/1 | [bb1 bb2 f3]/2> [a1 a2 e3]/2>", 5, .88),
    lead("r/2 a3/1~ c4/1~ | bb3/3 r/1 | r/2 a3/1~ e4/1~ | f4/2 e4/2", 1, .8), soft={5: (0, 5), 1: (5, 3)}, build=.1)
players("Crown and Column", "Cinematic", "Transcendent", "Full Brass", 88, "c", "major", "I V/3 vi IV I/5 V I",
    lead("g4/1 c5/2~ d5/1 | d5/1.5~ e5/.5 b4/2' | c5/1 e5/2~ g5/1 | f5/1.5~ e5/.5 c5/2' | e5/1 g5/2~ c6/1 | b5/1.5~ a5/.5 g5/2' | c6/4~ | c6/4'", 1, .78),
    part("e4/2 g4/2 | g4/2 g4/2' | e4/2 a4/2 | a4/2 a4/2' | c5/2 e5/2 | d5/2 d5/2' | g5/4~ | e5/4'", 16, .7),
    part("[g3 c4]/4 | [g3 d4]/4 | [a3 c4]/4 | [a3 c4]/4 | [c4 g4]/4 | [b3 g4]/4 | [c4 e4 g4]/4~ | [c4 e4 g4]/4", 2, .68),
    part("c2/2 c3/2 | b1/2 b2/2 | a1/2 a2/2 | f1/2 f2/2 | g1/2 g2/2 | g1/2 g2/2 | c2/4~ | c2/4", 6, .78), level=-.1, breath=.12, loud=[(0, 0.2), (6, 0.45), (8, 0.3), (15, 0.6), (16, 0.5), (20, 0.95), (23.9, 0.9), (24, 1), (25.5, 0.3), (28, 0.4), (32, 1)])
players("Engine of War", "Cinematic", "Groovy", "Brass Staccato", 132, "d", "minor", "i i VI VII",
    part(" | ".join(f"{k}/.5> {k}/.5 {k}/.25 {k}/.25 {k}/.5 {k}/.5> {k}/.5 {k}/.25 {k}/.25 {k}/.5" for k in ("[d2 d3]", "[d2 d3]", "[bb1 bb2]", "[c2 c3]")), 4, .76),
    lead("[a3 d4]/.5.> r/1 [a3 d4]/.5. r/1 [c4 f4]/1.> | r/.5 [a3 d4]/.5. r/1 [g3 c4]/1.> [a3 d4]/1. | [bb3 d4]/.5.> r/1 [bb3 d4]/.5. r/1 [d4 f4]/1.> | [c4 e4]/.5. [c4 e4]/.5. [e4 g4]/1.> [g4 c5]/1.> r/1", 5, .84),
        struck=(4, 5), build=.08, level=-.1)
players("Stage Left", "Soul", "Groovy", "Pop Horns", 112, "e", "dorian", "i7 IV9 i7 IV9",
    lead("e2/.5> r/.5 g2/.5 a2/.5 b2/.5> d3/.5 e3/1> | r/.5 [c#4 g4 b4]/.5> r/1 [c#4 f#4 a4]/1.5>' r/.5 | e2/.5> r/.5 g2/.5 a2/.5 bb2/.5 b2/.5 d3/1> | r/.5 [e5 a5 c#6]/.5> r/.5 [c#5 g5 b5]/2>' r/.5 |"
         "[e3 b3 g4 d5]/3.5> r/.5 | [a4 c#5 g5]/.5> r/.5 [b4 e5 a5]/.5> r/.5 [e5 g5 c#6]/1.5>' r/.5 | b5/.5 a5/.5 g5/.5 e5/.5 d5/.5 b4/.5 a4/.5 g4/.5 | e4/.5 d4/.5 b3/.5 g3/.5 e3/.5> [e2 b2 g3 d4]/1>' r/.5", 1, .84),
        slides=False, loud=[(0, 0.95), (4, 0.9), (8, 0.5), (12, 0.9), (13, 1), (15.9, 1), (16, 0.12), (19.5, 1), (20, 1), (24, 1), (24.1, 0.5), (30, 0.6), (30.1, 1), (32, 1)])
players("Backline Shout", "Soul", "Groovy", "Falling Horns", 100, "g", "mixolydian", "I7 IV7",
    lead("[b3 f4 g4]/.5.> [b3 f4 g4]/1> r/.5 d4/.25. f4/.25. g4/.5. r/1 | [c4 e4 bb4]/1.5> r/.5 [c4 e4 bb4]/.5. [bb3 e4 g4]/1.5> | r/1 [b3 f4 g4]/.5.> [b3 f4 g4]/1.5> r/1 | [c4 e4 bb4]/.5. [c4 e4 bb4]/.5. [d4 f#4 c5]/.5. [d4 f#4 c5]/2.5>", 1, .84), struck=(1,), life=1.2)
players("Mirror Ball", "House", "Groovy", "Disco Horns", 122, "a", "minor", "i iv VII III",
    lead("a4/.5. c5/.5. e5/.5. a5/1> g5/.5. e5/.5. r/.5 | d5/.5. f5/.5. a5/.5. d6/1> c6/.5. a5/.5. r/.5 | b5/.25. a5/.25. g5/.5. d5/.5. g5/1> f5/.5. d5/.5. r/.5 | e5/.5. g5/.5. c6/2> r/1", 5, .82, octaves=True),
    part("r/3.5 [a3 c4 e4]/.5. | r/3.5 [a3 d4 f4]/.5. | r/3.5 [b3 d4 g4]/.5. | r/3.5 [c4 e4 g4]/.5.", 4, .72), struck=(4, 5))
players("Satin Curtain", "Jazz", "Beautiful", "Velvet Saxes", 72, "f", "major", "Imaj7 vi7 ii7 V7 Imaj7 IV7 Imaj7",
    lead("a4/1.5~ c5/.5~ e5/2~ | d5/1~ c5/1~ a4/2' | bb4/1.5~ d5/.5~ f5/2~ | e5/1~ d5/1~ bb4/2' | a4/1.5~ c5/.5~ e5/1~ g5/1~ | f5/1~ d5/1~ bb4/2' | c5/4~ | c5/4'", 1, .64),
    part("e4/2~ g4/2~ | f4/4' | f4/2~ a4/2~ | bb4/2~ e4/2' | e4/2~ g4/2~ | ab4/4' | g4/4~ | g4/4'", 16, .56),
    part("c4/4~ | c4/4' | d4/4~ | d4/4' | c4/4~ | d4/4' | e4/4~ | e4/4'", 7, .54),
    part("f2/4 | d3/4' | g2/4 | c3/4' | f2/4 | bb2/4' | f2/4~ | f2/4'", 6, .58), breath=.16, soft=(6, 5))
players("Count Me In", "Jazz", "Groovy", "Sax Riffs", 148, "bb", "mixolydian", "I7 I7 IV7 I7",
    lead("[d4 f4 ab4 bb4]/.5. [d4 f4 ab4 bb4]/1 r/.5 [eb4 g4 bb4 c5]/.5. [d4 f4 ab4 bb4]/1> r/.5 | r/2 f4/.5. ab4/.5. bb4/.5. db5/.5. | [db4 eb4 g4 bb4]/.5. [db4 eb4 g4 bb4]/1 r/.5 [eb4 ab4 bb4 c5]/.5. [db4 eb4 g4 bb4]/1> r/.5 | r/.5 [d4 f4 ab4 bb4]/.5. r/1 [d4 f4 ab4 bb4]/1.5> r/.5", 2, .78), swing=60, struck=(2,))
players("Four Coats", "Jazz", "Melancholic", "Sax Quartet", 76, "g", "minor", "i VI iv V i VI iv-V i",
    lead("d5/1~ g5/1.5~ f5/.5~ d5/1~ | d5/2~ bb4/2' | c5/1~ eb5/1~ g5/1~ eb5/1~ | d5/2~ c5/2' | bb4/1~ d5/1.5~ c5/.5~ bb4/1~ | bb4/1~ g4/1~ eb5/2' | c5/1~ eb5/1~ d5/1~ c5/1 | bb4/4'", 1, .66),
    part("bb4/4~ | bb4/2~ g4/2' | g4/4~ | f#4/4' | g4/2~ f4/2~ | eb4/4' | g4/2~ f#4/2 | g4/4'", 16, .58),
    part("g4/2~ d4/2~ | eb4/4' | eb4/2~ c4/2~ | a3/2~ d4/2' | d4/4~ | bb3/4' | eb4/2~ c4/2 | d4/4'", 7, .56),
    part("g2/4 | eb3/4' | c3/4 | d3/4' | g2/2~ bb2/2 | eb3/2~ g2/2' | c3/2 d3/2 | g2/4'", 6, .6), breath=.18, seats=(-40, -15, 15, 40), loud=[(0, 0.22), (5, 0.6), (8, 0.25), (10.5, 0.9), (14, 0.4), (16, 0.3), (18, 0.55), (22, 1), (24, 0.7), (28, 0.35), (32, 0.13)])
players("Phase and Turn", "Classical", "Groovy", "Minimal Sax Quartet", 132, "d", "dorian", "i",
    lead("a4/.5. d5/.5. e5/.5. a4/.5. d5/.5. a4/.5. e5/.5. d5/.5. | a4/.5. d5/.5. f5/.5. a4/.5. d5/.5. a4/.5. f5/.5. d5/.5.", 4, .7, times=2),
    part("f4/.75. a4/.75. f4/.5. a4/.75. f4/.75. a4/.5.", 2, .64, times=4),
    part("d4/1.5. c4/1.5. d4/1.", 5, .62, times=4),
    part("d3/3 a2/1 | d3/2.5 c3/1.5 | b2/3 a2/1 | g2/4", 1, .7), struck=(2, 4, 5), slides=False, seats=(-45, -15, 45, 15))
players("Garden Party", "Classical", "Groovy", "Playful Quintet", 116, "g", "major", "I IV V I",
    lead("d5/.25 e5/.25 d5/.5. b5/.5. a5/.25 g5/.25 d5/.5. b4/.5. g5/1. | e5/.25 f#5/.25 g5/.5. c6/.5. b5/.25 a5/.25 g5/.5. e5/.5. c5/1. | d5/.5. f#5/.5. a5/.5. c6/.5. b5/.25 a5/.25 g5/.25 f#5/.25 e5/.25 d5/.25 c5/.25 a4/.25 | b4/.5. d5/.5. g5/1.> r/2", 1, .72),
    part("r/.5 b4/.5. r/.5 b4/.5. r/.5 b4/.5. r/.5 b4/.5. | r/.5 c5/.5. r/.5 c5/.5. r/.5 c5/.5. r/.5 e4/.5. | r/.5 a4/.5. r/.5 a4/.5. r/.5 a4/.5. r/1 | r/.5 g4/.5. b4/1.> r/2", 4, .58),
    part("r/.5 g4/.5. r/.5 g4/.5. r/.5 g4/.5. r/.5 g4/.5. | r/.5 g4/.5. r/.5 g4/.5. r/.5 g4/.5. r/.5 g4/.5. | r/.5 f#4/.5. r/.5 f#4/.5. r/.5 f#4/.5. r/1 | r/.5 d4/.5. g4/1.> r/2", 2, .56),
    part("g2/1. d3/1. g2/1. b2/1. | c3/1. g2/1. c3/1. e3/1. | d3/1. a2/1. d3/.5. c3/.5. b2/.5. a2/.5. | g2/.5. d3/.5. g2/1.> r/2", 5, .68), struck=(1, 2, 4, 5), seats=(-40, -15, 15, 40))
players("Meadow Road", "Classical", "Beautiful", "Pastoral Quintet", 72, "f", "major", "I IV I V vi IV V I",
    lead("c5/1.5~ d5/.5~ f5/2~ | d5/1~ bb4/1~ f5/2' | a5/1.5~ g5/.5~ f5/1~ c5/1 | g5/4' | f5/1.5~ e5/.5~ d5/1~ a4/1 | bb4/1~ d5/1~ f5/2' | e5/1~ d5/.5~ c5/.5~ bb4/1~ g4/1 | a4/4'", 1, .62),
    part("a4/4~ | bb4/4' | c5/2~ a4/2 | c5/4' | a4/4~ | f4/2~ bb4/2' | g4/2~ e4/2 | f4/4'", 16, .54),
    part("f4/4~ | f4/4' | f4/4~ | e4/4' | f4/4~ | d4/4' | c4/4 | c4/4'", 7, .52),
    part("f3/4~ | bb2/4' | f3/4~ | c3/4' | d3/4~ | bb2/4' | c3/4 | f2/4'", 6, .56), breath=.2, seats=(-35, -10, 10, 35), loud=[(0, 0.2), (6, 0.45), (8, 0.4), (9.5, 1), (12, 0.75), (15, 0.3), (16, 0.25), (22, 0.8), (24, 0.45), (28, 0.3), (32, 0.12)])
players("Reeds at Dawn", "Cinematic", "Transcendent", "Woodwind Chords", 70, "e", "major", "I iii IV I/3 ii IV V I",
    part("[g#4 b4 e5]/4 | [g#4 b4 d#5]/4 | [a4 c#5 e5]/4 | [g#4 b4 e5]/4' | [f#4 a4 c#5]/4 | [a4 c#5 e5]/4 | [f#4 b4 d#5]/4 | [g#4 b4 e5]/4'", 3, .54),
    lead("r/2 b5/2~ | g#5/4' | r/1 e5/1~ a5/2~ | g#5/4' | r/2 f#5/1~ a5/1~ | c#6/3~ b5/1~ | b5/2~ a5/1~ f#5/1 | g#5/4'", 1, .6),
    part("e3/4 | g#3/4 | a3/4 | g#3/4' | f#3/4 | a3/4 | b3/4 | e3/4'", 16, .54), breath=.18, soft=(7, 6), apart=.024)
players("Startled Birds", "Cinematic", "Groovy", "Woodwind Flurry", 126, "a", "minor", "i VI iv V",
    lead("a4/.25 b4/.25 c5/.25 d5/.25 e5/.25 f5/.25 g5/.25 a5/.25 b5/.25 c6/.25 b5/.25 a5/.25 e5/1.> | f5/.25 e5/.25 f5/.25 a5/.25 c6/.25 a5/.25 f5/.25 c5/.25 a4/1.> r/1 | d5/.25 e5/.25 f5/.25 g5/.25 a5/.25 b5/.25 c6/.25 d6/.25 c6/.25 a5/.25 f5/.25 d5/.25 a4/1.> | b4/.25 c5/.25 d5/.25 e5/.25 f5/.25 g#5/.25 b5/.25 d6/.25 e6/1.> r/1", 1, .72),
    part("[a3 e4]/1. r/2 [c4 e4]/1. | [f3 c4]/1. r/1 [a3 c4]/1. r/1 | [d3 a3]/1. r/2 [f3 a3]/1. | [e3 b3]/1. r/1 [e3 g#3 d4]/1.> r/1", 4, .7), struck=(1, 4), slides=False)
players("Velvet Hall", "Ambient", "Beautiful", "Flugelhorn Choir", 62, "c", "major", "Imaj7 vi7 IVmaj7 V",
    lead("e5/2~ d5/1~ b4/1~ | c5/4' | a4/2~ c5/1~ e5/1~ | d5/4'", 1, .58),
    part("b4/4~ | g4/4' | e4/4~ | g4/4'", 16, .5), part("g4/4~ | e4/4' | c4/4~ | b3/4'", 7, .5), part("c4/4~ | a3/4' | f3/4~ | g3/4'", 6, .54), breath=.2, soft=(7, 6), apart=.026)

# ==============================================================================================
# The pipe organ
# ==============================================================================================
players("Chorale at Six", "Classical", "Beautiful", "Hymn Organ", 80, "g", "major", "I V vi iii IV I V I",
    lead("b4/1 b4/1 d5/1 b4/1 | a4/1 d5/1 a4/2' | g4/1 b4/1 e5/1 d5/1 | b4/1 a4/1 b4/2' | c5/1 b4/1 a4/1 g4/1 | b4/1 d5/1 g5/2' | f#5/1 e5/.5 d5/.5 c5/1 a4/1 | g4/4'", 1, .78),
    part("r/4 | r/4 | e4/1 g4/1 g4/1 g4/1 | f#4/2 f#4/2' | e4/1 g4/1 e4/1 e4/1 | g4/1 g4/1 b4/2' | a4/1 g4/1 f#4/1 f#4/1 | d4/4'", 16, .74),
    part("r/4 | r/4 | b3/1 d4/1 b3/1 b3/1 | d4/1 d4/1 d4/2' | c4/1 d4/1 c4/1 b3/1 | d4/1 b3/1 d4/2' | d4/1 b3/1 a3/1 c4/1 | [b3 d4 g4 b4]/4'", 7, .74),
    part("g3/1 g3/1 f#3/1 g3/1 | d3/1 d3/1 d3/2' | e3/1 d3/1 e3/1 g3/1 | b2/2 b2/2' | [c2 c3]/1 [g1 g2]/1 [a1 a2]/1 [e2 e3]/1 | [g1 g2]/2 [g1 g2]/2' | [d2 d3]/1 [e2 e3]/1 [d2 d3]/2 | [g1 g2]/4'", 6, .78), apart=.006, life=.5, organ=True, loud=[(0, 0.53), (8, 0.6), (14, 0.75), (16, 0.7), (22, 1), (32, 1)])
players("Stone Toccata", "Classical", "Dark", "Toccata Organ", 112, "d", "harmonic", "i iv V i",
    lead("a5/.25 g5/.25 a5/1.5> r/.5 g5/.25 f5/.25 e5/.25 d5/.25 c#5/.25 d5/.25 | r/.5 d5/.25 f5/.25 g5/.25 bb5/.25 d6/.25 bb5/.25 g5/.25 f5/.25 d5/.25 bb4/.25 g4/1 | a4/.25 c#5/.25 e5/.25 g5/.25 a5/.25 g5/.25 e5/.25 c#5/.25 bb5/.25 g5/.25 e5/.25 c#5/.25 a5/.25 g5/.25 e5/.25 c#5/.25 | d5/.25 f5/.25 a5/.25 d6/.25 a5/.25 f5/.25 d5/.25 a4/.25 d5/2'", 1, .84),
    part("[d3 a3 d4 f4]/2 [d3 a3 d4 f4]/2 | [g2 d4 g4]/4 | [a2 e4 g4]/4 | [d2 d3 a3 d4 f4]/4", 16, .84), apart=.012, life=.4, organ=True, loud=[(0, 1), (3.9, 1), (4, 0.53), (8, 0.6), (11.9, 1), (16, 1)])
players("Pedal and Sky", "Cinematic", "Transcendent", "Space Organ", 96, "a", "minor", "i VI III VII",
    lead(" | ".join(f"{a}/.5 {b}/.5 {c}/.5 {b}/.5 {d}/.5 {b}/.5 {c}/.5 {b}/.5" for a, b, c, d in (("a4", "e5", "c5", "g5"), ("a4", "f5", "c5", "g5"), ("g4", "e5", "c5", "g5"), ("g4", "d5", "b4", "g5"))), 1, .74),
    part("[a2 e3 a3]/4~ | [f2 c3 a3]/4~ | [c3 g3 c4]/4~ | [g2 d3 b3]/4", 16, .76), apart=.004, life=.3)
players("Slow Light", "Ambient", "Transcendent", "Meditation", 56, "d", "major", "Iadd9 vi7 IVmaj7 I/3 ii7 Vsus V I",
    part("[f#4 a4 e5]/4~ | [f#4 a4 d5]/4~ | [f#4 b4 d5]/4~ | [f#4 a4 d5]/4~ | [g4 b4 d5]/4~ | [g4 a4 d5]/4~ | [g4 a4 c#5]/4~ | [f#4 a4 d5]/4", 1, .7),
    part("d3/4~ | b2/4~ | g2/4~ | f#2/4~ | e2/4~ | a2/4~ | a2/4~ | d2/4", 16, .72), part("r/2 a5/2 | r/2 f#5/2 | r/2 b5/2 | r/2 a5/2 | r/2 g5/2 | r/2 e5/2 | r/2 e5/2 | r/2 a5/2", 7, .7), apart=.01, life=.4, organ=True, loud=[(0, 0.53), (6, 0.62), (12, 0.55), (19, 1), (24, 1), (32, 0.53)])
players("Village Wedding", "Folk", "Groovy", "Old Village Organ", 108, "c", "major", "I V I IV-V-I",
    lead("g4/.5 c5/.5 e5/.5 c5/.5 g5/1 e5/1 | f5/.5 d5/.5 b4/.5 d5/.5 g4/1 g4/.5 a4/.5 | c5/.5 e5/.5 g5/.5 e5/.5 c6/1 g5/1 | a5/.5 f5/.5 b4/.5 d5/.5 c5/2'", 1, .76),
    part("[c4 e4]/1. [g3 e4]/1. [c4 e4]/1. [g3 e4]/1. | [b3 f4]/1. [g3 f4]/1. [b3 f4]/1. [g3 f4]/1. | [c4 e4]/1. [g3 e4]/1. [c4 e4]/1. [g3 e4]/1. | [c4 f4]/1. [b3 f4]/1. [c4 e4]/2'", 16, .7), apart=.008, life=.4)

# ==============================================================================================
# Players and synth together
# ==============================================================================================
players("One Breath", "Ambient", "Beautiful", "Breathing Brass Pad", 80, "a", "minor", "i7 VImaj7 IIImaj7 VII",
    part("[g3 c4 e4]/4~ | [a3 c4 e4]/4' | [g3 b3 e4]/4~ | [g3 b3 d4]/4'", 1, .6), part("a2/4~ | f2/4' | c3/4~ | g2/4'", 16, .66),
    lead("r/2 b4/1~ c5/1~ | e5/4' | r/2 d5/1~ e5/1~ | b4/4'", 7, .62), apart=.024, auto=[("Cutoff", "Swell", "2 bars", .25)], loud=[(0, 0.15), (4.5, 0.65), (8, 0.15), (12.5, 1), (16, 0.2)])
players("Neon Bells", "Trance", "Transcendent", "Trumpet Saw Lead", 134, "a", "minor", "i VI III VII i VI III VII",
    lead("a3/.75 e4/.75 a4/1~ g4/.5~ e4/1 | f3/.75 a3/.75 c4/1~ d4/.5~ e4/1 | g3/.75 c4/.75 e4/1~ d4/.5~ c4/1 | g3/.75 b3/.75 d4/1.5~ e4/.5~ g4/.5 |"
         "a4/.75 e5/.75 a5/1~ g5/.5~ e5/1 | f5/.75 a5/.75 c6/1~ b5/.5~ a5/1 | g5/.75 e5/.75 c5/1~ g4/.5~ e4/1 | d4/.75 b3/.75 g3/1.5~ e3/1'", 1, .8),
        life=.7, breath=0, loud=[(0, 0.6), (4, 0.85), (8, 0.3), (14, 0.9), (16, 0.6), (21, 1), (24, 1), (28, 0.5), (32, 1)])
players("Stab Exchange", "House", "Groovy", "House Sax Stabs", 124, "f", "minor", "i7 iv7",
    part("[ab3 c4 eb4 f4]/.5> r/1 [ab3 c4 eb4 f4]/.5 r/.5 [ab3 c4 eb4 f4]/.75> r/.75 | r/.5 [ab3 c4 eb4 f4]/.5 r/1 [bb3 db4 eb4 g4]/1.5> r/.5 | [ab3 bb3 db4 f4]/.5> r/1 [ab3 bb3 db4 f4]/.5 r/.5 [ab3 bb3 db4 f4]/.75> r/.75 | r/.5 [ab3 bb3 db4 f4]/.5 r/.5 [g3 bb3 c4 eb4]/2> r/.5", 2, .8), struck=(2,), life=.9, loud=[(0, 0.95), (4, 0.6), (8, 0.7), (12, 0.8), (15, 1), (16, 1)])
players("Brown Paper Beat", "Hip-hop", "Melancholic", "Dusty Tenor Loop", 86, "d", "minor", "i7 iv7",
    lead("r/.5 a4/.5~ c5/.5~ a4/.5 f4/1.5~ d4/.5 | r/1 g4/.5~ bb4/.5~ d5/1~ c5/1' | r/.5 a4/.5~ c5/.5~ d5/.5 a4/1.5~ f4/.5 | g4/.5~ f4/.5~ d4/2' r/1", 1, .6), swing=40, soft=(7, 7))
players("Slow Machine", "Cinematic", "Dark", "Braam", 100, "d", "minor", "i VI",
    part("[d2 d3 a3 d4]/3.5> r/.5 | r/2 [d3 a3 d4]/2~ | [bb1 bb2 f3 bb3 d4]/3.5> r/.5 | [c2 c3 g3 c4 e4]/1.5> [c2 c3 g3 c4 e4]/.5> [d2 d3 a3 d4 a4]/2>", 5, .9), loud=[(0, 1), (0.8, 0.75), (2, 0.6), (3.4, 0.9), (6, 0.12), (7.9, 0.85), (8, 1), (8.8, 0.75), (10, 0.55), (11.4, 0.9), (12, 0.95), (14, 1), (16, 1)])
players("Rubber Reed", "House", "Groovy", "Brass Rubber Bass", 124, "a", "minor", "i i VI VII",
    lead("a2/.75~ a2/.25 e3/.5~ g3/.5 r/.5 a2/.5~ c3/.5 d3/.5 | a2/.75~ a2/.25 g3/.5~ e3/.5 r/.5 d3/.5~ c3/.5 g2/.5 | f2/.75~ f2/.25 c3/.5~ e3/.5 r/.5 f2/.5~ a2/.5 c3/.5 | g2/.75~ g2/.25 d3/.5~ f3/.5 r/.5 g2/.5~ b2/.5 d3/.5", 1, .8), struck=(1,), life=.8, loud=[(0, 0.7), (2, 0.85), (4, 0.55), (8, 0.8), (12, 0.6), (16, 1)])
players("Hold the Chord", "Trance", "Transcendent", "Anthem Horn Pad", 136, "a", "minor", "i VI III VII x2",
    part("[c4 e4 a4]/4~ | [c4 f4 a4]/4~ | [c4 e4 g4]/4~ | [b3 d4 g4]/4 | [e4 a4 c5]/4~ | [f4 a4 c5]/4~ | [e4 g4 c5]/4~ | [d4 g4 b4]/4", 1, .72), part("a2/4~ | f2/4~ | c3/4~ | g2/4 | a2/4~ | f2/4~ | c3/4~ | g2/4", 16, .76), life=.6, auto=[("Cutoff", "Rise", "Whole phrase", .35)], loud=[(0, 0.2), (12, 0.55), (16, 0.35), (20, 0.6), (28, 1), (32, 1)])


# ==============================================================================================
# For many sounds each (28 Dec 2026). The first name is the sound it was written on; every one of them opens with it on the page, switched off.
# ==============================================================================================
def shared(name, genre, mood, sounds, *rest, **kw):
    names = [s.strip() for s in sounds.split(";")]
    players(name, genre, mood, names[0], *rest, **kw)
    PHRASES[-1]["also"] = names[1:]


shared("Letter Home", "Classical", "Beautiful", "Concert Trumpet; Offstage Trumpet; Bucket Trumpet; Cup Mute Trumpet; Straight Mute Trumpet; Warm Flugelhorn; Bright Flugelhorn; Flugelhorn Scoops; Flugelhorn at the Window; Concert Oboe; Shepherd's Oboe; Dry Oboe; English Horn; Desert Horn; Close English Horn; Concert Clarinet; Whispering Clarinet; Bedroom Clarinet; Gliding Clarinet; Soprano Sax; Soprano Sax Far Off; Classical Alto Sax",
    76, "c", "major", "I V vi IV I ii V I",
    lead("g4/1~ c5/1.5~ d5/.5~ e5/1 | d5/1.5~ b4/.5~ g4/2' | a4/1~ c5/1~ e5/1.5~ d5/.5~ | c5/1~ a4/3' | g4/1~ c5/1~ e5/1~ g5/1 | f5/1.5~ e5/.5~ d5/2' | b4/1~ d5/1~ f5/1~ e5/.5~ d5/.5~ | c5/4'", 1, .64),
        breath=.18, loud=[(0, .2), (4, .45), (8, .3), (12, .55), (16, .45), (19.5, 1), (21, .9), (24, .5), (26.5, .7), (28, .4), (32, .13)])
shared("Corner Store", "Jazz", "Groovy", "Jazz Trumpet; Growling Trumpet; Pop Trumpet; Lead Trumpet; Dancing Clarinet; Wedding Clarinet; Alto Sax; Eighties Sax Solo; House Sax; Screaming Alto Sax; Searching Soprano Sax",
    118, "f", "mixolydian", "I7 IV7 I7 V7 I7 IV7 ii7-V7 I",
    lead("r/.5 c5/.5. a4/.5. c5/.5. d5/1> c5/.5. a4/.5. | ab4/.5~ bb4/.5. d5/.5. f5/1.> r/.5 d5/.5. bb4/.5. | r/.5 c5/.5. a4/.5. c5/.5. eb5/1> d5/.5. c5/.5. | bb4/.5. g4/.5. e4/.5. g4/.5. f4/1>' r/1 |"
         "f5/1.5>~ eb5/.5 c5/.5. a4/.5. r/1 | d5/.5. f5/.5. ab5/1> f5/.5. d5/.5. bb4/1 | g4/.5. bb4/.5. d5/.5. f5/.5. e5/.5. c5/.5. bb4/.5. g4/.5. | a4/.5. c5/.5. f5/1.5>' r/1.5", 1, .78), swing=58, life=1.3,
        loud=[(0, .55), (5, .8), (8, .5), (12, .7), (14, .4), (16, .95), (21, 1), (24, .5), (30, .95), (32, .8)])
shared("River Bend", "Cinematic", "Melancholic", "Concert Trombone; Trombone in a Cup; Jazz Trombone; Plunger Trombone; Blazing Trombone; Falling Trombone; Concert Horn; Dream Horn; Stopped Horn; Muted Horn; Trembling Horn; Baritone Horn; Sad Baritone; Tuba Lullaby; Concert Bassoon; Dry Bassoon; Alto Flute; Alto Flute Close; Low Flute; Tenor Sax; Late Tenor Sax; Mellow Bari",
    68, "d", "minor", "i VII VI V i iv V i",
    lead("a3/1.5~ d4/.5~ f4/2~ | e4/1~ d4/.5~ c4/.5~ g3/2' | bb3/1.5~ c4/.5~ d4/1~ f4/1 | e4/1.5~ d4/.5~ c#4/2' | d4/1~ a3/1~ f3/1~ a3/1 | bb3/1.5~ a3/.5~ g3/2' | a3/1~ c#4/1~ e4/1~ g4/.5~ e4/.5~ | d4/4'", 1, .62),
        breath=.2, loud=[(0, .2), (3, .55), (8, .3), (11, .8), (14, .45), (16, .35), (20, .25), (27, 1), (28.5, .6), (32, .13)])
shared("Loading Dock", "Soul", "Groovy", "Bass Trombone; Menacing Bass Trombone; Bass Trombone Muted; Concert Tuba; Tuba Bass; Grumbling Tuba; Bass Clarinet; Barking Bass Clarinet; Dark Bassoon; Baritone Sax; Growling Bari; Bari Bass Line; Bari Wall; Tuba Quartet; Low Clarinets; Bassoon Band; Hard Tenor Sax",
    104, "e", "minor", "i i VI-VII i",
    lead("e2/.5.> r/.25 e2/.25. g2/.5. a2/.5. bb2/.25~ b2/.25. r/.5 d3/.5. b2/.5. | a2/.5. g2/.5. e2/1> r/.5 d2/.5. e2/.5. g2/.5. | c3/.75> c3/.25 b2/.5. g2/.5. d3/.75> d3/.25 c3/.5. a2/.5. | b2/.5. g2/.5. f#2/.5. d2/.5. e2/1.5>' r/.5", 1, .82),
        struck=(1,), life=1.2, loud=[(0, .7), (6, .9), (8, .6), (12, .95), (16, 1)])
shared("Paper Boats", "Classical", "Groovy", "Bird Flute; Whistling Piccolo; Concert Piccolo; Fluttering Flute; Flute to Horn; Flute Pluck; Oboe and Its Double",
    112, "g", "major", "I ii-V I V-I",
    lead("d5/.5. g5/.25 a5/.25 b5/.5. g5/.5. d5/.5. b4/.5. d5/1. | e5/.5. a5/.25 b5/.25 c6/.5. a5/.5. f#5/.5. d5/.5. e5/.5. f#5/.5. | g5/.25 f#5/.25 g5/.25 a5/.25 b5/.5. d6/.5. c6/.25 b5/.25 a5/.25 g5/.25 e5/1. | f#5/.5. a5/.5. d5/.5. f#5/.5. g5/1.> r/1", 1, .7),
        struck=(1,), slides=False, loud=[(0, .4), (6, .65), (8, .5), (10, .9), (12, .6), (16, .8)])
shared("Last Train", "Jazz", "Melancholic", "Slowed Sax; Tenor Machine; Sax to Voice; Clarinet to Saw; Plunger Synth",
    84, "c", "minor", "i7 iv7 i7 i7 VImaj7 iv7 VI-V7 i",
    lead("r/.5 g4/.5~ bb4/.5~ c5/.5 eb5/1.5~ d5/.25~ c5/.25 | bb4/.5~ c5/.5~ ab4/1~ f4/1.5' r/.5 | r/.5 g4/.5~ bb4/.5~ c5/.5 f5/1~ eb5/.5~ c5/.5 | bb4/.25~ c5/.25~ bb4/.5~ g4/2.5' r/.5 |"
         "c5/.5~ eb5/.5~ g5/2~ f5/.5~ eb5/.5 | f5/.5~ eb5/.5~ c5/1~ ab4/1.5' r/.5 | ab4/.5~ c5/.5~ eb5/1~ d5/.5~ b4/.5~ g4/1 | c4/.5~ g4/.5~ c5/2.5' r/.5", 1, .62),
        breath=.14, life=1.3, loud=[(0, .25), (3, .6), (6, .35), (10, .65), (14, .3), (18, 1), (20, .85), (24, .45), (26, .6), (28, .3), (32, .13)])
shared("Banner Day", "Classical", "Transcendent", "Bright Trumpet Section; Muted Trumpet Section; Fluttering Trumpets; Trumpets Far Away; Trumpets in Cups; Harmon Trio; Double Tongued Trumpets; Choir of Trumpets; Electric Trumpet; Trumpet Start, Glass Body; Trumpet Laser; Flute Choir; Flutes in Glass; Oboe Band",
    112, "bb", "major", "I ii-V vi V-I",
    lead("f5/.5> f5/.25 f5/.25 bb5/1 a5/.5 g5/.5 f5/1 | g5/.5 eb5/.5 c5/1 f5/2>' | d5/.5> d5/.25 d5/.25 g5/1 f5/.5 eb5/.5 d5/1 | c5/.5 d5/.5 eb5/.5 f5/.5 d5/2>'", 1, .8),
    part("d5/.5> d5/.25 d5/.25 f5/1 f5/.5 eb5/.5 d5/1 | eb5/.5 c5/.5 g4/1 c5/2>' | bb4/.5> bb4/.25 bb4/.25 d5/1 d5/.5 c5/.5 bb4/1 | a4/.5 bb4/.5 c5/.5 c5/.5 bb4/2>'", 16, .74),
    part("bb4/.5> bb4/.25 bb4/.25 d5/1 c5/.5 bb4/.5 bb4/1 | c5/.5 g4/.5 eb4/1 a4/2>' | g4/.5> g4/.25 g4/.25 bb4/1 bb4/.5 g4/.5 g4/1 | f4/.5 f4/.5 a4/.5 a4/.5 f4/2>'", 2, .72),
        struck=(1, 2, 16), seats=(0, -30, 30), loud=[(0, .8), (4, .7), (7.9, 1), (8, .4), (12, .6), (16, 1)])
shared("Long Shadows", "Cinematic", "Dark", "Brass Swells; Quiet Brass; Muted Brass; Brass in the Church; Legato Brass; Trembling Brass; Horn Section; Stopped Horn Section; Soft Horn Chords; Horns and Horizon; Trombone Section; Trombones in Buckets; Sliding Trombones; Trombone Sunrise; Swelling Saxes; Sax Quartet Soft; Sax Quartet in a Tunnel; Clarinet Choir; Reed Choir; Woodwinds in the Mist",
    60, "e", "minor", "i VI III VII i iv VImaj7 V",
    lead("b4/2~ e5/2~ | e5/2~ d5/2' | b4/2~ d5/2~ | d5/2~ a4/2' | b4/2~ g5/2~ | e5/2~ c5/2' | c5/2~ b4/2~ | b4/4'", 1, .62),
    part("g4/4 | g4/4' | g4/4~ | f#4/4' | g4/4~ | a4/4' | g4/4~ | f#4/4'", 16, .56), part("e4/4~ | c4/4' | d4/4 | d4/4' | e4/4 | e4/2~ c4/2' | e4/4~ | d#4/4'", 7, .56), part("e2/4 | c3/4' | g2/4 | d3/4' | e2/4 | a2/4' | c3/4 | b2/4'", 6, .6),
        breath=.2, seats=(15, -20, 35, -40), balance={1: .05, 6: -.2, 7: -.15, 16: -.1}, loud=[(0, .13), (3.5, .5), (8, .2), (12, .6), (15.9, .25), (16, .3), (19, 1), (22, .8), (24, .4), (28, .5), (32, .12)])
shared("Rush Hour", "Soul", "Groovy", "Brass Stabs; Tight Horn Stabs; Soul Horns; Shaking Horns; Ska Horns; Scooping Horns; Big Band Saxes; Shouting Saxes; Growling Saxes; Epic Brass; Synth Brass and Horns; Horns Plus Octave Saw; Vocoder Horns; Filtered Horn Loop; Saxes in a Bell Jar",
    108, "g", "dorian", "i7 IV9 i7 i7",
    part("r/.5 [f4 bb4 d5]/.25.> [f4 bb4 d5]/.25. r/1 [f4 bb4 d5]/.5.> r/.5 [e4 bb4 d5]/1> | r/1.5 [e4 g4 c5]/.5.> r/.5 [e4 bb4 d5]/.5. r/1 | r/.5 [f4 bb4 d5]/.25.> [f4 bb4 d5]/.25. r/1 [f4 bb4 d5]/.5.> r/.5 [g4 c5 f5]/1> | r/.5 d4/.25. f4/.25. g4/.25. bb4/.25. c5/.25. c#5/.25. d5/.5. [f4 bb4 d5]/.5.> r/1", 5, .8),
    lead("g2/.5.> r/1 g2/.25. bb2/.25. c3/.5. r/.5 d3/.5. f3/.5. | c3/.5.> r/1 c3/.25. bb2/.25. g2/.5. r/.5 f2/.5. f#2/.5. | g2/.5.> r/1 g2/.25. bb2/.25. c3/.5. r/.5 d3/.5. f3/.5. | g3/.5. f3/.5. d3/.5. c3/.5. bb2/.5. g2/.5.> r/1", 1, .8),
        struck=(1, 5), slides=False, life=1.1, loud=[(0, .8), (4, .7), (8, .75), (12, .5), (15, 1), (16, 1)])
shared("Quiet Hours", "Classical", "Beautiful", "Soft Flutes; Principal 8 Alone; Flutes and Tremulant; Gedackt 8; Little Chamber Organ; Voix Celeste; Gamba and Bourdon; Oboe Stop; Quint Color; Swell Reeds, Shut; Echo Organ; Organ Under Water; Glass Organ; Church in the Clouds; Organ and Its Shadow; Icy Organ; Organ Swell; Organ With Lungs; Toy Reed Organ; Breath Organ",
    66, "f", "major", "I IV vi-IV V I IV V7 I",
    lead("c5/1~ f5/1~ e5/.5~ d5/.5~ c5/1 | bb4/1~ d5/1~ c5/2' | a4/1~ bb4/.5~ c5/.5~ d5/1~ bb4/1 | g4/1~ a4/1~ g4/2' | c5/1~ f5/1~ g5/1~ a5/1 | f5/1~ d5/1~ bb4/2' | c5/1~ bb4/.5~ a4/.5~ g4/1~ e4/1 | f4/4'", 1, .72),
    part("a4/2~ g4/1~ f4/1 | f4/4' | f4/4~ | e4/1~ f4/1~ e4/2' | a4/2~ c5/2 | bb4/2~ f4/2' | f4/2~ e4/1~ c4/1 | a3/4'", 16, .68), part("c4/3~ a3/1 | bb3/2~ a3/2' | c4/2~ bb3/2~ | c4/4' | f4/4 | d4/4' | c4/2~ bb3/2 | c4/4'", 7, .68),
    part("f3/2 c3/2 | d3/1 bb2/1 f3/2' | f3/1 e3/1 bb2/2 | c3/4' | f3/1 e3/1 d3/1 c3/1 | bb2/4' | c3/4 | f2/4'", 6, .72), apart=.007, life=.5, organ=True, loud=[(0, .53), (8, .6), (16, .7), (20, 1), (28, .7), (32, .55)])
shared("Rose Window", "Classical", "Transcendent", "Principal Chorus; Full Organ; Trumpet Tune; Solo Trumpet Stop; Cornet; Bells of the Mixture; Baroque Organ; Romantic Organ; French Reeds; Regal; Hammering Nave",
    92, "c", "major", "I V IV V I-vi ii-V I/5-V I",
    lead("g5/.5 e5/.5 c5/.5 e5/.5 g5/.5 c6/.5 b5/.5 a5/.5 | b5/.5 g5/.5 d5/.5 g5/.5 b5/1 g5/1' | a5/.5 f5/.5 c5/.5 f5/.5 a5/.5 c6/.5 a5/.5 f5/.5 | g5/.5 f#5/.5 g5/.5 a5/.5 b5/2' |"
         "c6/1 g5/.5 e5/.5 a5/1 e5/.5 c5/.5 | f5/1 d5/.5 a4/.5 g5/1 d5/.5 b4/.5 | e5/.5 f5/.5 g5/.5 e5/.5 d5/1 b4/1 | c5/4'", 1, .82),
    part("[c4 e4 g4]/4 | [b3 d4 g4]/4' | [a3 c4 f4]/4 | [b3 d4 g4]/4' | [c4 e4 g4]/2 [a3 c4 e4]/2 | [a3 d4 f4]/2 [b3 d4 g4]/2 | [c4 e4 g4]/2 [b3 d4 f4]/2 | [g3 c4 e4]/4'", 16, .78), part("c3/2 e3/2 | g2/4' | f2/2 a2/2 | g2/4' | c3/2 a2/2 | d3/2 g2/2 | g2/4 | c2/4'", 6, .8),
        apart=.008, life=.4, organ=True, loud=[(0, .75), (8, .7), (16, .9), (28, 1), (32, 1)])
shared("Under the Crypt", "Cinematic", "Dark", "Dark Nave; Haunted Organ; Monolith; Pedal Reeds; Deep Pedal; Broken Bellows; Cathedral Machine",
    72, "c", "minor", "i bII i-V i VI bII V i",
    lead("r/2 g4/1~ ab4/1~ | ab4/1.5~ g4/.5~ f4/2' | eb4/1~ g4/1~ d4/1~ f4/1 | eb4/4' | r/1 c5/1~ eb5/1~ c5/1~ | db5/1.5~ c5/.5~ ab4/2' | g4/1~ b4/1~ d5/1~ f5/1 | eb5/2~ c5/2'", 1, .78),
    part("[c3 g3 c4 eb4]/4 | [db3 ab3 db4 f4]/4' | [c3 g3 c4]/2 [b2 g3]/2 | [c3 g3 c4]/4' | [ab2 eb3 ab3 c4]/4 | [db3 f3 ab3]/4' | [d3 g3 b3 f4]/4 | [c3 g3 c4 eb4]/4'", 16, .72), part("c2/4 | db2/4' | c2/2 g2/2 | c2/4' | ab2/4 | db2/4' | g2/4 | c2/4'", 6, .8),
        apart=.01, life=.4, organ=True, loud=[(0, .55), (8, .7), (15.9, .6), (16, .75), (28, 1), (32, .9)])
shared("Slow Weather", "Ambient", "Melancholic", "Warm Horn Blanket; Clarinet Sea; Endless Low Brass; Saxophone Clouds; Northern Winds; Horns Under Ice; Titan Pad; Bassoon Abyss; Vowel Brass Pad; Reeds and Rust; Tuba Mountains; Mellow Flute Tape; Velvet Flugelhorns; Bari Drone; Baritone Horn Haze; Deep Horn Chords; Trombones Say Ah; Reeds From Nowhere; Breath Becomes Pad; Pad Becomes Horn; Two Reeds in One; Soft Brass Keys; Horn Rhodes",
    76, "f", "minor", "i7 VImaj7 IIImaj7 VII iv7 i7 VImaj7 Vsus4-V",
    part("[ab3 c4 eb4 g4]/4~ | [ab3 c4 f4]/4' | [g3 c4 eb4]/4~ | [g3 bb3 eb4]/4' | [ab3 db4 f4]/4~ | [ab3 c4 eb4]/4' | [ab3 c4 f4]/4~ | [g3 c4 f4]/2~ [g3 c4 e4]/2'", 1, .6), part("f2/4~ | db3/4' | ab2/4~ | eb3/4' | bb2/4~ | f2/4' | db3/4~ | c3/4'", 16, .64),
    lead("r/4 | r/2 ab4/1~ c5/1~ | eb5/3~ c5/1~ | bb4/4' | r/2 db5/1~ f5/1~ | eb5/3~ c5/1~ | ab4/2~ c5/2~ | bb4/2~ g4/2'", 7, .6), apart=.024, balance={7: .08, 16: .1}, loud=[(0, .15), (6, .5), (12, .7), (15.9, .25), (16, .35), (21, 1), (26, .6), (32, .13)])
shared("First Light", "Ambient", "Transcendent", "Flute Fog; Alto Flute Lake; Oboe Haze; Rising Brass Pad; Quintet Halo; Slow Dawn; Trumpet Supersaw Pad; Euphoric Reeds; Paper Flutes; Soprano Shimmer; Flute of Sines; Horn of Glass",
    70, "d", "major", "Iadd9 IVmaj7 vi V Iadd9 vi IVmaj7 Vsus4-V",
    part("[f#3 a3 e4]/4~ | [f#3 b3 d4]/4' | [f#3 b3 d4]/4~ | [e3 a3 c#4]/4' | [a3 d4 e4]/4~ | [b3 d4 f#4]/4' | [g3 b3 f#4]/4~ | [a3 d4 e4]/2~ [a3 c#4 e4]/2'", 1, .58), part("d3/4~ | g2/4' | b2/4~ | a2/4' | d3/4~ | b2/4' | g2/4~ | a2/4'", 16, .62),
    lead("r/1 a4/1~ d5/1~ e5/1~ | f#5/3~ e5/1~ | d5/2~ a4/2~ | c#5/4' | r/1 a4/1~ e5/1~ f#5/1~ | a5/3~ f#5/1~ | b4/2~ d5/2~ | e5/4'", 7, .6), apart=.024, balance={7: .08, 16: .12}, loud=[(0, .13), (7, .55), (12, .35), (16, .3), (22, 1), (24, .8), (28, .5), (32, .15)])
shared("Neon Alley", "Trance", "Groovy", "Soprano Sky Lead; Glide Horn Lead; Reed Laser; Muted Night Lead; Square Flute Lead; Bone Whistle; West Coast Clarinet; Sax and Saw; Growl Lead; Talking Lead; Falling Lead; Hollow Clarinet Lead; Piccolo Sparks; Duel Lead; Acid Clarinet",
    128, "a", "minor", "i VI III VII VI i VI-VII i",
    lead("a4/1.5~ e5/2~ d5/.5~ | c5/1~ b4/.5~ c5/.5' r/2 | r/4 | r/2.5 e4/.5. a4/.5. b4/.5. | c5/1.5>~ g5/2~ f5/.5~ | e5/1.5' r/2.5 | r/2 e5/.5. e5/.25. g5/.25. a5/1>~ | b5/1' r/3 |"
         "c6/1.5>~ b5/.5~ g5/1~ e5/1~ | f5/.5~ e5/.5~ c5/1' r/2 | r/1 a4/.5 c5/.5 e5/.5 g5/.5 b5/1~ | a5/2.5' r/1.5 | f5/.75. e5/.75. c5/.5. f5/.75. e5/.75. g5/.5. | b5/.75. g5/.75. d5/.5. a5/.5.> c6/1.5>~ | c6/.5~ b5/.5~ g5/.5~ e5/.5~ a5/2~ | a5/1.5' r/2.5", 1, .78),
        life=1.1, breath=.05, loud=[(0, .3), (4, .55), (6, .3), (13, .2), (16, .6), (20, .8), (22, .5), (26, .45), (32, 1), (36, .75), (39, .4), (44, .55), (48, .9), (50, .5), (51.9, .4), (52, .5), (59, 1), (61, .95), (64, .25)])
shared("Glasshouse", "House", "Beautiful", "Harp of Reeds; Chiff Pluck; Clarinet Marimba; Oboe Clavinet; Brass Bells; Bassoon Pluck; Muted Trumpet Keys; Alto Flute Sine",
    120, "e", "minor", "i9 VImaj9 iv9 v7 i9 VImaj9 iv9 v7",
    part(" | ".join(f"r/.5 {c}/.25. r/.75 {c}/.5. r/.5 {c}/.25.> r/.25 {c}/.5.< r/.5" for c in ("[d4 f#4 g4 b4]", "[d4 e4 g4 b4]", "[c4 e4 g4 b4]", "[d4 f#4 a4 b4]") * 2), 1, .62),
    lead("b5/.75> g5/.25 r/.25 f#5/.25 g5/.5 d5/1 r/1 | r/.5 e5/.25 g5/.25 b5/.5 a5/.25 g5/.25 e5/1 r/1 | c6/.75> b5/.25 r/.25 g5/.25 b5/.5 e5/1 r/1 | r/.5 a5/.25 f#5/.25 d5/.5 f#5/.5 a5/.75 g5/.25 f#5/1 |"
         "b5/.75> g5/.25 r/.25 f#5/.25 g5/.5 d5/1 r/1 | r/.5 e5/.25 g5/.25 d6/.5> b5/.25 g5/.25 e5/.5 g5/.5 r/1 | c6/.5> b5/.25 c6/.25 r/.25 e6/.5> c6/.25 b5/.5 g5/.5 e5/1 | a5/.5 f#5/.25 a5/.25 b5/1.5> r/1.5", 16, .78),
    part(" | ".join(f"{a}/.75> {a}/.25< r/.5 {b}/.5 r/.5 {c}/.5 {b}/.5 r/.5" for a, b, c in (("e3", "b3", "d4"), ("c3", "g3", "b3"), ("a2", "e3", "g3"), ("b2", "f#3", "a3")) * 2), 6, .72),
        swing=30, struck=(1, 6), slides=False, life=1.1, balance={1: -.1, 16: .05}, loud=[(0, .45), (6, .65), (8, .5), (15, .8), (16, .6), (27, 1), (30, .9), (32, .6)])
shared("Low Gear", "Drum & Bass", "Groovy", "Tuba and Saw; Growling Horn Bass; Bari Bass; Bass Clarinet Sub; Brass Edge Bass; Dirty Bari Bass; Bassoon Robot; Rolling Reed Bass",
    174, "f", "minor", "i i i v VI VII i i",
    lead("f2/1.25> r/.25 f2/.25. ab2/.25. r/.5 eb2/.5 f2/.75 r/.25 | r/.5 f2/.5> r/.5 c3/.25. bb2/.25. ab2/.75~ f2/.25 eb2/.5 r/.5 | f2/1.25> r/.25 f2/.25. ab2/.25. r/.5 bb2/.5~ c3/.5 r/.5 | eb3/.5.> c3/.25. r/.25 bb2/.5. ab2/.25 r/.25 g2/.5 c2/1>' r/.5 |"
         "db2/1.25> r/.25 db2/.25. f2/.25. r/.5 ab2/.5 db2/.75 r/.25 | r/.5 eb2/.5> r/.5 bb2/.25. ab2/.25. g2/.75~ eb2/.25 c2/.5 r/.5 | f2/1.25> r/.25 f2/.25. ab2/.25. r/.5 eb2/.5 f2/.75 r/.25 | f2/.25.> f2/.25. r/.5 ab2/.25.> ab2/.25. r/.5 c3/.5>~ b2/.5~ bb2/.5~ ab2/.5", 5, .82),
        struck=(5,), groove=(.05, -.04, -.03, -.02, .03, -.04, .02, -.03), life=.7, tight={5: .024}, loud=[(0, .8), (8, .75), (15, .95), (16, .8), (28, .85), (32, 1)])
shared("Sidewalk Weight", "Hip-hop", "Dark", "Parade 808; Round Horn Bass; Drone Bass Reeds; Sub Tuba",
    78, "a", "minor", "i III-V VI VII-V",
    lead("a1/1.75> a1/.25 r/.5 e2/.5 g2/.5~ a2/.5 | c2/1.5> r/.5 b1/.5 a1/.5 g1/1> | f1/1.75> f1/.25 r/.5 c2/.5 e2/.5~ f2/.5 | g1/1.5> r/.5 b1/.5 d2/.5 e2/1>", 1, .82), swing=30, life=.9)
shared("Market Day", "Folk", "Groovy", "Wind Quintet; Dry Quintet; Orchestral Woodwinds; Trilling Woodwinds; Woodwind Staccato; Brass Band",
    100, "c", "major", "I-IV I/3-V I-IV V-I",
    lead("e5/1~ g5/.5 e5/.5 f5/1~ a5/1 | g5/1~ e5/.5~ c5/.5~ d5/2' | c5/1~ e5/.5 g5/.5 a5/1~ f5/1 | e5/.5~ d5/.5~ c5/.5~ b4/.5~ c5/2'", 1, .7), part("c5/4 | c5/2~ b4/2' | c5/4' | f4/2~ e4/2'", 16, .58), part("g4/2~ a4/2~ | g4/4' | g4/2~ a4/2~ | g4/4'", 7, .56),
    part("c3/1. g3/1. f3/1. c3/1. | e3/1. c3/1. g3/1. g2/1. | c3/1. e3/1. f3/1. a3/1. | g3/1. g2/1. c3/2'", 5, .66), struck=(5,), seats=(-40, -15, 15, 40), balance={16: -.06, 7: -.04}, loud=[(0, .4), (4, .65), (8, .5), (11, .95), (16, .6)])
shared("Ash and Echo", "Ambient", "Dark", "Woodwind Dust; Trumpets in Pieces; Air Shaft; Growling Deep; Reed Swarm; Frozen Horns; Radio Brass; Whale Tuba; Breathing Forest; Vowel Storm",
    60, "d", "minor", "iadd9 i VIadd9 VI iv iv Vsus V",
    part("[d3 a3 e4]/4~ | [d3 a3 f4]/4' | [bb2 f3 c4]/4~ | [bb2 f3 d4]/4' | [g2 d3 a3]/4~ | [g2 d3 bb3]/4' | [a2 e3 b3]/4~ | [a2 e3 c#4]/4'", 1, .6), lead("r/2 a4/2~ | c5/1~ a4/3' | r/2 f4/2~ | a4/1~ g4/3' | r/3 d5/1~ | bb4/4' | r/2 e5/2~ | c#5/4'", 16, .58),
        apart=.03, loud=[(0, .15), (6, .6), (12, .3), (20, 1), (26, .6), (32, .12)])
shared("Two Worlds", "Cinematic", "Melancholic", "Two Horns, One Real; Synth Through a Horn; Bassoon to Trumpet; Slow Metamorphosis",
    88, "g", "minor", "i iv-i VI V",
    lead("d4/1.5~ g4/.5~ bb4/1~ a4/1 | g4/1~ f4/.5~ eb4/.5~ d4/2' | eb4/1.5~ g4/.5~ bb4/1~ c5/1 | a4/3' r/1", 1, .68), part("g2/4 | c3/2~ g2/2 | eb3/4 | d3/4'", 16, .62), part("bb3/4~ | g3/2~ bb3/2' | g3/4~ | f#3/4'", 7, .56), breath=.12, balance={16: -.08}, loud=[(0, .3), (5, .6), (8, .4), (11.5, 1), (16, .3)])
shared("Piston Row", "House", "Groovy", "Trance Trumpets; Tresillo Saxes; Chopped Horns; Offbeat Brass; Pumping Clarinets; Triplet Reeds; Flute Morse; Machine Room Brass; Gated Brass Pad; Flute Garden; Saxes Through a Wall",
    126, "a", "minor", "i7 VI i/5 VII",
    part("[a3 c4 e4 g4]/4~ | [a3 c4 f4]/4 | [g3 c4 e4]/4~ | [g3 b3 d4]/4'", 1, .74), part("a2/4~ | f2/4 | e2/4~ | g2/4'", 16, .74), lead("r/2 e5/1~ g5/1~ | f5/3~ c5/1' | r/2 c5/1~ e5/1~ | d5/4'", 7, .7), life=.6, balance={16: .05}, loud=[(0, .6), (8, .75), (16, 1)])

# ==============================================================================================
# The Forges (28 Dec 2026): each has a sound of its own that opens with the Forgeruns on, so that one key plays all of it
# ==============================================================================================
players("Seven Brothers", "Jazz", "Groovy", "Swing Forge", 138, "f", "mixolydian", "I7 IV7 I7 I7 IV7 #ivo I7 VI7 ii7 V7 I7-VI7 ii7-V7",
    lead("r/.5 c5/.5 d5/.5 f5/.5.> r/.5 ab4/.5~ a4/.5' r/.5 | r/.5 c5/.5< d5/.5 f5/.5. r/.5 ab5/1>:10 r/.5:1 | r/.5 c5/.5 d5/.5 f5/.5. r/.5 ab4/.5~ a4/.5~ f4/.5' | r/2.5 c5/.5< eb5/.5 e5/.5~ |"
         "f5/1.5> d5/.5. r/.5 ab5/.5~ g5/.5~ f5/.5' | d5/.5. f5/.5. r/.5 ab5/1.5>:12 r/1:1 | r/.5 a5/.5 f5/.5. c5/.5 r/.5 d5/.5~ c5/.5~ a4/.5' | r/1 f#4/.5< a4/.5 c5/.5. eb5/1>:9 r/.5:1 |"
         "d5/.5. f5/.5 r/.5 g5/.5.> r/.5 f5/.5~ d5/.5~ bb4/.5' | c5/.5. e5/.5. g5/.5 bb5/1>:11 r/.5:1 g5/.5~ e5/.5' | f5/.5.> r/.5 a4/.5~ c5/.5 r/.5 f#5/.5> a5/.5. r/.5 | r/.5 g5/.5. f5/.5. d5/.5 e5/1>:10 r/1:1", 1, .82),
    part("[eb4 a4 c5]/.5. r/1 [eb4 a4 d5]/.5.> r/1.5 [eb4 a4 c5]/.5. | r/1.5 [d4 ab4 c5]/.5. r/1 [d4 ab4 c5]/.5.< [d4 ab4 d5]/.5.> | r/1 [eb4 a4 d5]/.5. r/2 [eb4 a4 c5]/.5.> | r/.5 [eb4 a4 d5]/.5.> r/.5 [eb4 a4 c5]/1> r/1.5 |"
         "r/1.5 [d4 ab4 c5]/.5.> r/2 | r/3 [d4 ab4 b4]/.5.< [d4 ab4 b4]/.5.> | [eb4 a4 c5]/.5.> r/1.5 [eb4 a4 d5]/.5. r/1 [c4 f#4 bb4]/.5. | [c4 f#4 bb4]/.5.> r/2.5 [c4 f#4 a4]/1> |"
         "r/1 [d4 f4 bb4]/.5.< r/1 [d4 f4 a4]/.5. r/1 | r/2.5 [e4 bb4 d5]/.5.< [e4 bb4 d5]/.5.> r/.5 | [eb4 a4 d5]/.5.> r/1.5 [c4 f#4 bb4]/.5.> r/1 [c4 f#4 a4]/.5. | [d4 f4 bb4]/.5. r/1 [d4 f4 a4]/.5. [e4 bb4 d5]/1> r/.5 [e4 bb4 c#5]/.5.>", 5, .76),
    part("f2/1 a2/1 c3/1 eb3/.5 d3/.5< | bb2/1 d3/1 f3/1 d3/1 | c3/1 a2/1 f2/.5 f2/.5< g2/1 | a2/1 c3/1 eb3/1 c3/1 | bb2/1 c3/1 d3/.5 bb2/.5< f2/1 | b2/1 d3/1 ab2/1 b2/1 | c3/1 a2/1 g2/1 f2/.5 e2/.5< | d2/1 f#2/1 a2/1 c3/.5 d3/.5< |"
         "g2/1 bb2/1 d3/1 f3/1 | e3/1 c3/1 bb2/.5 g2/.5< e2/1 | f2/1 a2/1 d3/1 c3/1 | bb2/1 g2/1 c3/1 c2/.5 e2/.5<", 2, .74),
        swing=92, struck=(2, 5), groove=(-.03, -.02, .06, -.02, -.02, -.02, .07, 0), life=1.4, seats=(0, -30, 20), balance={1: .05, 9: .02, 10: -.07, 11: -.12, 12: -.13, 5: -.14, 2: .02},
        laid={1: (.034, .008), 9: (.03, .01), 10: (.03, .01), 11: (.03, .01), 12: (.03, .01), 5: (.012, .004), 2: (-.003, .004)},
        loud=[(0, .75), (3, .85), (8, .75), (12, .9), (16, .8), (22, .9), (26, .7), (32, .8), (38, .92), (40, .9), (45, 1), (48, .9)])
players("Second Line Sunday", "Jazz", "Transcendent", "Parade Forge", 100, "bb", "major", "I I IV I ii V I I-V-I",
    lead("f4/.5 g4/.5 bb4/1~ d5/.5. bb4/.5. f5/1> | d5/.5. bb4/.5. g4/.5~ bb4/.5 f4/1.5' r/.5 | g4/.5 bb4/.5 eb5/1~ g5/.5. eb5/.5. bb5/1> | f5/.5. d5/.5. bb4/.5~ c5/.5 d5/1.5' r/.5 |"
         "eb5/1.5~ d5/.5 c5/.5. bb4/.5. g4/1 | a4/.5 c5/.5 eb5/.5 f5/.5 g5/.5. f5/.5. eb5/1 | d5/.5. f5/.5. bb5/1> ab5/.5. g5/.5. eb5/.5. c#5/.5. | d5/.5. bb4/.5. c5/.5. a4/.5. bb4/1> r/1", 1, .84),
    part("r/2 d4/1~ bb3/1 | r/2 f3/.5. g3/.5. ab3/1> | r/2 bb3/1~ g3/1 | r/2 f3/.5. ab3/.5. bb3/1> | eb4/2~ c4/2' | c4/2~ a3/2' | bb3/1 d4/1 eb4/1 g3/1 | f3/1 eb3/1 d3/1> r/1", 16, .78),
    part(" | ".join(f"r/1 {c}/.5. r/1.5 {c}/.5. r/.5" for c in ("[d4 f4]", "[d4 f4]", "[eb4 g4]", "[d4 f4]", "[c4 eb4]", "[c4 eb4]", "[d4 f4]", "[d4 f4]")), 2, .66),
    part("bb1/1. r/.5 f2/.5. bb2/.5. f2/.5. bb1/1. | bb1/1. r/.5 f2/.5. g2/.5. f2/.5. d2/1. | eb2/1. r/.5 bb2/.5. eb3/.5. bb2/.5. e2/1. | f2/1. r/.5 d2/.5. bb1/.5. c2/.5. d2/1. | c2/1. r/.5 g2/.5. c3/.5. g2/.5. c2/1. | f2/1. r/.5 c3/.5. eb3/.5. c3/.5. a2/1. | bb1/1. r/.5 f2/.5. eb2/.5. e2/.5. f2/1. | bb1/1. f2/1. bb1/1.> r/1", 4, .8),
        swing=45, struck=(2, 4), life=1.3, seats=(20, -30, 40, -10), balance={1: .05, 2: -.22, 16: -.15}, loud=[(0, .7), (8, .85), (16, .65), (24, 1), (32, 1)])
SCORE = [("d2", "a2", "d3"), ("d2", "a2", "d3"), ("bb1", "f2", "bb2"), ("c2", "g2", "c3"), ("d2", "a2", "d3"), ("g1", "d2", "g2"), ("bb1", "f2", "bb2"), ("a1", "e2", "a2")]
players("The Last Gate", "Cinematic", "Transcendent", "Score Forge", 120, "d", "minor", "i i VI VII i iv VI V",
    lead("d4/1.5>~ e4/.5~ f4/1~ a4/1~ | g4/1.5~ f4/.5~ e4/2' | f4/1.5>~ g4/.5~ bb4/1~ d5/1~ | c5/1.5~ bb4/.5~ g4/2' | a4/1.5>~ bb4/.5~ d5/1~ f5/1~ | d5/1.5~ c5/.5~ bb4/2' | bb4/1~ d5/1~ f5/1~ g5/1~ | e5/3>' r/1", 1, .84),
    part("[f3 a3]/4 | [f3 a3]/4' | [f3 bb3]/4 | [e3 g3 c4]/4' | [f3 a3 d4]/4 | [g3 bb3 d4]/4' | [f3 bb3 d4]/4 | [e3 a3 c#4]/4'", 3, .68),
    part(" | ".join(f"{r}/.5.> {r}/.25. {r}/.25. {q}/.5. {r}/.5. {o}/.5.> {r}/.5. {q}/.5. {r}/.5." for r, q, o in SCORE), 4, .78), struck=(4,), seats=(0, 25, -20), balance={3: -.12, 4: .03}, loud=[(0, .45), (7, .6), (8, .55), (15, .8), (16, .7), (24, .9), (30, 1), (32, 1)])
MARCH = [("eb2", "bb1", "[g3 bb3 eb4]")] * 2 + [("f2", "bb1", "[ab3 bb3 d4]")] * 2 + [("bb1", "f2", "[f3 bb3 d4]"), ("bb1", "d2", "[ab3 bb3 d4]"), ("eb2", "bb1", "[g3 bb3 eb4]")]
players("Polished Buttons", "Classical", "Groovy", "March Forge", 116, "eb", "major", "I I V7 V7 V V7 I I",
    lead("bb4/.75> bb4/.25 bb4/.5. g4/.5. eb5/1> bb4/1 | g4/.5. ab4/.5. bb4/.5. c5/.5. bb4/1.5>' r/.5 | ab4/.75> ab4/.25 ab4/.5. f4/.5. d5/1> ab4/1 | f4/.5. g4/.5. ab4/.5. bb4/.5. ab4/1.5>' r/.5 |"
         "d5/.75> d5/.25 d5/.5. bb4/.5. f5/1> d5/1 | c5/.5. d5/.5. eb5/.5. f5/.5. ab5/1> f5/1 | g5/.5. eb5/.5. bb4/.5. eb5/.5. g5/.5. f5/.5. eb5/.5. d5/.5. | eb5/1> bb4/.5. bb4/.5. eb5/1> r/1", 1, .82),
    part("g3/2~ bb3/2~ | eb4/2~ d4/1~ c4/1 | bb3/2~ ab3/2~ | f3/3' r/1 | f3/2~ bb3/2~ | d4/2~ c4/1~ bb3/1 | bb3/2~ c4/1~ ab3/1 | g3/1> r/3", 16, .68),
    part(" | ".join(f"r/1 {c}/.5. r/1.5 {c}/.5. r/.5" for _, _, c in MARCH) + " | [g3 bb3 eb4]/.5.> r/1.5 [g3 bb3 eb4]/.5.> r/1.5", 2, .64), part(" | ".join(f"{a}/1. r/1 {b}/1. r/1" for a, b, _ in MARCH) + " | eb2/1.> bb1/1. eb2/1.> r/1", 4, .78),
        struck=(1, 2, 4), slides=False, seats=(15, -20, 35, -40), balance={16: -.12, 2: -.05}, loud=[(0, .8), (7, .85), (8, .6), (16, .7), (22, 1), (32, 1)])
players("Three Voices", "Classical", "Dark", "Fugue Forge", 92, "g", "harmonic", "i i v v i i iv-VII-III-VI iv-V-I",
    lead("r/4 | r/4 | r/.5 a4/.5 d5/.5 e5/.5 f5/.5 e5/.25 d5/.25 a5/1 | bb5/.5 a5/.25 g5/.25 f5/.5 e5/.5 d5/.5 c#5/.5 d5/1 | bb4/1 g4/1 d5/1 bb4/.5 a4/.5 | g4/1 d5/.5 c5/.5 bb4/.5 a4/.5 bb4/1 | c5/.5 d5/.25 eb5/.25 f5/.5 eb5/.5 d5/.5 eb5/.25 f5/.25 g5/.5 f5/.5 | eb5/.5 d5/.5 c5/.5 a4/.5 b4/2'", 1, .8),
    part("r/.5 d4/.5 g4/.5 a4/.5 bb4/.5 a4/.25 g4/.25 d5/1 | eb5/.5 d5/.25 c5/.25 bb4/.5 a4/.5 g4/.5 f#4/.5 g4/1 | f4/1 d4/1 a4/1 f4/.5 e4/.5 | d4/1 a4/.5 g4/.5 f4/.5 e4/.5 f4/1 | d4/2 g4/1 g4/.5 f#4/.5 | eb4/1 g4/.5 f#4/.5 d4/1 d4/1 | g4/1 a4/1 f4/1 bb4/1 | g4/1 f#4/1 [d4 g4]/2'", 16, .78),
    part("r/4 | r/4 | r/4 | r/4 | r/.5 d2/.5 g2/.5 a2/.5 bb2/.5 a2/.25 g2/.25 d3/1 | eb3/.5 d3/.25 c3/.25 bb2/.5 a2/.5 g2/.5 f#2/.5 g2/1 | c3/1 f2/1 bb2/1 eb3/1 | c3/1 d3/1 [g1 g2]/2'", 6, .84),
        apart=.008, life=.5, organ=True, loud=[(0, .55), (8, .7), (16, .85), (24, .95), (32, 1)])
CLOCK = [("b5 e5 f#5 g5", "g4 b4", "e4 d4", "e3/3 b2/1"), ("b5 e5 f#5 g5", "g4 b4", "e4 d4", "e3/2.5 d3/1.5"), ("a5 e5 f#5 c#6", "a4 c#5", "e4 c#4", "a2/3 e3/1"), ("a5 e5 f#5 c#6", "a4 c#5", "e4 c#4", "a2/2.5 b2/1.5"),
         ("b5 d5 g5 a5", "g4 b4", "d4 b3", "g2/3 d3/1"), ("b5 d5 g5 a5", "g4 b4", "d4 b3", "g2/2.5 b2/1.5"), ("a5 d5 f#5 e5", "f#4 a4", "d4 a3", "d3/3 a2/1"), ("a5 d5 f#5 e5", "f#4 a4", "d4 a3", "d3/2.5 a2/1.5")]
players("Brass Gears", "Classical", "Groovy", "Clockwork Forge", 126, "e", "dorian", "i i IV IV III III VII VII",
    part(" | ".join(("{0}/.5.> {1}/.5.< {2}/.5. {0}/.5.> {1}/.5.< {3}/.5. {2}/.5.> {1}/.5.<" if i % 4 < 3 else "{0}/.5.> {1}/.5.< {2}/.5. {3}/.5.> {2}/.5. {0}/1' r/.5").format(*c[0].split()) for i, c in enumerate(CLOCK)), 4, .68),
    part(" | ".join(("{0}/.75. {1}/.75.> {0}/.5.< {1}/.75. {0}/.75.> {1}/.5.<" if i % 2 == 0 else "r/.75 {1}/.75.> {0}/.5. {1}/.75.> {0}/.5.< {1}/.75.").format(*c[1].split()) for i, c in enumerate(CLOCK)), 2, .64),
    part(" | ".join("{0}/1.5.> {1}/1.5. {0}/1.<".format(*c[2].split()) for c in CLOCK), 5, .6), part(" | ".join(c[3] for c in CLOCK), 6, .68), lead("r/4 | r/4 | c#5/4~ | e5/4' | d5/4~ | b4/2~ d5/2' | f#5/4~ | e5/2~ d5/2'", 1, .62),
        struck=(2, 4, 5), slides=False, seats=(-40, 20, -10, 40, 0), balance={4: .1}, life=1.7, breath=.07, apart=.015, laid={2: (.006, .012), 5: (.01, .01)},
        loud={0: [(0, .3), (4, .5), (7.5, .4), (8, .35), (13, .8), (15.5, .5), (16, .45), (22, .9), (24, .6), (29, 1), (31, .75), (32, .35)],
              4: [(0, .25), (3, .55), (5, .3), (7.5, .6), (8, .3), (12, .7), (15.5, .35), (16, .6), (19, .35), (23.5, .95), (24, .5), (28, 1), (31, .6), (32, .3)],
              2: [(0, .15), (4, .3), (8, .6), (10, .4), (15, .55), (16, .3), (20, .8), (23, .5), (24, .75), (28, .9), (32, .3)]})
HOUSE = ["[ab3 c4 eb4 g4]", "[ab3 c4 eb4 g4]", "[ab3 c4 f4]", "[g3 bb3 f4]"]
players("Doors at Ten", "House", "Groovy", "House Forge", 124, "f", "minor", "i9 VImaj7 III VII i9 VImaj7 iv9 VII",
    part("[ab3 c4 eb4 g4]/8~ | [ab3 c4 f4]/8~ | [ab3 c4 eb4]/8~ | [g3 bb3 eb4]/8' | [ab3 c4 eb4 g4]/8~ | [ab3 c4 f4 ab4]/8~ | [ab3 db4 f4 ab4]/8~ | [bb3 eb4 g4 bb4]/8'", 3, .7),
    part(" | ".join(f"{a}/.75~ {b}/.75~ {c}/.5~ {b}/.75~ {a}/.75~ {b}/.5~ | {a}/.75~ {b}/.75~ {c}/.5' {b}/.5~ {d}/.5~ {c}/.5~ {b}/.5~"
                    for a, b, c, d in (("c4", "eb4", "g4", "bb4"), ("c4", "f4", "ab4", "c5"), ("c4", "eb4", "ab4", "bb4"), ("bb3", "eb4", "g4", "bb4"), ("c4", "eb4", "g4", "bb4"), ("c4", "f4", "ab4", "c5"), ("db4", "f4", "ab4", "c5"), ("bb3", "eb4", "g4", "bb4")))[:-1] + "'", 16, .68),
    part(" | ".join(f"{a}/1.75> {a}/.75 {b}/.75~ {a}/.75' | {a}/2.5> {c}/.5~ {a}/1'"
                    for a, b, c in (("f2", "ab2", "eb2"), ("db2", "f2", "c2"), ("ab2", "c3", "g2"), ("eb2", "g2", "bb2"), ("f2", "ab2", "eb2"), ("db2", "f2", "ab2"), ("bb2", "db3", "ab2"), ("eb2", "g2", "bb2"))), 6, .8),
    lead("r/16 | r/1 c5/1~ eb5/2~ | ab5/3~ g5/1' | g5/2~ f5/1~ eb5/1~ | bb4/3' r/1 | c5/1.5~ eb5/.5~ g5/2~ | bb5/1~ g5/2~ eb5/1' | f5/1.5~ ab5/.5~ c6/2~ | bb5/1~ ab5/2~ f5/1' | db6/2~ c6/1~ ab5/1~ | bb5/3~ ab5/1~ | g5/2~ bb5/2~ | g5/3' r/1", 1, .8),
        breath=.03, apart=.012, life=1.1, seats=(-25, 25, 0, 0), balance={6: .06, 3: -.1, 16: -.04, 1: .06},
        loud={0: [(0, .4), (14, .6), (16, .55), (30, .8), (32, .65), (46, .95), (52, 1), (60, 1), (64, .6)], 16: [(0, .55), (6, .7), (8, .5), (15, .75), (16, .5), (31, .8), (32, .6), (48, .85), (60, 1), (64, .6)]})
ARPS = [("a4", "c5", "e5", "a5"), ("a4", "c5", "f5", "a5"), ("g4", "c5", "e5", "g5"), ("g4", "b4", "d5", "g5")]
players("Barn After Dark", "House", "Transcendent", "Polka Forge", 128, "d", "harmonic", "i-V i-V i-iv V-i x2 III VII VII III iv i V i",
    lead("d5/.25 e5/.25 f5/.25 e5/.25 d5/.5. a4/.5. f5/.25 g5/.25 a5/.25 g5/.25 f5/.5. d5/.5. | e5/.25 f5/.25 g5/.25 f5/.25 e5/.5. c#5/.5. d5/.5. f5/.5. d5/1> | d5/.25 e5/.25 f5/.25 e5/.25 d5/.5. a4/.5. a5/.5. bb5/.25 a5/.25 g5/.5. f5/.5. |"
         "e5/.25 g5/.25 f5/.25 e5/.25 c#5/.25 d5/.25 e5/.25 c#5/.25 d5/.5. a4/.5. d5/1> | d5/.25 e5/.25 f5/.25 e5/.25 d5/.5. a4/.5. f5/.25 g5/.25 a5/.25 g5/.25 f5/.5. d5/.5. | e5/.25 f5/.25 g5/.25 a5/.25 bb5/.5. g5/.5. a5/.5. f5/.5. a5/1> |"
         "bb5/.5. bb5/.25 a5/.25 g5/.5. d5/.5. a5/.5. a5/.25 g5/.25 f5/.5. d5/.5. | e5/.25 g5/.25 f5/.25 e5/.25 c#5/.25 d5/.25 e5/.25 c#5/.25 d5/.5.> d5/.5.> d5/1> |"
         "c6/1.5> a5/.5. f5/.5. a5/.5. c6/1 | bb5/1.5> g5/.5. e5/.5. g5/.5. bb5/1 | bb5/.25 c6/.25 bb5/.25 a5/.25 g5/.5. e5/.5. c5/.5. e5/.5. g5/.5. bb5/.5. | a5/.25 bb5/.25 a5/.25 g5/.25 f5/.5. c5/.5. f5/1.5> r/.5 |"
         "g5/1.5> bb5/.5. a5/.5. g5/.5. d5/1 | f5/1.5> a5/.5. g5/.5. f5/.5. d5/1 | e5/.25 f5/.25 e5/.25 d5/.25 c#5/.5. e5/.5. g5/.5. e5/.5. c#5/.5. a4/.5. | d5/.25 e5/.25 f5/.25 g5/.25 a5/.5. a5/.5. d5/1> r/1", 1, .82),
    part(" | ".join(" ".join(f"r/.5 {c}/.5." for c in bar.split(";")) for bar in (["[f4 a4 d5];[f4 a4 d5];[f4 a4 d5];[f4 a4 d5]", "[e4 g4 c#5];[e4 g4 c#5];[f4 a4 d5];[f4 a4 d5]", "[f4 a4 d5];[f4 a4 d5];[d4 g4 bb4];[d4 g4 bb4]", "[e4 g4 a4];[e4 g4 a4];[d4 f4 a4];[d4 f4 a4]"] * 2
         + ["[f4 a4 c5];[f4 a4 c5];[f4 a4 c5];[f4 a4 c5]", "[e4 g4 bb4];[e4 g4 bb4];[e4 g4 bb4];[e4 g4 bb4]", "[e4 g4 bb4];[e4 g4 bb4];[e4 g4 c5];[e4 g4 c5]", "[f4 a4 c5];[f4 a4 c5];[f4 a4 c5];[f4 a4 c5]", "[d4 g4 bb4];[d4 g4 bb4];[d4 g4 bb4];[d4 g4 bb4]", "[d4 f4 a4];[d4 f4 a4];[d4 f4 a4];[d4 f4 a4]", "[e4 g4 a4];[e4 g4 a4];[e4 g4 a4];[e4 g4 a4]", "[f4 a4 d5];[f4 a4 d5];[f4 a4 d5];[f4 a4 d5]"])), 4, .66),
    part(" | ".join(" ".join(f"{n}/1'" for n in bar.split()) for bar in ("d2 a2 d2 a2", "a2 e2 d2 a2", "d2 a2 g2 d2", "a2 e2 d2 d3", "d2 a2 d2 a2", "a2 e2 d2 a2", "g2 d2 d2 a2", "a2 e2 d2 d3", "f2 c3 f2 a2", "c3 g2 c3 e2", "c3 g2 e2 c2", "f2 c3 f2 a2", "g2 d2 g2 bb2", "d2 a2 d2 f2", "a2 e2 c#2 e2")) + " | d2/1' a2/1' d2/1.> r/1", 2, .8),
        struck=(2, 4), life=1.3, seats=(0, 30, -15), balance={4: -.1}, loud=[(0, .8), (14, .88), (16, .8), (31, .95), (32, .8), (46, 1), (48, .85), (60, 1), (64, 1)])
players("Corner Booth", "Hip-hop", "Melancholic", "Dusty Forge", 82, "d", "minor", "iv9 VII13 IIImaj7 i7",
    lead("r/.5 a4/.5~ bb4/.5~ d5/.5 f5/1.5~ d5/.5 | e5/1~ d5/.5~ bb4/.5~ a4/1.5' r/.5 | r/.5 g4/.5~ a4/.5~ c5/.5 e5/1.5~ c5/.5 | d5/.5~ c5/.5~ a4/2.5' r/.5", 1, .68), part("f4/2 f4/1.5' r/.5 | e4/2 e4/1.5' r/.5 | e4/2 e4/1.5' r/.5 | f4/2 f4/1.5' r/.5", 16, .58),
    part("bb3/2 bb3/1.5' r/.5 | bb3/2 bb3/1.5' r/.5 | a3/2 a3/1.5' r/.5 | c4/2 c4/1.5' r/.5", 7, .56), part("g2/1.5 d3/.5 g2/1 bb2/1 | c3/1.5 g2/.5 c3/1 e3/1 | f2/1.5 c3/.5 f3/1 e3/1 | d3/1.5 a2/.5 d3/1 f3/1", 6, .7), swing=40, life=1.3, seats=(-10, -30, 30, 10), balance={6: .05}, loud=[(0, .45), (3, .7), (6, .5), (11, .85), (16, .4)])
SKA = ["[b3 d4 g4]", "[b3 e4 g4]", "[c4 e4 g4]", "[a3 d4 f#4]"]
players("Checkerboard", "Pop", "Transcendent", "Ska Forge", 152, "g", "major", "I vi IV V x2",
    lead("d5/.5. d5/.5. g5/1> f#5/.5. g5/.5. d5/1 | e5/.5. e5/.5. g5/1> e5/.5. d5/.5. b4/1 | c5/.5. e5/.5. g5/.5. a5/.5. g5/1> e5/1 | f#5/.5. e5/.5. d5/.5. a4/.5. d5/1.5>' r/.5 | d5/.5. d5/.5. g5/1> a5/.5. b5/.5. g5/1 | e5/.5. g5/.5. b5/1> a5/.5. g5/.5. e5/1 | c5/.5. d5/.5. e5/.5. g5/.5. a5/1> g5/1 | f#5/.5. a5/.5. f#5/.5. d5/.5. g5/1> r/1", 1, .84),
    part(" | ".join(" ".join(f"r/.5 {c}/.5." for _ in range(4)) for c in SKA), 4, .68), part("g2/1 b2/1 d3/1 b2/1 | e2/1 g2/1 b2/1 d3/1 | c3/1 e3/1 g3/1 e3/1 | d3/1 a2/1 f#2/1 d2/1", 2, .78), struck=(1, 2, 4), life=1.3, seats=(0, 30, -30), loud=[(0, .8), (16, .85), (24, 1), (32, 1)])
players("Embers to Morning", "Ambient", "Transcendent", "Dawn Forge", 58, "e", "major", "I IVadd9 vi7 Vsus4 I/3 IV ii7 Vsus4-V",
    part("[b3 e4 g#4]/4~ | [b3 c#4 e4]/4' | [b3 e4 g#4]/4~ | [b3 e4 f#4]/4' | [b3 e4 g#4]/4~ | [c#4 e4 a4]/4' | [a3 c#4 e4]/4~ | [b3 e4 f#4]/2~ [b3 d#4 f#4]/2'", 1, .58), part("e2/4~ | a2/4' | c#3/4~ | b2/4' | g#2/4~ | a2/4' | f#2/4~ | b2/4'", 16, .64),
    lead("r/2 b4/1~ e5/1~ | f#5/3~ e5/1' | r/1 g#5/1~ b5/2~ | f#5/4' | r/1 b4/.5~ e5/.5~ g#5/2~ | a5/2~ g#5/1~ e5/1' | c#5/1~ e5/1~ a5/2~ | f#5/4'", 7, .62), apart=.026, auto=[("Cutoff", "Rise", "Whole phrase", .3)], balance={1: -.08, 7: .04, 16: .15}, loud=[(0, .13), (6, .5), (11, .8), (15.9, .3), (16, .4), (22, 1), (26, .7), (32, .15)])
players("Anvil Hymn", "Cinematic", "Dark", "Doom Forge", 66, "c", "phrygian", "i II i-III v-iv",
    part("[c2 c3 g3]/1.5> [c2 c3 g3]/.5> [c2 c3 g3]/2> | [db2 db3 ab3]/3> r/1 | [c2 c3 g3]/1.5> [c2 c3 g3]/.5> [eb2 eb3 bb3]/2> | [gb2 gb3 db4]/2> [f2 f3 c4]/2>", 5, .9), lead("r/2 g3/1~ ab3/1~ | ab3/2~ f3/2' | r/2 g3/1~ c4/1~ | db4/2~ c4/2'", 1, .82),
    part("r/4 | r/4 | r/4 | r/4 | eb4/4~ | f4/4' | eb4/2~ g4/2~ | gb4/2~ f4/2'", 16, .8), soft={5: (0, 4), 1: (5, 3), 16: (5, 4)}, seats=(-27, -55, 10), balance={1: .1, 5: -.22, 16: -.03}, loud=[(0, .8), (8, .7), (15, 1), (16, .9), (28, 1), (32, 1)])
# ---- After the first listening (28 Dec 2026): low brass in trance, and drum and bass and jungle
players("Molten Sky", "Trance", "Transcendent", "Trance Forge", 136, "a", "minor", "i VI III VII i VI iv Vsus4-V",
    part("[a2 e3 a3 c4]/8' | [f2 c3 a3 c4]/8' | [c3 g3 c4 e4]/8' | [g2 d3 b3 d4]/8' | [a2 e3 c4 e4]/8' | [f2 c3 a3 c4]/8' | [d3 a3 d4 f4]/8' | [e2 b2 a3 e4]/4~ [e2 b2 g#3 e4]/4'", 3, .7),
    part(" | ".join(" ".join(f"r/.5 {b}/.5.{'>' if i % 2 else ''}" for i in range(4)) for b in ("a2", "a2", "f2", "f2", "c3", "c3", "g2", "g2", "a2", "a2", "f2", "f2", "d3", "d3", "e2", "e2")), 4, .7),
    lead("r/8 | r/6 c4/1~ d4/1~ | e4/3~ g4/1~ | e4/2~ d4/2~ | d4/3~ b3/1~ | g3/3' r/1 | r/1 a3/1~ c4/1~ e4/1~ | a4/3~ g4/1~ | f4/3~ e4/1~ | c4/3' r/1 | d4/1~ f4/1~ a4/2~ | c5/2~ b4/1~ a4/1~ | b4/4~ | g#4/3' r/1", 1, .78),
        breath=0, apart=.014, life=1, seats=(0, 0, 10), balance={3: -.03, 4: .1, 1: .05}, auto=[("Cutoff", "Rise", "Whole phrase", .4)],
        loud={0: [(0, .42), (8, .55), (14, .5), (24, .7), (31, .6), (32, .65), (48, .92), (55, 1), (56, .85), (62, .85), (64, .4)], 4: [(0, .45), (16, .6), (32, .7), (56, 1), (64, 1)]})
CANOPY = ("[f4 a4 c5 e5]", "[f4 a4 c5 e5]", "[f4 a4 bb4 d5]", "[e4 g4 bb4 d5]")
players("Canopy", "Drum & Bass", "Groovy", "Jungle Forge", 165, "d", "minor", "i9 i9 VImaj7 VII7",
    lead("r/4 | r/2.5 a4/.5< c5/.5. d5/.5. | f5/1.5>~ e5/.5~ d5/1' r/1 | r/1 c5/.5. d5/.5. e5/.5~ c5/.5 a4/1' | d5/.5.> r/.5 d5/.5. f5/.5 a5/1.5>' r/.5 | r/1 g5/.5~ f5/.5~ e5/.5 f5/.5. d5/1' | bb5/1.5>~ a5/.5~ f5/.5. d5/.5. f5/1' | e5/.5. g5/.5. r/.5 e5/.25 d5/.25 c5/.5 a4/.5 d5/1>'", 1, .82),
    part(" | ".join(f"r/1.5 {c}/.25. r/1 {c}/.25.> r/1" if i % 2 == 0 else f"r/.75 {c}/.25. r/.5 {c}/1.5> r/1" for i, c in enumerate(CANOPY)), 5, .72),
    part("d2/1.5> d2/.25. r/.25 a2/.5 c3/.5~ d3/.5' r/.5 | r/.5 d2/1 f2/.5 e2/.5~ c2/.5 d2/.5' r/.5 | bb1/1.5> bb1/.25. r/.25 f2/.5 a2/.5~ bb2/.5' r/.5 | r/.5 c2/1 e2/.5 g2/.5~ bb2/.5 a2/.5' r/.5", 2, .82),
        struck=(5,), groove=(0, -.03, .02, -.02, .03, -.03, .02, 0), life=1, seats=(-5, 10, -25), balance={5: -.12, 2: .06}, tight={1: .025, 2: .03, 5: .014}, loud=[(0, .65), (8, .75), (15, .8), (16, .85), (28, 1), (32, 1)])
players("Silver Rain", "Drum & Bass", "Beautiful", "Liquid Forge", 174, "g", "major", "IVmaj9 V6 iii7 vi7",
    lead("r/1 b5/1.5~ a5/.5~ g5/1~ | e5/3' r/1 | r/1 a5/1.5~ f#5/.5~ d5/1~ | e5/1~ f#5/2' r/1 | r/1 d6/1.5~ b5/.5~ a5/1~ | f#5/1~ a5/2' r/1 | b5/1~ g5/1~ e5/1~ g5/1~ | f#5/2~ e5/2'", 1, .74),
    part("[e4 g4 b4]/8' | [d4 f#4 b4]/8' | [d4 f#4 a4]/8' | [d4 g4 b4]/8'", 16, .6),
    part("c3/2.5~ g2/.5~ c3/1' | c3/3' r/1 | d3/2.5~ a2/.5~ d3/1' | d3/3' r/1 | b2/2.5~ f#2/.5~ b2/1' | b2/3' r/1 | e2/2.5~ b2/.5~ e3/1' | e2/3' r/1", 6, .76),
        breath=0, life=1.2, seats=(-10, -5, -15), balance={6: .08, 16: -.15, 1: .05}, laid={1: (.018, .01)}, loud=[(0, .4), (7, .55), (8, .5), (15, .7), (16, .65), (22, 1), (28, .8), (32, .45)])
shared("Rude Fanfare", "Drum & Bass", "Dark", "Shouting Saxes; Offbeat Brass", 165, "g", "minor", "i7 i7-VII7 i7 VImaj7-VII7 x2",
    part("[g4 bb4 d5 f5]/.25.> r/.5 [g4 bb4 d5 f5]/.25. r/1.5 [g4 bb4 d5 g5]/1> r/.5 | r/2.75 [f4 a4 c5 eb5]/.25. [g4 bb4 d5]/.5.> r/.5 | [g4 bb4 d5 f5]/.25.> r/.5 [g4 bb4 d5 f5]/.25. r/1.5 [g4 bb4 d5 g5]/1> r/.5 | r/.5 [eb4 g4 bb4 d5]/.5.> r/.25 [eb4 g4 bb4 d5]/.25. r/.5 [f4 a4 c5 eb5]/1.5> r/.5 |"
         "[g4 bb4 d5 f5]/.25.> r/.5 [g4 bb4 d5 f5]/.25. r/1.5 [g4 bb4 d5 g5]/1> r/.5 | r/1 d5/.5. f5/.25 g5/.25 r/.5 bb5/.5 g5/.5. f5/.5. | [g4 bb4 d5 f5]/.25.> r/.5 [g4 bb4 d5 f5]/.25. r/1.5 [g4 bb4 d5 g5]/1> r/.5 | [c5 eb5 g5]/.25.> r/.25 [c5 eb5 g5]/.25. r/.25 [d5 f#5 a5]/.5.> r/.5 [d5 f#5 c6]/1.5> r/.5", 5, .8),
    part("g2/1.75> g2/.25 r/.5 d3/.5 f3/1' | r/.5 g2/1 bb2/.5 a2/.5~ f2/.5 g2/1' | g2/1.75> g2/.25 r/.5 d3/.5 f3/1' | eb2/1.5> g2/.5 f2/1.5 r/.5", 16, .78), struck=(5,), groove=(0, -.02, .02, -.02, .02, -.02, .02, 0), life=1.1, balance={16: .02}, loud=[(0, .8), (12, .9), (16, .8), (28, 1), (32, 1)])
shared("Rain on the Night Bus", "Drum & Bass", "Melancholic", "Mellow Flute Tape; Velvet Flugelhorns", 174, "d", "major", "IVmaj9 Vadd9 iii7 vi9",
    part("[b3 d4 f#4 a4]/8' | [a3 c#4 e4 b4]/8' | [a3 c#4 e4]/8' | [a3 b3 d4 f#4]/8'", 1, .62), part("g2/3~ b2/1' | g2/3' r/1 | a2/3~ c#3/1' | a2/3' r/1 | f#2/3~ a2/1' | f#2/3' r/1 | b2/3~ a2/1' | b2/3' r/1", 16, .66),
    lead("r/2 f#5/1.5~ e5/.5~ | d5/1~ a4/2' r/1 | r/2 e5/1.5~ c#5/.5~ | b4/1~ a4/2' r/1 | r/2 c#5/1~ e5/1~ | a5/1.5~ f#5/.5~ e5/2' | r/1 d5/1~ f#5/1~ a5/1~ | b5/1~ a5/1~ f#5/2'", 7, .66), breath=0, apart=.02, balance={7: .08, 16: .08}, loud=[(0, .3), (6, .55), (9, .4), (16, .55), (22, .9), (24, .7), (29, 1), (32, .4)])
shared("Cassette Break", "Drum & Bass", "Groovy", "Close Flute", 128, "c", "minor", "i9 IV13 i9 IV13 i9 IV13 VImaj7 V7#9",
    lead("r/.5 c5/.25. eb5/.25~ f5/.25 f#5/.25~ g5/.5.> r/.25 bb5/.25~ g5/.25. r/.25 f5/.25 eb5/.25. r/.5 | c6/.75>~ a5/.25~ g5/.25 a5/.25. r/.5 eb5/.25 f5/.25~ d5/.25 c5/.75' r/.5 | g5/.25. g5/.25. r/.25 g5/.25.> bb5/.25 c6/.25. r/.25 eb6/.5>:9~ d6/.25:1~ c6/.25 bb5/.25~ g5/.25. r/.75 | r/.25 f5/.25~ g5/.25 a5/.25~ c6/.25 d6/.25~ eb6/.5~ d6/.25 c6/.25~ a5/.5':10 r/1:1 |"
         "g6/1>:14 f6/.25:1 eb6/.25~ c6/.5~ bb5/.25 c6/.25~ g5/.25 bb5/.25~ f5/.25 g5/.25. r/.5 | r/.5 a5/.25. a5/.25.> r/.25 c6/.25. r/.25 a5/.25. g5/.25 a5/.25~ eb5/.5~ d5/.5' r/.5 | c6/.3333~ eb6/.3333~ g6/.3333~ eb6/.25 c6/.25~ bb5/.25 g5/.25~ ab5/.5~ c6/.25 bb5/.25~ ab5/.25 g5/.25~ eb5/.5' | f5/.25 ab5/.25~ b5/.25 d6/.25~ f6/.5>~ eb6/.25 d6/.25~ b5/.5~ ab5/.25 g5/.25. r/1", 1, .8),
        swing=30, life=1.2, tight={1: .022, 9: .022, 10: .022, 14: .022}, loud=[(0, .55), (7, .75), (8, .6), (15, .85), (16, .95), (20, .8), (24, .8), (29, 1), (32, .55)])
shared("Skyline Rewind", "Drum & Bass", "Dark", "Growl Lead; Sax and Saw", 174, "e", "minor", "i i i VI-VII i i VI-iv v",
    lead("e4/1.5>~ g4/.5~ b4/1' r/1 | r/.5 a4/.5. b4/.25. a4/.25. g4/.5~ e4/1' r/1 | e4/1.5>~ g4/.5~ d5/1' r/1 | r/.5 c5/.5. b4/.25. a4/.25. b4/1.5' r/1 | e5/2>~ d5/.5~ b4/.5~ d5/1' | r/1 g5/.5. f#5/.25. e5/.25. d5/.5~ b4/.5' r/1 | c5/.75. c5/.75. b4/.5. a4/.75. a4/.75. g4/.5. | b4/2.5>' r/1.5", 1, .82),
        life=1.1, loud=[(0, .55), (6, .75), (8, .6), (15, .85), (16, .95), (22, .8), (24, .75), (29, 1), (32, .8)])
# ---- After the second listening (28 Dec 2026): jazz flute solos for lo-fi, jungle and (in the place of the old Cassette Break) breakbeat
shared("Window Seat", "Hip-hop", "Melancholic", "Lo-fi Flute", 82, "bb", "major", "ii9 V13 Imaj9 VI7b9 ii9 V13 Imaj9 VI7b9",
    lead("r/1 r/.5 c5/.25 eb5/.25~ g5/.25 bb5/.5~ a5/.25~ g5/.25 eb5/.25 r/.5 | d5/1.25:9~ c5/.25:1~ a4/.5' r/1 f5/.25 gb5/.25~ g5/.25 a5/.25~ | c6/.75>~ a5/.25~ f5/.5~ d5/.25 c5/.25~ d5/.5' r/1.5 | r/.5 f5/.25. f5/.25. ab5/.5>~ g5/.25 f5/.25~ d5/.25 b4/.25~ ab4/.5~ g4/1' |"
         "eb5/.3333~ g5/.3333~ bb5/.3333~ d6/1>~ c6/.25 bb5/.25~ g5/.5' r/.5 c6/.25. bb5/.25. | ab5/.0833~ a5/.4167~ c6/.5~ g5/.25 f5/.25~ eb5/.5~ d5/.25 eb5/.25~ f5/.25 gb5/.25~ f5/.5~ d5/.5' | r/.5 a5/.25 bb5/.25~ f5/.5~ d5/.5' r/.5 c5/.25 d5/.25~ f5/.5~ g5/.5~ | bb5/.5~ ab5/.25 g5/.25~ f5/.5~ d5/.25 eb5/.25~ d5/.5~ b4/.5' r/1", 1, .74),
        swing=45, life=1.3, apart=.006, laid={1: (.012, 0), 9: (.012, 0)}, loud=[(0, .4), (6, .6), (8, .7), (15, .5), (17, .95), (22, .7), (28, .75), (32, .4)])
shared("Night Heron", "Drum & Bass", "Melancholic", "Jazz Flute", 165, "a", "minor", "i9 i9 VImaj9 VImaj9 iv9 iv9 V7#9 V7#9 x2",
    lead("r/1 e5/.5 g5/.5 b5/1.5>:9~ a5/.5:1~ | g5/.5 a5/.5~ e5/1' r/.5 d5/.5. e5/.5. g5/.5. | a5/2~ g5/.5 e5/.5~ c5/1~ | e5/1.5' r/.5 c6/.5.> r/.5 b5/.5 g5/.5 | f5/.5 a5/.5~ c6/.5 e6/1.5>~ d6/.5 c6/.5~ | a5/.5 c6/.5~ a5/.5 f5/.5~ e5/1' r/1 | r/.5 g5/.5.> g5/.5. g#5/.5~ b5/.5 d6/.5~ c6/.5 b5/.5~ | g#5/.5 f5/.5~ e5/.5 d5/.5~ e5/1.5' r/.5 |"
         "a5/.25~ b5/.25~ c6/.5~ b5/.5 g5/.5~ e6/1.5>~ d6/.5~ | c6/.5 b5/.5~ a5/.5 g5/.5~ a5/.5. r/.5 e5/.5. g5/.5. | a5/.3333~ c6/.3333~ e6/.3333~ g6/1>~ e6/.5 c6/.5~ b5/.5 a5/.5~ | g5/1~ e5/.5 g5/.5~ a5/1':10 r/1:1 | r/.5 d6/.5.> d6/.5. c6/.5~ d6/.5 f6/.5~ e6/.5 c6/.5~ | a5/.5 b5/.5~ c6/.5 e6/.5~ d6/1.5' r/.5 | e6/1.5>:14 d6/.5:1~ b5/.5 g#5/.5~ f5/.5 d5/.5~ | e5/2.5' r/1.5", 1, .78),
        life=1.1, tight={1: .022, 9: .022, 10: .022, 14: .022}, loud=[(0, .5), (7, .65), (8, .6), (17, .85), (24, .55), (29, .7), (32, .65), (38, .85), (41, 1), (47, .75), (48, .8), (57, 1), (62, .5), (64, .35)])
