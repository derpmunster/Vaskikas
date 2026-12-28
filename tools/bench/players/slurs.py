# Our slurs against the recorded ones: plays phrases that go on under one breath and measures the joins as habits.py does.
#   python3 -I tools/bench/players/slurs.py [instrument ..]
import os; os.environ.setdefault("OMP_NUM_THREADS", "1")
import subprocess, sys, tempfile
from concurrent.futures import ProcessPoolExecutor
from pathlib import Path
sys.path.insert(0, str(Path(__file__).parent))
import numpy as np, soundfile as sf
import against, habits, measure, recordings, tones

def told(notes_list):
    j = [habits.joins(n)[0] for n in notes_list]; j = [x for x in j if len(x)]
    if not j: return "none"
    j = np.concatenate(j); return " | ".join(f"{tag} {len(w)}: dip {np.median(w[:,1]):.1f} (10 to 90 %: {np.percentile(w[:,1],10):.1f} to {np.percentile(w[:,1],90):.1f}), treble {np.median(w[:,2]):.1f}, {np.median(w[:,3]):.0f} ms, pitch {np.median(w[:,4]):+.0f} (spread {np.percentile(w[:,4],80)-np.percentile(w[:,4],20):.0f})" for tag, w in (("steps", j[j[:,0] <= 2]), ("leaps", j[j[:,0] > 2])) if len(w) > 3)

def one(name):
    player = "urmp" if name in ("flute", "bassoon", "clarinet", "trumpet", "tuba") else tones.MAIN[name]; tracks = recordings.load(name, player)[:6]; ours = []
    for i, t in enumerate(tracks):
        m = t["measured"][:120]; notes = [(a["start"], b["start"] if b is not None and b["start"] - a["end"] < 0.12 else a["end"], a["pitch"]) for a, b in zip(m, m[1:] + [None])]
        with tempfile.TemporaryDirectory() as d:
            subprocess.run([against.BLOW, name, "slur", d + "/o.wav", str(i + 3)], input="\n".join(f"{a:.4f} {b:.4f} {p} 0" for a, b, p in notes), text=True, check=True)
            x, sr = sf.read(d + "/o.wav")
        ours.append(measure.analyse(x, sr, notes))
    return f"{name:12s} players {told([t['measured'] for t in recordings.load(name, player)])}\n{'':12s} ours    {told(ours)}"

if __name__ == "__main__":
    with ProcessPoolExecutor(4) as pool:
        for line in pool.map(one, sys.argv[1:] or habits.ALL): print(line)
