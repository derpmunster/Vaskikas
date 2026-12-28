# Sets the life of an instrument and the habits of its player until the figures of its notes are those of the recorded player.
#   python3 -I tools/bench/players/fit.py clarinet drawn [rounds]          keeps the values in fits.json
#   python3 -I tools/bench/players/fit.py --write                          writes Source/DSP/WindFits.h from it
import os; os.environ.setdefault("OMP_NUM_THREADS", "1"); os.environ.setdefault("OPENBLAS_NUM_THREADS", "1")      # (before numpy: the work is shared out by tracks)
import os, subprocess, sys
from pathlib import Path
sys.path.insert(0, str(Path(__file__).parent))
os.environ.setdefault("OMP_NUM_THREADS", "1")
import numpy as np
import json, re
import against, measure, recordings, tell, tones
KEPT = Path(__file__).with_name("fits.json")

def write():
    """WindFits.h, from fits.json."""
    here = Path(__file__).resolve().parents[3] / "Source" / "DSP"; fits = json.loads(KEPT.read_text())
    of = lambda file, name: re.findall(r"(\w+) = [-\d.]+f", re.search(r"struct %s\n\{(.*?)\n\};" % name, (here / file).read_text(), re.S)[1])
    life, habits = of("WindDrawn.h", "WindLife"), of("WindPlayer.h", "WindHabits")
    num = lambda v: (lambda s: s + ("f" if "." in s else ".0f"))(f"{v:.4f}".rstrip("0") if v else "0.0") .replace(".f", ".0f")
    text = ["// Written by tools/bench/players/fit.py --write from fits.json, which it set by recorded players: never by hand.", "#pragma once", '#include "WindDrawn.h"', "", "namespace vaskikas::dsp::windfit {"]
    for i in tones.MAIN:
        if tones.MAIN[i] == "iowa": continue
        v = fits.get(i, {})
        text.append(f"inline constexpr WindLife {i}Life {{ " + ", ".join(f".{k} = {num(v[k])}" for k in life if k in v) + (", .noise = { " + ", ".join(num(v[f'noise{j}']) for j in range(8)) + " }" if v else "") + " };")
        text.append(f"inline constexpr WindHabits {i}Habits {{ " + ", ".join(f".{k} = {num(v[k])}" for k in habits if k in v) + " };")
    (here / "WindFits.h").write_text("\n".join(text + ["}", ""]))

# a value of ours, the figure that shows it, and how: "x" is multiplied by what is missing, "+" gets it added; the last is the least step
RULES = [("lowSlow", "low slow", "x"), ("highSlow", "high slow", "x"), ("lowFast", "low fast", "x"), ("highFast", "high fast", "x"), ("follow", "high with level", "+"),
         ("slowDb", "level slow", "x"), ("fastDb", "level fast", "x"), ("trendCents", "|pitch trend", "x"), ("trendDb", "|level trend", "x"), ("slowCents", "pitch slow", "x"), ("fastCents", "pitch fast", "x"),
         ("vibCents", "pitch vib", "x"), ("vibDb", "level vib", "x"), ("scoopMean", "pitch at 35", "+"), ("scoopSpread", "~pitch at 35", "x"),
         ("lateDb", "high at 50", "-"), ("under", "start 30", "-")] + [(f"noise{b}", f"noise {b}", "+") for b in range(2, 8)] + [("noiseStart", "noise start 3", "+"), ("noiseTop", "noise start 7", "+"), ("creep", "pitch trend", "+"), ("scoopTime", "pitch at 100", "scoop"), ("lead", "start 0", "ms"), ("early", "end -40", "-ms")]

# No recorded figure may ask for more than a listener would believe: low and short notes are hard to measure.
LIMITS = dict(lowFast=0.4, highFast=1.6, lowSlow=3.0, highSlow=6.0, fastDb=0.08, slowDb=1.8, trendDb=5.0, trendCents=14.0, slowCents=5.0, fastCents=0.8, scoopSpread=30.0, vibCents=12.0, vibDb=2.0, lateDb=14.0, under=6.0)

def value(X, name):
    i = tell.NAMES.index(name.strip("|~")); x = X[:, i]; x = x[np.isfinite(x)]
    if len(x) < 10: return np.nan
    return np.median(np.abs(x)) if name[0] == "|" else np.subtract(*np.percentile(x, [84, 16])) if name[0] == "~" else np.median(x)

if __name__ == "__main__":
    if "--write" in sys.argv: write(); raise SystemExit
    instrument, method = sys.argv[1:3]; rounds = int(sys.argv[3]) if len(sys.argv) > 3 else 6
    tracks = tones.aside(recordings.load(instrument, tones.MAIN[instrument]))
    pick = tracks[::max(1, len(tracks) // 4)][:4]; X, *_ = tell.table(tracks); names = list(tell.NAMES)
    lines = subprocess.run([against.BLOW, instrument, method, "-", "1"], env=dict(os.environ, VASKIKAS_VALUES="1"), capture_output=True, text=True).stdout.split()
    now = {a.split("=")[0]: float(a.split("=")[1]) for a in lines}; third = "mid" if np.isfinite(X[:, names.index("high fast")]).mean() < 0.3 else "high"
    if "--fresh" in sys.argv: now.update({f"noise{j}": 0.0 for j in range(8)}, noiseStart=3.0, trendCents=7.0, slowCents=1.0, scoopSpread=8.0, scoopMean=-5.0, slowDb=0.5, trendDb=3.0)
    for r in range(rounds):
        against.EXTRA.clear(); against.EXTRA.update(now); mine = against.ours(pick, instrument, method); Y, *_ = tell.table(mine)
        d = tell.apart(tell.table(pick), tell.table(mine))[0]; print(f"round {r}: apart {d:.2f}", flush=True)
        for v, figure, how in RULES:
            figure = figure.replace("high", third); a, b = value(X, figure), value(Y, figure)
            if not np.isfinite(a) or not np.isfinite(b): continue
            if how == "x": now[v] = max(now[v], 0.02) * np.clip((max(a, 1e-3) / max(b, 1e-3)) ** 0.8, 0.4, 2.5)
            elif how == "scoop":                                                    # what is left of it after a tenth of a second, against its beginning
                p, q = value(X, "pitch at 35"), value(Y, "pitch at 35")
                if min(-p, -q) > 2: now[v] = float(np.clip(now[v] * np.clip((np.clip(a / p, 0.03, 0.9) / np.clip(b / q, 0.03, 0.9)) ** 0.3, 0.7, 1.4), 0.015, 0.08))
            elif how[-2:] == "ms": now[v] = float(np.clip(now[v] + (-1 if how[0] == "-" else 1) * 0.0007 * np.clip(a - b, -8, 8), 0.02, 0.12))
            else: now[v] += (0.7 if how == "+" else -0.7) * np.clip(a - b, -8, 8)
        
        for k, most in LIMITS.items(): now[k] = min(now[k], most)
        for j in range(2, 8): now[f"noise{j}"] = float(np.clip(now[f"noise{j}"], -25, 12))
        now["noise0"] = now["noise1"] = min(0.0, now["noise2"]); now["noiseStart"] = float(np.clip(now["noiseStart"], 0, 18)); now["noiseTop"] = float(np.clip(now["noiseTop"], 0, 18)); now["creep"] = float(np.clip(now["creep"], -12, 12))
        now["under"] = max(0, now["under"]); now["lateDb"] = max(0, now["lateDb"]); now["follow"] = np.clip(now["follow"], 0, 4)
    import fcntl
    with open(KEPT.with_suffix(".lock"), "w") as lock:
        fcntl.flock(lock, fcntl.LOCK_EX); fits = json.loads(KEPT.read_text()) if KEPT.exists() else {}
        fits[instrument] = {k: round(float(v), 4) for k, v in now.items()}; KEPT.write_text(json.dumps(fits, indent=0, sort_keys=True))
