# The recorded players: ChoraleBricks (zenodo 20849469) and URMP (zenodo 5034983), one entry for every track.
# They live outside of the repository, in the folder that VASKIKAS_REF names. Nothing of them is kept here.
#   python3 -I tools/bench/players/recordings.py           measures all of them (a few minutes) into $VASKIKAS_REF/measured/
import os; os.environ.setdefault("OMP_NUM_THREADS", "1"); os.environ.setdefault("OPENBLAS_NUM_THREADS", "1")      # (before numpy: the work is shared out by tracks)
import csv, glob, os, pickle, sys
from concurrent.futures import ProcessPoolExecutor
from pathlib import Path
sys.path.insert(0, str(Path(__file__).parent))
import numpy as np, soundfile as sf
import measure

REF = Path(os.environ.get("VASKIKAS_REF", "/home/user/ref"))
CB = {"Alto Saxophone": "altosax", "Baritone Saxophone": "barisax", "Clarinet": "clarinet", "Bass Clarinet": "bassclarinet", "Oboe": "oboe", "English horn": "englishhorn", "Flute": "flute",
      "Trumpet": "trumpet", "Flugelhorn": "flugelhorn", "French horn": "horn", "Trombone": "trombone", "Baritone": "baritone", "Tuba": "tuba"}
URMP = {"fl": "flute", "ob": "oboe", "cl": "clarinet", "sax": "sax", "bn": "bassoon", "tpt": "trumpet", "hn": "horn", "tbn": "trombone", "tba": "tuba"}

def tracks():
    """Every track: name, instrument, player, piece, sound file, notes as (start, end, pitch)."""
    out = []; root = REF / "cb" / "01_AudioAndAnnotations"
    for r in csv.DictReader(open(root / "metadata_tracks.csv"), delimiter=";"):
        song = root / r["song_id"]; stem = r["path_audio"][:-4]
        notes = [(float(n["start_sec"]), float(n["end_sec"]), float(n["pitch"])) for n in csv.DictReader(open(song / "alignments" / f"{stem}.csv"), delimiter=";") if n["start_sec"] and n["end_sec"]]
        player = "cb" + r["performer"].split("_")[1].zfill(2)
        out.append(dict(name=f"{r['song_id']}/{stem}", instrument=CB[r["instrument"]], player=player, piece=r["song_id"], file=str(song / "tracks" / r["path_audio"]), notes=notes))
    for f in sorted(glob.glob(str(REF / "urmp" / "Dataset" / "*" / "AuSep_*.wav"))):
        part = os.path.basename(f).split("_"); code = part[2]
        if code not in URMP or not os.path.exists(f.replace("AuSep", "Notes").replace(".wav", ".txt")): continue
        rows = [l.split() for l in open(f.replace("AuSep", "Notes").replace(".wav", ".txt")) if l.strip()]
        notes = [(float(a), float(a) + float(d), float(round(69 + 12 * np.log2(float(h) / 440)))) for a, h, d in rows]
        piece = os.path.basename(os.path.dirname(f))
        out.append(dict(name=f"{piece}/{part[1]}_{code}", instrument=URMP[code], player="urmp", piece=piece, file=f, notes=notes))
    return out

def one(track):
    where = REF / "measured" / (track["name"].replace("/", "__") + ".pkl")
    if where.exists(): return track["name"], len(track["notes"]), 0
    x, sr = sf.read(track["file"])
    notes = [n for n in track["notes"] if n[1] - n[0] > 0.04]
    done = measure.analyse(x, sr, notes)
    pickle.dump(dict(track, measured=done), open(where, "wb"))
    return track["name"], len(done), len(x) / sr

def load(instrument, player=None):
    out = []
    for t in tracks():
        if t["instrument"] != instrument or player not in (None, t["player"]): continue
        f = REF / "measured" / (t["name"].replace("/", "__") + ".pkl")
        if f.exists(): out.append(pickle.load(open(f, "rb")))
    return out

if __name__ == "__main__":
    (REF / "measured").mkdir(exist_ok=True)
    todo = [t for t in tracks() if not sys.argv[1:] or t["instrument"] in sys.argv[1:]]
    with ProcessPoolExecutor(4) as pool:
        total = sum(n for _, n, _ in pool.map(one, todo))
    print(len(todo), "tracks,", total, "notes")
