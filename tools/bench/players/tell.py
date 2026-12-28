# Can a program tell the notes of two players apart? Balanced per cent of notes put to the right player, always on
# pieces it has not met: 50 is a guess, 100 is certain. Two recorded players of one instrument say what is to be reached.
#   python3 -I tools/bench/players/tell.py                       the yardstick: every pair of recorded players
# Three figures, because a test that a sound is tuned by stops seeing faults:
#   motion   how the notes begin, move and end (a straight line through the figures of every note)
#   forest   the same figures, judged by many small trees (sees what only shows in combination)
#   tone     dB between the average overtones of both on the same keys, the microphone's own color (a smooth curve) taken out
import os; os.environ.setdefault("OMP_NUM_THREADS", "1"); os.environ.setdefault("OPENBLAS_NUM_THREADS", "1")      # (before numpy: the work is shared out by tracks)
import sys, warnings
from pathlib import Path
sys.path.insert(0, str(Path(__file__).parent))
import numpy as np
warnings.filterwarnings("ignore")

def db(x): return 20 * np.log10(np.maximum(x, 1e-7))
def split(y, dt=0.005):
    """How much a line moves slowly (under 2.5 Hz), at the speed of a vibrato (up to 9 Hz) and faster."""
    n = y.shape[-1]; y = y - y.mean(-1, keepdims=True); x = np.arange(n) - (n - 1) / 2
    trend = (y * x).sum(-1, keepdims=True) / (x ** 2).sum(); y = y - trend * x
    P = np.abs(np.fft.rfft(y * np.hanning(n) * 1.63, axis=-1)) ** 2 * 2 / n ** 2; f = np.fft.rfftfreq(n, dt)
    return [np.sqrt(P[..., (f >= a) & (f < b)].sum(-1)) for a, b in ((0, 2.5), (2.5, 9), (9, 40))] + [trend[..., 0] * n]

NAMES = []
def figures(m):
    """What one note does, without how it is colored on average. None for a note that is too short for it."""
    t = m["t"]; T = m["end"] - m["start"]
    if T < 0.32: return None
    held = (t > 0.12) & (t < T - 0.06); A = m["amp"].astype(float); total = db(np.sqrt((A ** 2).sum(0)))
    level = total[held].mean(); L = db(A) - total; mean = L[:, held].mean(1)
    k = np.arange(1, len(A) + 1); out = {}
    if level < -75: return None
    for n, v in zip(("slow", "vib", "fast", "trend"), split(m["cents"][held].astype(float))): out["pitch " + n] = v
    for n, v in zip(("slow", "vib", "fast", "trend"), split(total[held])): out["level " + n] = v
    for g, lo, hi in (("low", 1, 4), ("mid", 5, 9), ("high", 10, 16)):
        use = (k >= lo) & (k <= hi) & (mean > -45)
        s = split(L[use][:, held]) if use.any() else [np.array([np.nan])] * 4
        for n, v in zip(("slow", "vib", "fast"), s): out[f"{g} {n}"] = np.mean(v)
        # how far this group gets brighter when the note gets louder
        y = L[use][:, held].mean(0) if use.any() else np.full(held.sum(), np.nan); z = total[held] - level
        out[g + " with level"] = np.clip((y * z).sum() / ((z ** 2).sum() + 0.3 * len(z)), -3, 3)
        a = [np.interp(s, t, L[use].mean(0)) - y.mean() if use.any() else np.nan for s in (0.02, 0.05, 0.09)]
        for s, v in zip((20, 50, 90), a): out[f"{g} at {s}"] = v
    for s in (-0.04, -0.015, 0.0, 0.015, 0.03, 0.05, 0.08, 0.12): out[f"start {int(s * 1000)}"] = np.interp(s, t, 10 * np.log10((m["band"].astype(float) ** 2).sum(0))) - level
    for s in (0.015, 0.035, 0.06, 0.1): out[f"pitch at {int(s * 1000)}"] = np.interp(s, t, m["cents"]) - m["cents"][held].mean()
    for s in (-0.08, -0.04, 0.0, 0.04, 0.08): out[f"end {int(s * 1000)}"] = np.interp(T + s, t, total) - level
    N, B = db(m["noise"].astype(float)), db(m["band"].astype(float))
    for b in range(2, 8): out[f"noise {b}"] = N[b, held].mean() - level; out[f"noise start {b}"] = np.interp(0.03, t, N[b]) - N[b, held].mean()
    global NAMES; NAMES = list(out)
    return np.array(list(out.values()))

def table(tracks, floor=None):
    """Figures of all notes, and the piece each is from."""
    X, G, P = [], [], []
    few = len({t["piece"] for t in tracks}) < 4                                    # then every quarter of a piece counts as one
    for t in tracks:
        for i, m in enumerate(t["measured"]):
            v = figures(m)
            if v is not None: X.append(v); G.append(t["piece"] + (f"/{4 * i // len(t['measured'])}" if few else "")); P.append(m["pitch"])
    return np.array(X), np.array(G), np.array(P)

def judge(A, B, folds=5, seed=0):
    """A and B are tables. Balanced per cent right: (motion, forest)."""
    from sklearn.linear_model import LogisticRegression
    from sklearn.ensemble import ExtraTreesClassifier
    from sklearn.model_selection import StratifiedGroupKFold
    lo, hi = max(A[2].min(), B[2].min()) - 1, min(A[2].max(), B[2].max()) + 1         # only where both play
    A, B = ([v[(q[2] >= lo) & (q[2] <= hi)] for v in q] for q in (A, B))
    X = np.vstack([A[0], B[0]]); y = np.r_[np.zeros(len(A[0])), np.ones(len(B[0]))]; g = np.r_[A[1], B[1]]
    med = np.nanmedian(X, 0); X = np.where(np.isfinite(X), X, np.nan_to_num(med))
    lo, hi = np.percentile(X, [1, 99], axis=0); X = np.clip(X, lo, hi)
    right = np.zeros((2, len(y))); n = min(folds, len(np.unique(A[1])), len(np.unique(B[1])))
    for tr, te in StratifiedGroupKFold(max(2, n), shuffle=True, random_state=seed).split(X, y, g):
        mu, sd = X[tr].mean(0), X[tr].std(0) + 1e-9; Z = (X - mu) / sd
        for i, c in enumerate((LogisticRegression(C=0.05, class_weight="balanced", max_iter=2000), ExtraTreesClassifier(200, min_samples_leaf=4, class_weight="balanced", random_state=seed, n_jobs=1))):
            right[i, te] = c.fit(Z[tr], y[tr]).predict(Z[te]) == y[te]
    return tuple(50 * (r[y == 0].mean() + r[y == 1].mean()) for r in right)

def apart(A, B):
    """Figure by figure, how far two players' averages and spreads are from each other, counted in the spread of one player's notes.
    Two halves of one player give about 0.1, two recorded players 0.4 to 0.8. Returns the whole and a list, the largest first."""
    lo, hi = max(A[2].min(), B[2].min()) - 1, min(A[2].max(), B[2].max()) + 1
    a, b = (q[0][(q[2] >= lo) & (q[2] <= hi)] for q in (A, B)); out = []
    for i, n in enumerate(NAMES):
        u, v = a[:, i][np.isfinite(a[:, i])], b[:, i][np.isfinite(b[:, i])]
        if min(len(u), len(v)) < 10: continue
        qu, qv = np.percentile(u, range(5, 96, 5)), np.percentile(v, range(5, 96, 5)); spread = (np.percentile(np.r_[u - np.median(u), v - np.median(v)], 84) - np.percentile(np.r_[u - np.median(u), v - np.median(v)], 16)) / 2 + 1e-6
        out.append((float(np.abs(qu - qv).mean() / spread), n, float(np.median(u)), float(np.median(v))))
    return float(np.sqrt(np.mean([min(o[0], 4) ** 2 for o in out]))), sorted(out, reverse=True)

def tone(tracks):
    """Average overtones (dB, against the whole) for every key, when it is held."""
    out = {}
    for t in tracks:
        for m in t["measured"]:
            T = m["end"] - m["start"]
            if T < 0.25: continue
            held = (m["t"] > 0.1) & (m["t"] < T - 0.05); a = np.sqrt((m["amp"][:, held].astype(float) ** 2).mean(1)); out.setdefault(int(m["pitch"]), []).append(db(a / np.sqrt((a ** 2).sum())))
    return {p: np.mean([np.pad(v, (0, 40 - len(v)), constant_values=np.nan) for v in vs], 0) for p, vs in out.items() if len(vs) > 1}

def tone_distance(A, B, raw=False):
    """dB, over the overtones that matter; a smooth curve over frequency (the microphone and the room) is taken out first."""
    a, b = tone(A), tone(B); F, D, W = [], [], []
    for p in set(a) & set(b):
        f = 440 * 2 ** ((p - 69) / 12) * np.arange(1, 41); use = np.isfinite(a[p]) & np.isfinite(b[p]) & (np.maximum(a[p], b[p]) > -40) & (f < 9000)
        F += list(f[use]); D += list((a[p] - b[p])[use]); W += list(np.maximum(a[p], b[p])[use] + 50)
    if len(D) < 12: return np.nan
    F, D, W = np.array(F), np.array(D), np.array(W)
    if not raw: u = np.log2(F / 1000); D = D - np.polyval(np.polyfit(u, D, 3, w=np.sqrt(W)), u)
    return float(np.sqrt((W * D ** 2).sum() / W.sum()))

if __name__ == "__main__":
    import recordings, collections
    pairs = [("baritone", "cb02", "cb03"), ("altosax", "cb04", "cb10"), ("horn", "cb09", "cb11")] + [(i, p, "urmp") for i, p in (("clarinet", "cb05"), ("trumpet", "cb01"), ("flute", "cb07"), ("horn", "cb11"), ("oboe", "cb08"), ("trombone", "cb03"), ("tuba", "cb03"))]
    def work(p):
        a, b = recordings.load(p[0], p[1]), recordings.load(p[0], p[2]); A, B = table(a), table(b)
        return p, len(A[0]), len(B[0]), judge(A, B), tone_distance(a, b), tone_distance(a, b, True)
    within = [("clarinet", "cb05"), ("flute", "cb07"), ("trumpet", "cb01"), ("barisax", "cb04"), ("oboe", "cb08")]
    def say(name, a, b):
        A, B = table(a), table(b); m, f = judge(A, B)
        print(f"{name:26} {len(A[0]):4} and {len(B[0]):4} notes: motion {m:3.0f}, forest {f:3.0f}, apart {apart(A, B)[0]:.2f}, tone {tone_distance(a, b):4.1f} dB ({tone_distance(a, b, True):.1f} with the microphone)", flush=True)
        if "-v" in sys.argv: print("     " + ", ".join(f"{n} {u:.1f}/{v:.1f}" for d, n, u, v in apart(A, B)[1][:12]))
    for i, p, q in pairs: say(f"{i} {p} {q}", recordings.load(i, p), recordings.load(i, q))
    for i, p in within: a = recordings.load(i, p); say(f"{i} {p} with themselves", a[::2], a[1::2])
