# Sets the life of an instrument and the habits of its player until the figures of its notes are those of the recorded player.
#   python3 -I tools/bench/players/fit.py clarinet drawn [rounds]          prints the values for WindInstruments.h
import os; os.environ.setdefault("OMP_NUM_THREADS", "1"); os.environ.setdefault("OPENBLAS_NUM_THREADS", "1")      # (before numpy: the work is shared out by tracks)
import os, subprocess, sys
from pathlib import Path
sys.path.insert(0, str(Path(__file__).parent))
os.environ.setdefault("OMP_NUM_THREADS", "1")
import numpy as np
import against, measure, recordings, tell, tones

# a value of ours, the figure that shows it, and how: "x" is multiplied by what is missing, "+" gets it added; the last is the least step
RULES = [("lowSlow", "low slow", "x"), ("highSlow", "high slow", "x"), ("lowFast", "low fast", "x"), ("highFast", "high fast", "x"), ("follow", "high with level", "+"),
         ("slowDb", "level slow", "x"), ("fastDb", "level fast", "x"), ("trendCents", "|pitch trend", "x"), ("trendDb", "|level trend", "x"), ("slowCents", "pitch slow", "x"), ("fastCents", "pitch fast", "x"),
         ("vibCents", "pitch vib", "x"), ("vibDb", "level vib", "x"), ("scoopMean", "pitch at 35", "+"), ("scoopSpread", "~pitch at 35", "x"),
         ("lateDb", "high at 50", "-"), ("under", "start 30", "-")] + [(f"noise{b - 1}", f"noise {b}", "+") for b in range(2, 8)] + [("noiseStart", "noise start 4", "+"), ("lead", "start 0", "ms"), ("early", "end -40", "-ms")]

def value(X, name):
    i = tell.NAMES.index(name.strip("|~")); x = X[:, i]; x = x[np.isfinite(x)]
    if len(x) < 10: return np.nan
    return np.median(np.abs(x)) if name[0] == "|" else np.subtract(*np.percentile(x, [84, 16])) if name[0] == "~" else np.median(x)

if __name__ == "__main__":
    instrument, method = sys.argv[1:3]; rounds = int(sys.argv[3]) if len(sys.argv) > 3 else 6
    tracks = tones.aside(recordings.load(instrument, tones.MAIN[instrument]))
    pick = tracks[::max(1, len(tracks) // 4)][:4]; X, *_ = tell.table(tracks); names = list(tell.NAMES)
    lines = subprocess.run([against.BLOW, instrument, method, "-", "1"], env=dict(os.environ, VASKIKAS_VALUES="1"), capture_output=True, text=True).stdout.split()
    now = {a.split("=")[0]: float(a.split("=")[1]) for a in lines}; third = "mid" if np.isfinite(X[:, names.index("high fast")]).mean() < 0.3 else "high"
    for r in range(rounds):
        against.EXTRA.clear(); against.EXTRA.update(now); mine = against.ours(pick, instrument, method); Y, *_ = tell.table(mine)
        d = tell.apart(tell.table(pick), tell.table(mine))[0]; print(f"round {r}: apart {d:.2f}", flush=True)
        for v, figure, how in RULES:
            figure = figure.replace("high", third); a, b = value(X, figure), value(Y, figure)
            if not np.isfinite(a) or not np.isfinite(b): continue
            if how == "x": now[v] = max(now[v], 0.02) * np.clip((max(a, 1e-3) / max(b, 1e-3)) ** 0.8, 0.4, 2.5)
            elif how[-2:] == "ms": now[v] = float(np.clip(now[v] + (-1 if how[0] == "-" else 1) * 0.0007 * np.clip(a - b, -8, 8), 0.02, 0.12))
            else: now[v] += (0.7 if how == "+" else -0.7) * np.clip(a - b, -8, 8)
        now["lowFast"] = min(now["lowFast"], 0.5); now["highFast"] = min(now["highFast"], 2.0); now["fastDb"] = min(now["fastDb"], 0.1); now["under"] = max(0, now["under"]); now["lateDb"] = max(0, now["lateDb"]); now["follow"] = np.clip(now["follow"], 0, 4)
    print(" ".join(f"{k}={v:.3g}" for k, v in now.items())); (Path("/tmp") / f"fit_{instrument}_{method}.txt").write_text(" ".join(f"--{k}={v:.4g}" for k, v in now.items()))
