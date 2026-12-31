# Compare the players with recorded ones

Read this to judge an instrument against recordings, set its tone or habits again, or try another way of making a tone. The tools are in `tools/bench/players/`; what came out of them is in [WIND_NOTES](../WIND_NOTES.md). Written from the code and the notes: **the recordings are not here, so the runs with them were not repeated.**

## What you need

- **Python packages:** `numpy`, `soundfile`, `scikit-learn` (for `tell.py` and what calls `judge`). `scipy` only for `round3b.py`.
- **Recordings,** outside the repository, never committed. `VASKIKAS_REF` names their folder:

| Folder in it | What | Read by |
| --- | --- | --- |
| `cb/01_AudioAndAnnotations/` | ChoraleBricks (Zenodo 20849469) | `recordings.py` |
| `urmp/Dataset/` | URMP (Zenodo 5034983) | `recordings.py` |
| `iowa/<instrument>/*.aiff` | University of Iowa, single notes | `iowa.py` |
| `organ/`, `organ/silb/` | Two recorded organs (Zenodo 22707773, 22151507) | `organ_measure.py` |
| `measured/` | Written by `recordings.py` and `iowa.py` | all others but the two for the organ, which keep a file of their own in `organ/` |

In the repository are only the figures: `fits.json`, `WindTones.h`, `WindFits.h`, `OrganTones.h`. Not there: `round1.py`, `round2.py` (so `round3.py` and `round3b.py` do not run) and `strange.py`.

## Order

```sh
export VASKIKAS_REF=/path/to/recordings
python3 -I tools/bench/players/recordings.py          # measures both sets; makes measured/, so it goes first
python3 -I tools/bench/players/iowa.py                # and the single notes
python3 -I tools/bench/players/tell.py                # the yardstick: recorded players against each other
mkdir -p build && g++ -std=c++20 -O2 -I. tools/bench/players/blow.cpp -o build/blow
python3 -I tools/bench/players/against.py clarinet drawn --aside         # ours against the recorded one
```

`against.py`: `--aside` uses only the pieces no value was chosen on, `--other` adds a second player, `-v` shows every figure, `--name=value` tries one. `habits.py` and `slurs.py` measure vibrato, joins and ends.

**These write into the sources, and change released sound:** `tones.py` (all of `WindTones.h`, for every instrument; one without recordings is left out, and the code no longer builds), `fit.py <instrument> drawn` (`fits.json`), `fit.py --write` (`WindFits.h`), `organ_tones.py` (`OrganTones.h`, after `organ_measure.py`). Run them in a copy, and take over only the rows of a **new** instrument. Released instruments keep theirs. Build `blow` again after each.

## Goals

- **apart under 0.6, tone under 4 dB** against a player, on the pieces set aside. Two recorded players of one instrument: apart 0.56 to 1.25, tone 3.3 to 7.7 dB.
- *motion* and *forest* (can a program tell them apart) say little for winds: two real players are told apart 86 to 100 % of the time.
- Figures have misled: the owner's ears decide.

## Another way of making the tone

`blow` knows two methods: `slur`, and everything else is played as `drawn`, **also a word it does not know, without an error**. A new method has to be added there first, or you compare the drawn tone with itself.

The blown tubes play in commit `4b8458f`, the last that has them (tried: `tube` and `drawn` differ there for clarinet, trumpet, flute and horn). Take it as a separate worktree. What a new way would have to answer: [D3](../DECISIONS.md).

## A complete answer or change also covers

- Which player, which pieces, set aside or not; a second player; figures before and after.
- Soft, loud, low and short notes: the averages hide them.
- Load of a player and of a section, beside the drawn one.
- Released instruments unchanged (`hash_presets`), key presets named if not; credits in `LICENSE.txt`; the owner's ears.
