# Presets and phrases

Read this before you touch `tools/preset_list.py`, `tools/bowshots_parts.py` or anything in `Presets/`.

## What a released preset is

Its name is in users' favorites (`Factory/<name>` in `Favourites.txt`), its number is a program in the host (`getNumPrograms`), and its sound is in people's songs. So name, order and sound stay. The 25 presets in `KEY` in `tools/make_presets.py` were approved by the owner's ear one by one: "Nothing may change them".

## Add a preset

1. Append its line at the **end of `tools/preset_list.py`**, in a group of its own (`add (...)`) if need be. The docstring of `make_presets.py` says "at the end of their group". That is from before the release: today it would shift the number of every preset behind it, and `--last` would level the wrong ones.
2. Start from the helper that fits (`solo`, `group`, `ALONE`, `BOTH`, `hit`, `orchestra`), and write only what differs. For players alone keep `granMix=0`: grains are on by default and put a murky octave under a soloist.
3. Level it: `python3 tools/make_presets.py --last N`, where N is how many are new. Needs g++, writes helpers to `/tmp`. It changes only the levels of the last N; `--only "One; Another"` narrows it further. `--keep` writes the bank with the levels as they are.
4. **Never run it without `--last N` or `--keep`:** that levels all presets again, and may move released ones. `--only` by itself does nothing but that: it narrows `--last`, and without it the whole bank is leveled. The script's own help does not say so.
5. Test: render test 16 plays every preset, 21 the hits.
6. Update the counts in `README.md`, `docs/website/page-text.md`, the release notes and the guide.
7. The owner listens. Expect rounds.

**Check:** `python3 tools/make_presets.py --keep` ends with the new count for each category and takes a second. `git diff Presets/Factory.jbank` shows additions only. `hash_presets` is unchanged for all older ones ([measure](measure.md)).

What `make_presets.py` does on its own: `carried` changes most presets with players (dynamics, ring, note ends of basses), so a new one may not sound as its line reads; `phrases` gives a preset the phrase that names it; `checked` stops at an unknown id or a value out of range.

### What render test 21 checks about the bank

Only this: the bank has at least 401 presets, exactly 46 (`kHits`) have the category Cinematic Hits, and none of those stands before place 355 (`kBefore`).

- **A new hit:** raise `kHits` and the number in the message. `kBefore` stays.
- **A preset of any other category at the end:** no change to the test.
- It does **not** notice older presets that are renamed, moved among each other or changed. Only `git diff` and `hash_presets` do.

Beyond that it plays every hit: one hard key must be in level and nearly free of the limiter, and every one must end by itself. A hit is leveled by the tallest of thirty strikes, since no two are alike.

## Change a released preset

Only if the owner asks for that preset. Change its line, then `--keep`. If its level has to follow: `--last 401 --only "Its Name"` (the first number is the size of the bank) levels it alone, by the plain target, without the extra room some presets have in `ORGAN` and `ROOM`. Say in the release notes that it sounds different.

## Add a phrase (Forgeruns)

1. Append it at the **end of `PHRASES`** in `tools/bowshots_parts.py`: a phrase is stored by its number. The notation is explained at the top of that file.
2. `python3 tools/make_bowshots.py`, then `python3 tools/make_presets.py --keep`. Each takes about a second.
3. The second step ties the phrase to the presets it names in `sound` and `also`: it is what they play when Forgeruns is switched on. Where two phrases name one preset, the earlier in `PHRASES` wins, so appending cannot take a released preset's phrase away (read in `phrases`). The 46 hits have no phrase; naming one of them adds settings to a released preset, so ask first.
4. **Never replace, reorder or rewrite a released phrase.** Its notes are the sound of a song that uses it, and of the Forges, which have theirs switched on. The history shows phrases replaced in place (`5fdb53f`): that was before the first release.
5. Limits: 512 notes in one pass (`kBowMost`), 4,096 phrases (`kBowPhraseSlots`).

**Check:** render tests 12, 12b and 12c pass, and `git diff Source/DSP/BowshotsLibraryData.h` shows additions at the end only. `hash_presets ... phrases` plays every preset with its phrase.
