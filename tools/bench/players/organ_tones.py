# From the measured organ pipes (organ_measure.py) to Source/DSP/OrganTones.h: the overtones of a rank along the pitch, smoothed over neighbouring pipes,
# because one microphone in a church hears every overtone of every pipe differently. Written by this script, never by hand.
#   python3 -I tools/bench/players/organ_tones.py
import json, os, numpy as np
from pathlib import Path
R = json.load(open(os.environ.get("VASKIKAS_REF", "/home/user/ref") + "/organ/measured.json"))
RANKS = [("bourdon", "Burdon8", 0), ("flute", "Flute4", 12), ("gedackt", "silb_ged8", 0), ("gamba", "Gambe8", 0), ("salicional", "Salicional8", 0), ("montre", "Montre8", 0),
         ("prestant", "Prestant4", 12), ("octave", "silb_oct2", 24), ("trumpet", "Trompette8", 0)]
ROWS, OVER = range(24, 121, 12), 24
out = ["// The overtones of organ pipes, in dB against the whole tone: a row an octave of sounding pitch from key 24 on, 24 overtones a row.",
       "// Measured on two recorded organs (docs/WIND_NOTES.md); written by tools/bench/players/organ_tones.py.", "#pragma once", "#include <cstdint>", "",
       "namespace vaskikas::dsp::organtone", "{", f"inline constexpr int kRows = {len(ROWS)}, kOvertones = {OVER}, kLowest = 24;"]
for name, key, up in RANKS:
    P = []
    for k, q in R[key].items():
        if not k.isdigit(): continue
        h = np.array(q["h"]); f0 = q["f0"]; s = 69 + 12 * np.log2(f0 / 440)
        if abs(s - (int(k) + up)) > 2 or max(q["h"]) < -75: continue
        h = h - 10 * np.log10((10 ** (h / 10)).sum()); P.append((s, np.where(np.arange(1, 25) * f0 < 17000, h, np.nan)))
    S = np.array([p[0] for p in P]); H = np.array([p[1] for p in P]); rows = []
    for r in ROWS:
        at = np.clip(r, S.min(), S.max()); w = np.exp(-0.5 * ((S - at) / 6.0) ** 2)[:, None] * np.isfinite(H)
        with np.errstate(all="ignore"): m = (np.nan_to_num(H) * w).sum(0) / w.sum(0)
        m = np.where(w.sum(0) < 1e-3, -90, m); m = m - 10 * np.log10((10 ** (m / 10)).sum()); rows.append(np.clip(np.round(m), -90, 0).astype(int))
    out.append(f"inline constexpr std::int8_t {name}[kRows * kOvertones] {{" + ",\n    ".join([""] + [", ".join(map(str, r)) for r in rows])[1:] + " };")
    print(name, len(P)); [print("  ", r, *q[:14]) for r, q in zip(ROWS, rows)]
out += ["} // namespace vaskikas::dsp::organtone", ""]
(Path(__file__).parents[3] / "Source/DSP/OrganTones.h").write_text("\n".join(out))
