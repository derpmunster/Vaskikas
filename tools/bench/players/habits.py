# What the recorded players do from note to note and within a long one: vibrato by the age of the note, joins
# without the tongue, and the ends of notes. (docs/WIND_NOTES.md holds what came out of it.)
#   python3 -I tools/bench/players/habits.py [instrument ..]
import os; os.environ.setdefault("OMP_NUM_THREADS", "1")
import sys
from pathlib import Path
sys.path.insert(0, str(Path(__file__).parent))
import numpy as np, recordings, tones

ALL = "trumpet horn trombone tuba flute oboe clarinet bassoon altosax barisax flugelhorn baritone englishhorn bassclarinet".split()
def db(band): return 10 * np.log10((band.astype(float) ** 2).sum(0) + 1e-12)

def vibrato(notes):
    """The strongest swing between 4 and 7.5 a second in half a second of a held note, by how old the note is."""
    out = []
    for n in notes:
        t = n["t"]; good = (t > 0.1) & (t < n["end"] - n["start"] - 0.08)
        if good.sum() < 100: continue
        c = n["cents"].astype(float); l = db(n["band"])
        for a in np.arange(0.1, n["end"] - n["start"] - 0.6, 0.25):
            w = (t >= a) & (t < a + 0.5); x = t[w] - t[w].mean()
            if w.sum() < 90 or not np.all(np.isfinite(c[w])): continue
            h = np.hanning(w.sum()); best = (0, 0, 0)
            cc, ll = (y[w] - np.polyval(np.polyfit(x, y[w], 2), x) for y in (c, l))
            for f in np.arange(4, 7.6, 0.25):
                e = np.exp(-2j * np.pi * f * x) * h; p, q = 2 * abs((cc * e).sum()) / h.sum(), 2 * abs((ll * e).sum()) / h.sum()
                if p / 4 + q > best[1] / 4 + best[2]: best = (f, p, q)
            out.append((a + 0.25, *best))
    return np.array(out)

def joins(notes):
    """Notes that follow each other without a gap and without the tongue: how far the sound dips, and how long the pitch takes."""
    out = []; every = 0
    for a, b in zip(notes, notes[1:]):
        if b["start"] - a["end"] > 0.12 or a["pitch"] == b["pitch"] or a["end"] - a["start"] < 0.12 or b["end"] - b["start"] < 0.18: continue
        every += 1; t = b["t"]; e = db(b["band"]); after = e[(t > 0.08) & (t < 0.16)].mean(); near = (t > -0.09) & (t < 0.05); before = e[t < -0.05].mean() if (t < -0.05).any() else after
        dip = min(after, before) - e[near].min()
        if dip > 8: continue
        high = db(b["band"][3:]); step = b["pitch"] - a["pitch"]; low = e[near] < min(after, before) - 0.5 * dip
        c = b["cents"]; ok = (t > 0) & (t < 0.12); settled = np.median(c[(t > 0.1) & (t < 0.2)])
        out.append((abs(step), dip, high[(t > 0.08) & (t < 0.16)].mean() - high[near].min(), low.sum() * 5.0, c[(t > 0.01) & (t < 0.03)].mean() - settled))
    return np.array(out), every

def ends(notes):
    """How the sound goes away before a rest: ms from 3 dB to 20 dB under the held level, and the same for the treble."""
    out = []
    for a, b in zip(notes, notes[1:] + [None]):
        if b is not None and b["start"] - a["end"] < 0.12: continue
        t = a["t"]; e = db(a["band"]); hi = db(a["band"][4:]); long = a["end"] - a["start"]
        if long < 0.3: continue
        body = (t > 0.35 * long) & (t < 0.7 * long); r = []
        for x in (e, hi):
            ref = np.median(x[body]); under3 = np.where((t > 0.4 * long) & (x > ref - 3))[0]; 
            if not len(under3): break
            gone = np.where((t > t[under3[-1]]) & (x < ref - 20))[0]
            if not len(gone): break
            r.append((t[gone[0]] - t[under3[-1]]) * 1000)
        if len(r) == 2: out.append(r)
    return np.array(out)

if __name__ == "__main__":
    for name in sys.argv[1:] or ALL:
        for player in (tones.MAIN[name], "urmp"):
            source = "sax" if player == "urmp" and name in ("altosax",) else name
            tracks = recordings.load(source, player)
            if not tracks: continue
            v = [vibrato(t["measured"]) for t in tracks]; v = [x for x in v if len(x)]; line = f"{name:12s} {player:5s}"
            if v:
                v = np.concatenate(v)
                for lo, hi in ((0.3, 0.45), (0.45, 0.8), (0.8, 1.5), (1.5, 9)):
                    w = v[(v[:, 0] >= lo) & (v[:, 0] < hi)]
                    if len(w) > 5: line += f" | {lo}s {np.median(w[:,2]):.0f} (most {np.percentile(w[:,2],90):.0f}) cents {np.median(w[:,3]):.1f} dB {np.median(w[:,1]):.1f}/s"
            print(line); j = [joins(t["measured"]) for t in tracks]; every = sum(x[1] for x in j); j = [x[0] for x in j if len(x[0])]
            if j:
                j = np.concatenate(j); near = j[j[:, 0] <= 2]; far = j[j[:, 0] > 2]
                for tag, w in (("steps", near), ("leaps", far)):
                    if len(w): print(f"      slurs, {tag}: {len(w)} of {every}, dip {np.median(w[:,1]):.1f} dB (treble {np.median(w[:,2]):.1f}) for {np.median(w[:,3]):.0f} ms, first pitch {np.median(w[:,4]):+.0f} cents (spread {np.percentile(w[:,4],80)-np.percentile(w[:,4],20):.0f})")
            q = [ends(t["measured"]) for t in tracks]; q = [x for x in q if len(x)]
            if q: q = np.concatenate(q); print(f"      ends: {len(q)}, 3 to 20 dB down in {np.percentile(q[:,0],25):.0f} / {np.median(q[:,0]):.0f} / {np.percentile(q[:,0],75):.0f} ms, treble {np.median(q[:,1]):.0f}")
