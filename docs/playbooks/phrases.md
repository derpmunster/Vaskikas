# Phrases (Forgeruns), and what plays by itself

Read this before you touch `tools/bowshots_parts.py`, or to answer what a preset plays on its own. In code phrases are called Bowshots, `bow*`.

## What plays by itself

Three things make a held key move; hits only strike. The Browser marks them with pictures, read from a preset's settings by `playsOf` in `Source/Plugin/PresetManager.cpp`:

- **A phrase** (`bowOn`): 15 factory presets, the Forges, have it on. All others but the hits have a phrase chosen and switched off.
- **The trance gate** (`gateOn`): 10 presets. Steps of the sound that is held, no notes.
- **A filter pattern:** an LFO in time with the song, one beat or shorter, of any shape but Sine, that moves the cutoff by 0.2 or more. No factory preset. With both, the picture shows the phrase before the gate, the gate before the filter.

Counts are of 0.2.1. Phrase and gate follow the host's tempo and place in the song (120 where the host gives none). Rules of the pictures: [BROWSER_NOTES](../BROWSER_NOTES.md).

## Add a phrase

1. Append it at the **end of `PHRASES`** in `tools/bowshots_parts.py`: a phrase is stored by its number. The notation is explained at the top of that file.
2. `python3 tools/make_bowshots.py`, then `python3 tools/make_presets.py --keep`. Each takes about a second.
3. The second step ties the phrase to the presets it names in `sound` and `also`: it is what they play when Forgeruns is switched on. Where two phrases name one preset, the earlier in `PHRASES` wins, so appending cannot take a released preset's phrase away (read in `phrases`). The 46 hits have none; naming one adds settings to a released preset, so ask first.
4. **Never replace, reorder or rewrite a released phrase.** Its notes are the sound of a song that uses it, and of the Forges, which have theirs switched on. Phrases replaced in place in the history (`5fdb53f`) date from before the release. Nothing can hide a released phrase or preset either.
5. To give a released preset a newer phrase, on the owner's word: take its name out of the older entry's `also`. The older phrase stays as it is, and only that preset's `bowPhrase` changes (tried).
6. Limits: fewer than 512 notes in one pass (`kBowMost`), 4,096 phrases (`kBowPhraseSlots`).

**Check:** render tests 12, 12b and 12c pass. `git diff Source/DSP/BowshotsLibraryData.h` shows new lines at the end of its tables (notes, touches, phrases) and one changed line, the count in its header (tried). `hash_presets ... phrases` plays every preset with its phrase.

## Fast lines and low players

A low instrument needs time to speak, and at 174 BPM a sixteenth lasts 86 ms. Measured on 2026-12-31 with `bench`, one note at velocity 0.8, effects off, until the level is within 6 dB of its highest:

| | color 1 (reads by itself) | color 4, staccato | color 5, accented |
| --- | --- | --- | --- |
| Marching Tuba, C2 | 47 ms | 33 | 30 |
| Bass Trombone, C2 | 77 ms | 31 | 20 |
| Concert Trumpet, C5 | 26 ms | 20 | 20 |

So a line that drags is mended in this order:

1. **Color:** 5 on the notes that carry the beat: an accented tuba does not wait to fill (`WindStroke::fills`). 4 for short ones.
2. **`tight={color: seconds}`** in `played`: that color is blown so much earlier, the notes vary by a millisecond or two only, and notes of up to half a beat end 12 ms before the next begins, so that a run stays clear. Released phrases use 0.014 to 0.03. A note at the very start cannot begin earlier than the phrase.
3. **The preset,** if it is new: `windEnds` low or `windEndsThin=1`, little room, `windStage` low, `synSection=0` under a low player. `QUICK` in `tools/make_presets.py` keeps a bass from ringing into the next note.

All this is for **new** phrases and presets: a released one stays as it is, and gets a new one beside it. Measure starts as in [measure](measure.md#listen-to-or-measure-one-sound); the owner's ears decide.

## A complete answer or change also covers

- Songs that use the phrase by number, the Forges, and the text "1,308 phrases, 108 in parts": `README.md`, and with the release guide, website text and release notes.
- To piano roll and drag as MIDI: the new notes there too, with volumes ([T6](../TRAPS.md)).
- Speed, key, scale, swing and Flair on the new phrase; notes beyond the instrument's range; Stop in the middle ([T7](../TRAPS.md)).
- How it sounds with the preset it names, and the limiter: phrases reach the loudest a player can.
- The owner's ears.
