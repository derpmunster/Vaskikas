# The single notes of the University of Iowa (theremin.music.uiowa.edu, free for any use): finds the notes in its chromatic
# runs and measures them like the others. player is "iowa", piece says how loud and whether with vibrato.
#   python3 -I tools/bench/players/iowa.py                     writes $VASKIKAS_REF/measured/iowa__*.pkl
import os; os.environ.setdefault("OMP_NUM_THREADS", "1"); os.environ.setdefault("OPENBLAS_NUM_THREADS", "1")      # (before numpy: the work is shared out by tracks)
import glob, os, pickle, re, sys
from concurrent.futures import ProcessPoolExecutor
from pathlib import Path
sys.path.insert(0, str(Path(__file__).parent))
import numpy as np, soundfile as sf
import measure
REF = Path(os.environ.get("VASKIKAS_REF", "/home/user/ref"))
CALLED = {"Bbclarinet": "clarinet", "Bbtrumpet": "trumpet", "Frenchhorn": "horn", "altosaxophone": "altosax", "tenortrombone": "trombone", "sopranosaxophone": "sopranosax"}
KEYS = {"C": 0, "Db": 1, "D": 2, "Eb": 3, "E": 4, "F": 5, "Gb": 6, "G": 7, "Ab": 8, "A": 9, "Bb": 10, "B": 11}

def pitch_of(x, sr, lo, hi):
    """The key between lo and hi whose overtones hold the most of the sound."""
    n = min(len(x), int(0.4 * sr)); X = np.abs(np.fft.rfft(x[:n] * np.hanning(n), 4 * n)); per = 4 * n / sr
    best = []
    for p in np.arange(lo - 1, hi + 1.01, 0.1):
        f = 440 * 2 ** ((p - 69) / 12); k = np.arange(1, 13); at = (f * k * per).astype(int); at = at[at < len(X)]; half = ((k[:len(at)] - 0.5) * f * per).astype(int)
        best.append((np.sqrt(X[at]).sum() - 0.9 * np.sqrt(X[half]).sum(), p))
    return max(best)[1]

def one(f):
    name = os.path.basename(f)[:-5].replace("%20", ""); parts = name.split("."); folder = os.path.basename(os.path.dirname(f))
    m = re.fullmatch(r"([A-G]b?)(\d)(?:([A-G]b?)(\d))?", parts[-1])
    if not m: return name, 0, "?"
    lo = KEYS[m[1]] + 12 * int(m[2]) + 12; hi = KEYS[m[3]] + 12 * int(m[4]) + 12 if m[3] else lo
    x, sr = sf.read(f); x = x if x.ndim == 1 else x.mean(1)
    h = int(0.01 * sr); e = 10 * np.log10(np.convolve(x ** 2, np.ones(4 * h) / (4 * h), "same")[::h] + 1e-14)
    on = e > max(np.percentile(e, 98) - 38, np.percentile(e, 3) + 10)
    edge = np.flatnonzero(np.diff(np.r_[0, on.astype(int), 0])).reshape(-1, 2); runs = []
    for a, b in edge:
        if runs and a - runs[-1][1] < 12: runs[-1][1] = b
        else: runs.append([a, b])
    notes = []
    for a, b in runs:
        if b - a < 35: continue
        p = pitch_of(x[int((a + 15) * h):int(b * h)], sr, lo, hi); notes.append((a * h / sr, b * h / sr, float(round(p))))
    want = hi - lo + 1
    if len(notes) == want: notes = [(a, b, float(lo + i)) for i, (a, b, _p) in enumerate(notes)]
    instrument = CALLED.get(folder, folder); loud = [q for q in parts if q in ("pp", "mf", "ff")][0]; piece = loud + (".vib" if "Vib" in parts or "vib" in parts else "")
    t = dict(name=f"iowa/{folder}/{name}", instrument=instrument, player="iowa", piece=piece, file=f, notes=notes)
    pickle.dump(dict(t, measured=measure.analyse(x, sr, notes)), open(REF / "measured" / f"iowa__{folder}__{name}.pkl", "wb"))
    return name, len(notes), want

def load(instrument):
    folder = {v: k for k, v in CALLED.items()}.get(instrument, instrument)
    return [pickle.load(open(f, "rb")) for f in sorted(glob.glob(str(REF / "measured" / f"iowa__{folder}__*.pkl")))]

if __name__ == "__main__":
    files = [f for f in sorted(glob.glob(str(REF / "iowa" / "*" / "*.aiff"))) if "silence" not in f and (not sys.argv[1:] or os.path.basename(os.path.dirname(f)) in sys.argv[1:])]
    with ProcessPoolExecutor(4) as pool:
        for name, got, want in pool.map(one, files):
            if got != want: print(name, "found", got, "of", want)
