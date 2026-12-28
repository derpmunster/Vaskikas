# The tone of every instrument, from the recordings: for every key, how strong each overtone is at a middle loudness and
# how much stronger it gets, against the whole, when the note is 10 dB louder. Writes Source/DSP/WindTones.h.
#   python3 -I tools/bench/players/tones.py [--show]
import os; os.environ.setdefault("OMP_NUM_THREADS", "1"); os.environ.setdefault("OPENBLAS_NUM_THREADS", "1")      # (before numpy: the work is shared out by tracks)
import sys
from pathlib import Path
sys.path.insert(0, str(Path(__file__).parent))
import numpy as np, recordings, iowa
from tell import db

K, BANDS, FLOOR = 32, 9, -84
MAIN = {"clarinet": "cb05", "trumpet": "cb01", "flute": "cb07", "oboe": "cb08", "horn": "cb11", "trombone": "cb03", "tuba": "cb03", "altosax": "cb10", "barisax": "cb04", "bassoon": "urmp",
        "bassclarinet": "cb06", "englishhorn": "cb08", "flugelhorn": "cb01", "baritone": "cb03", "sopranosax": "iowa", "altoflute": "iowa", "basstrombone": "iowa"}

# The gain of the single notes was set anew for each loudness, so their level says little: what was asked of the player counts (in 10 dB from mf).
ASKED = {"pp": -1.2, "mf": 0.0, "ff": 1.3}

def aside(tracks):
    pieces = sorted({t["piece"] for t in tracks}); return [t for t in tracks if pieces.index(t["piece"]) % 4 != 3 or len(pieces) < 6]

def rows(tracks):
    """key, level, overtones and noise against the level (dB) of every held note."""
    out = []
    for t in tracks:
        for m in t["measured"]:
            T = m["end"] - m["start"]
            if T < 0.3: continue
            held = (m["t"] > 0.12) & (m["t"] < (T - 0.06 if t["player"] != "iowa" else min(T - 0.1, 1.5)))
            if held.sum() < 5: continue
            a = (m["amp"][:, held].astype(float) ** 2).mean(1); level = 10 * np.log10(a.sum() + 1e-14)
            if level < -70: continue
            v = np.full(K, np.nan); n = min(K, len(a)); v[:n] = 10 * np.log10(a[:n] + 1e-14) - level
            q = 10 * np.log10((m["noise"][:, held].astype(float) ** 2).mean(1) + 1e-14) - level
            out.append((m["pitch"], level, v, q, t["piece"]))
    return out

def fit(R, keys, level0, wide=1.3, prior=None):
    """Every key from its own notes and those of its neighbours: value at level0, and dB for every 10 dB."""
    p = np.array([r[0] for r in R]); x = np.array([ASKED.get(r[4][:2], (r[1] - level0) / 10) if r[4][:2] in ASKED and len(r[4]) < 7 else (r[1] - level0) / 10 for r in R]); Y = np.array([np.r_[r[2], r[3]] for r in R])
    base, slope = np.full((len(keys), Y.shape[1]), np.nan), np.zeros((len(keys), Y.shape[1]))
    for i, k in enumerate(keys):                                                   # a key with notes enough of its own is itself: neighbours differ (the throat of a clarinet)
        own = (np.round(p) == k).sum(); s = wide if own < 3 else 0.7 if own < 8 else 0.45
        near = np.exp(-0.5 * ((p - k) / s) ** 2) * (np.abs(p - k) < 5)
        for j in range(Y.shape[1]):
            ok = np.isfinite(Y[:, j]); w = near * ok
            if w.sum() < 0.6: continue
            y = np.where(ok, Y[:, j], 0); mx, my = (w * x).sum() / w.sum(), (w * y).sum() / w.sum()
            s0 = prior[1][i, j] if prior is not None else 0.0; strength = 12.0 if prior is not None else 0.4
            s = ((w * (x - mx) * (y - my)).sum() + strength * s0) / ((w * (x - mx) ** 2).sum() + strength)
            base[i, j] = my - s * mx; slope[i, j] = s
    # a slope is a noisy figure: what neighbouring keys and overtones agree on
    w = np.exp(-0.5 * ((keys[:, None] - keys[None]) / 1.5) ** 2); S = np.nan_to_num(slope); S = w @ S / w.sum(1)[:, None]
    H = np.pad(S[:, :K], ((0, 0), (1, 1)), "edge"); S[:, :K] = 0.25 * H[:, :-2] + 0.5 * H[:, 1:-1] + 0.25 * H[:, 2:]
    return base, np.where(np.isfinite(slope), S, slope)

def together(instrument):
    main, single = [t for t in recordings.load(instrument, MAIN[instrument])] if MAIN[instrument] != "iowa" else [], iowa.load(instrument)
    A, B = rows(aside(main)), rows(single)
    if not A and not B: return None
    low, high = int(min(r[0] for r in A + B)), int(max(r[0] for r in A + B)); keys = np.arange(low, high + 1)
    info = {}
    if B:                                                                          # how loud pp, mf and ff are
        lev = {q: {} for q in ("pp", "mf", "ff")}
        for r in B: lev[r[4][:2]].setdefault(r[0], []).append(r[1])
        mid = np.median([r[1] for r in B if r[4][:2] == "mf"])
        info = {q: float(np.median([np.mean(v) for v in d.values()]) - mid) for q, d in lev.items() if d}
        b = fit(B, keys, mid)
    if not A: base, slope = b
    else:
        l0 = np.median([r[1] for r in A]); a = fit(A, keys, l0, prior=b if B else None); base, slope = a[0], np.where(np.isfinite(a[0]), a[1], b[1] if B else a[1])
        if B:                                                                      # keys the player did not play: the single notes, with the player's microphone put on
            both = np.isfinite(a[0]) & np.isfinite(b[0]); k = np.arange(1, K + 1); f = 440 * 2 ** ((keys[:, None] - 69) / 12) * k; u = np.log2(f / 1000)
            both_h = both[:, :K] & (np.maximum(a[0], b[0])[:, :K] > -45) & (f < 9000)
            poly = np.polyfit(u[both_h], (a[0] - b[0])[:, :K][both_h], 3) if both_h.sum() > 20 else [0]
            moved = b[0].copy(); moved[:, :K] += np.clip(np.polyval(poly, np.clip(u, -3.5, 3.2)), -12, 12)
            base = np.where(np.isfinite(a[0]), a[0], moved)
    # above what was heard the overtones go on falling
    H = base[:, :K]
    for i in range(len(keys)):
        last = np.flatnonzero(np.isfinite(H[i]))
        H[i] = np.interp(np.arange(K), last, H[i][last]) if len(last) else H[i - 1]
        over = np.arange(K) > (last[-1] if len(last) else K); H[i][over] = FLOOR
    N = base[:, K:]
    for j in range(N.shape[1]):
        ok = np.isfinite(N[:, j]); N[:, j] = np.interp(np.arange(len(keys)), np.flatnonzero(ok), N[ok, j]) if ok.any() else FLOOR
    total = 10 * np.log10((10 ** (H / 10)).sum(1)); H -= total[:, None]
    return dict(low=low, base=np.clip(np.hstack([H, N]), FLOOR, 0), slope=np.clip(np.nan_to_num(slope), -12, 24), notes=(len(A), len(B)), loud=info)

if __name__ == "__main__":
    from concurrent.futures import ProcessPoolExecutor
    import os; os.environ.setdefault("OMP_NUM_THREADS", "1")
    names = list(MAIN)
    with ProcessPoolExecutor(4) as pool: got = dict(zip(names, pool.map(together, names)))
    text = ["// Written by tools/bench/players/tones.py from measured recordings: never by hand.", "// ChoraleBricks (CC BY 4.0, Balke, Berndt, Mueller), URMP (CC0) and the University of Iowa's instrument samples. Levels of overtones only, no sound.",
            "#pragma once", "#include <cstdint>", "", "namespace vaskikas::dsp::windtone {", f"constexpr int kOvertones = {K}, kNoiseBands = {BANDS};",
            "/** base: half dB under the whole (an overtone) or above it, for each key from `low`; slope: quarter dB for every 10 dB louder. */", "struct Tone { int low, keys; float softest, loudest; const std::int8_t* base; const std::int8_t* slope; };"]
    rowsize = K + BANDS
    for n, g in got.items():
        if g is None: print(n, "nothing"); continue
        print(f"{n:14} keys {g['low']}..{g['low'] + len(g['base']) - 1}  notes {g['notes']}  against mf: {', '.join(f'{q} {v:.0f}' for q, v in g['loud'].items())}")
        if "--show" in sys.argv:
            for i in range(0, len(g["base"]), 6): print("   ", g["low"] + i, np.round(g["base"][i][:14]).astype(int), np.round(g["slope"][i][:14]).astype(int), "noise", np.round(g["base"][i][K:]).astype(int))
        for what, scale in (("base", 1.5), ("slope", 4)):
            v = np.clip(np.round(g[what] * scale), -127, 127).astype(int)
            text.append(f"inline constexpr std::int8_t {n}_{what}[] = {{ " + ",".join(map(str, v.ravel())) + " };")
        text.append(f"inline constexpr Tone {n} {{ {g['low']}, {len(g['base'])}, {g['loud'].get('pp', -12):.1f}f, {g['loud'].get('ff', 9):.1f}f, {n}_base, {n}_slope }};")
    text += ["}", ""]
    out = "\n".join(text).replace("half dB under the whole", "two thirds of a dB")
    (Path(__file__).resolve().parents[3] / "Source" / "DSP" / "WindTones.h").write_text(out)
