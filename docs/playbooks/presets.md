# Presets and phrases

Read this before you touch `tools/preset_list.py`, `tools/bowshots_parts.py` or anything in `Presets/`.

## What a released preset is

Its name is in users' favorites (`Factory/<name>` in `Favourites.txt`), its number is a program in the host (`getNumPrograms`), and its sound is in people's songs. So name, order and sound stay. The 25 presets in `KEY` in `tools/make_presets.py` were approved by the owner's ear one by one: "Nothing may change them".

## Add a preset

1. Append its line at the **end of `tools/preset_list.py`**, in a group of its own (`add (...)`) if need be. The script's docstring says "at the end of their group", which dates from before the release: it would shift the number of every preset behind it, and `--last` would level the wrong ones.
2. Start from a helper of `tools/make_presets.py` or `tools/preset_list.py`, and write only what differs: `solo` and `group` for players alone, `both` with the synth, `pad`, `lead`, `key`, `bass`, `organ`. For hits: `hit` (strikes and ends by itself), `goes_on` (lasts as long as the key), `orchestra`, `wide` (Weight, Top and Strings left), `gives` (players give way after the blow). For players alone keep `granMix=0`: grains are on by default and put a murky octave under a soloist.
3. Level it: `python3 tools/make_presets.py --last N`, where N is how many are new. Needs g++, writes helpers to `/tmp`. It changes only the levels of the last N; `--only "One; Another"` narrows it further. `--keep` writes the bank with the levels as they are.
4. **Never run it without `--last N` or `--keep`:** that levels all presets again, and may move released ones. That includes `--only` alone, which the script's help does not say.
5. Test: render test 16 plays every preset, 21 the hits.
6. Update the count in `README.md` and write the release note. **Not yet in `docs/website/page-text.md`:** the site takes it from `main` within a day, and the preset is not out. It changes with the release ([release](release.md)), as does the guide.
7. The owner listens. Expect rounds.

**Check:** `python3 tools/make_presets.py --keep` ends with the new count for each category and takes a second. `git diff Presets/Factory.jbank` shows additions only. `hash_presets` is unchanged for all older ones ([measure](measure.md)).

What `make_presets.py` does on its own: `carried` changes most presets with players (dynamics, ring, note ends of basses), so a new one may not sound as its line reads; `phrases` gives a preset the phrase that names it; `checked` stops at an unknown id, and at a value out of range for effects and for most knobs. It does **not** check, outside the effects, switches, lists and whole numbers, nor envelope curves, LFO rates, matrix amounts, organ stops or gate steps: look at those yourself.

### What render test 21 checks about the bank

Only this: the bank has at least 401 presets, exactly 46 (`kHits`) have the category Cinematic Hits, and none of those stands before place 355 (`kBefore`).

- **A new hit:** raise `kHits` and the number in the message. `kBefore` stays.
- **A preset of any other category at the end:** no change to the test.
- It does **not** notice older presets that are renamed, moved among each other or changed. Only `git diff` and `hash_presets` do.

It also plays every hit: one hard key must be in level and nearly free of the limiter, and each must come to its end.

## Change a released preset

Only if the owner asks for that preset. Change its line, then `--keep`. If its level has to follow: `--last 401 --only "Its Name"` (the first number is the size of the bank) levels it alone, by the plain target, without the extra room some presets have in `ORGAN` and `ROOM`. Say in the release notes that it sounds different.

## A sound that comes from outside

A `.preset` file is one `VaskikasPreset` element with a `Param id= value=` for each parameter, in real units (`createPresetXml` in `Source/Plugin/PresetManager.cpp`); a bank is a `VaskikasBank` of them. What the plugin does with a flawed one (`loadPresetFromXml`): an unknown id is ignored; a missing parameter gets its default; so does "nan" or "inf"; another word counts as 0; a value out of range goes to the nearest end.

`fxOrder` and `cutoffHome` are attributes of the preset, not parameters. `tools/make_presets.py` writes neither, so it cannot yet make a factory preset with an effect order of its own. The loader of the tests stops at a word that is no number, and clamps few values.

## Add a phrase (Forgeruns)

1. Append it at the **end of `PHRASES`** in `tools/bowshots_parts.py`: a phrase is stored by its number. The notation is explained at the top of that file.
2. `python3 tools/make_bowshots.py`, then `python3 tools/make_presets.py --keep`. Each takes about a second.
3. The second step ties the phrase to the presets it names in `sound` and `also`: it is what they play when Forgeruns is switched on. Where two phrases name one preset, the earlier in `PHRASES` wins, so appending cannot take a released preset's phrase away (read in `phrases`). The 46 hits have none; naming one adds settings to a released preset, so ask first.
4. **Never replace, reorder or rewrite a released phrase.** Its notes are the sound of a song that uses it, and of the Forges, which have theirs switched on. Phrases replaced in place in the history (`5fdb53f`) date from before the release. Nothing can hide a released phrase or preset either.
5. To give a released preset a newer phrase, on the owner's word: take its name out of the older entry's `also`. The older phrase stays as it is, and only that preset's `bowPhrase` changes (tried).
6. Limits: fewer than 512 notes in one pass (`kBowMost`), 4,096 phrases (`kBowPhraseSlots`).

**Check:** render tests 12, 12b and 12c pass. `git diff Source/DSP/BowshotsLibraryData.h` shows new lines at the end of its tables (notes, touches, phrases) and one changed line, the count in its header (tried). `hash_presets ... phrases` plays every preset with its phrase.
