# Our player against a recorded one: plays the notes of their pieces, as loud as they did, measures both the same way.
#   python3 -I tools/bench/players/against.py clarinet drawn [-v] [--aside] [--other]
# --aside: the pieces that no value is chosen on. --other: against another recorded player of the instrument.
import os; os.environ.setdefault("OMP_NUM_THREADS", "1"); os.environ.setdefault("OPENBLAS_NUM_THREADS", "1")      # (before numpy: the work is shared out by tracks)
import os, subprocess, sys, tempfile
from concurrent.futures import ProcessPoolExecutor
from pathlib import Path
sys.path.insert(0, str(Path(__file__).parent))
import numpy as np, soundfile as sf
import measure, recordings, tell, tones
BLOW = os.environ.get("VASKIKAS_BLOW", str(Path(__file__).resolve().parents[3] / "build" / "blow"))
SR = 44100

def hall(seed=5, seconds=1.1, under=17):
    """The room the players sat in, roughly: a tail that fades by 60 dB in that time, so many dB under the straight sound."""
    r = np.random.default_rng(seed); n = int(seconds * SR); t = np.arange(n) / SR; h = r.standard_normal(n) * 10 ** (-3 * t / seconds) * (t > 0.008)
    F = np.fft.rfft(h); f = np.fft.rfftfreq(n, 1 / SR); h = np.fft.irfft(F / np.sqrt(1 + (f / 3500) ** 2) / np.sqrt(1 + (120 / (f + 1)) ** 4), n)
    h *= 10 ** (-under / 20) / np.sqrt((h ** 2).sum()); h[0] += 1; return h
HALL = hall()

def level(m):
    T = m["end"] - m["start"]; held = (m["t"] > min(0.12, 0.4 * T)) & (m["t"] < T - 0.05)
    return 10 * np.log10((m["amp"][:, held].astype(float) ** 2).sum(0).mean() + 1e-14) if held.any() else -90

EXTRA = {}        # name: value, for blow
def play(track, instrument, method, seed, middle):
    text = "\n".join(f"{m['start']:.4f} {m['end']:.4f} {m['pitch']} {np.clip(level(m) - middle, -20, 14):.2f}" for m in track["measured"])
    with tempfile.TemporaryDirectory() as d:
        p = subprocess.run([BLOW, instrument, method, d + "/o.wav", str(seed)] + [f"{k}={v:.5g}" for k, v in EXTRA.items()], input=text, text=True, capture_output=True)
        if p.returncode: raise SystemExit(p.stderr)
        x, _sr = sf.read(d + "/o.wav")
    n = 1 << int(np.ceil(np.log2(len(x) + len(HALL)))); x = np.fft.irfft(np.fft.rfft(x, n) * np.fft.rfft(HALL, n), n)[:len(x)]
    x += np.random.default_rng(seed).standard_normal(len(x)) * 2e-5
    return x

def _one(it):
    i, t, instrument, method, middle, sound, extra = it; EXTRA.clear(); EXTRA.update(extra); x = play(t, instrument, method, i + 1, middle)
    if sound: sf.write(f"{sound}/{instrument}_{method}_{i}.wav", x, SR)
    return dict(t, player="ours", measured=measure.analyse(x, SR, [(m["start"], m["end"], m["pitch"]) for m in t["measured"]]))

def ours(tracks, instrument, method, sound=None, workers=4):
    middle = np.median([level(m) for t in tracks for m in t["measured"]])
    jobs = [(i, dict(t, measured=[{k: m[k] for k in ("start", "end", "pitch", "t")} | {"amp": m["amp"].astype(np.float16)} for m in t["measured"]]), instrument, method, middle, sound, dict(EXTRA)) for i, t in enumerate(tracks)]
    with ProcessPoolExecutor(workers) as pool: return list(pool.map(_one, jobs))

def report(name, a, b, verbose):
    A, B = tell.table(a), tell.table(b); (m, f), (d, rows) = tell.judge(A, B), tell.apart(A, B)
    print(f"{name:34} motion {m:3.0f}  forest {f:3.0f}  apart {d:.2f}  tone {tell.tone_distance(a, b):.1f} dB ({tell.tone_distance(a, b, True):.1f} raw)", flush=True)
    if verbose: print("   figure: player / ours   " + "   ".join(f"{n} {u:.1f}/{v:.1f}" for _d, n, u, v in rows[:22]))

if __name__ == "__main__":
    os.environ.setdefault("OMP_NUM_THREADS", "1")
    words = [a for a in sys.argv[1:] if a[0] != "-"]; instrument, method = words[:2]
    tracks = recordings.load(instrument, tones.MAIN[instrument]); chosen = tones.aside(tracks); kept = [t for t in tracks if t not in chosen] if len(chosen) < len(tracks) else []
    EXTRA.update({a[2:].split("=")[0]: float(a.split("=")[1]) for a in sys.argv[1:] if a[:2] == "--" and "=" in a})
    use = kept if "--aside" in sys.argv else chosen
    mine = ours(use, instrument, method, words[2] if len(words) > 2 else None)
    report(f"{instrument} {method}", use, mine, "-v" in sys.argv)
    if "--other" in sys.argv:
        for p in ("urmp",): report(f"{instrument} {method} and {p}", recordings.load(instrument, p), mine, False)
