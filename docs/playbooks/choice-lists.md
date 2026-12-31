# A new entry in a choice list

Read this before you add an instrument, ornament, filter type, chord, LFO target or anything else that a list offers.

**Never insert, reorder or remove.** Saved sounds hold the number of the entry, so an insertion changes what they mean.

**Appending** is safe for saved sounds, but for automation only where the list has spare places. A host stores automation from 0 for the first entry to 1 for the last. In a list of five the fourth is 0.75; in a list of six, 0.75 is the fifth. (Read in JUCE's `AudioParameterChoice` and in `ProcessParam` in `Source/FL/Vaskikas_FL.cpp`; not tried in a host.)

| Has spare places | Places |
| --- | --- |
| Instrument, with the sections (`windWho`) | 96 |
| Second Instrument (`windOther`), Horn (`hybBell`) | 40 |
| Note colors (`WindLane`) | 32 |
| Ornament (`WindFrill`) | 24 |
| Mute (`WindMute`) | 16 |
| Phrase (`bowPhrase`) | 4,096 |

**Every other list is full:** filter type, chord on a key, matrix sources and destinations, LFO shapes and divisions, Tone Envelope, Grains From, gate rates, everything in the effects (types, delay times, routing, delay filter), and in Forgeruns speed, key, scale, automation and its lanes, positions of Flair.

## A full list has to grow

Nothing here translates old automation. Tell the owner what it does to songs that automate that control, offer the parameter below instead, and go on only after a second yes. Or put the new choice in a parameter of its own at the end, off by default ([parameters](parameters.md)).

The patterns of the trance gate look like a list but are none: they only fill the steps, and can be added freely.

## Shown first, stored last

If an entry should stand first in the menu, it still goes last in the list. `Choice` in `Source/Plugin/Widgets.cpp` shows a list in its stored order and has no way yet to take another. It could: each line of the menu carries its number plus one as its id, so an order for the `addItem` calls would change nothing that is stored. Note colors have a menu of their own in `Source/Plugin/InstrumentPanel.cpp`.

Numbers that differ on purpose: in Second Instrument 0 is None and in Horn 0 is As Played, so an instrument stands one place later there than in Instrument.

## What has to grow with the list

- The enum and its array of names. A forgotten name or row still compiles: an array sized by `count` then holds zeros, one without a size is read past its end. Look for every array that goes with the enum (LFO and gate divisions have their lengths in beats beside their names).
- The behavior.
- The clamps in `ParameterReader::read` and `Tests/PresetLoader.h`. Most use `count`. Fixed numbers stand at Grains From, Tone Envelope, and at speed, key, automation and Flair positions of Forgeruns.
- The words for presets: at the top of `tools/make_presets.py` (`WHO`, `OTHER`, `MUTE`, `FRILL`, `LANE`, `SRC`, `DST`), and `CHORD` in `tools/preset_list.py`.
- **Tables in tests.** Render test 21 has `many[]`, the number of notes of each chord, and loops to `HitChord::count`: without a new figure it reads past the end.

**Check:** `hash_presets` prints the same ([measure](measure.md)), render tests and FL host test pass, and the new entry stands last.

## A complete answer or change also covers

- Three kinds of memory: saved sounds (the number), automation (the fraction), and the words in the preset tools.
- What an older version of the plugin does with a sound that holds the new number: say it, it cannot be mended.
- Every array that goes with the enum, both clamps, and the tables in tests.
- Players, organ and synth, if the entry is a filter type or a destination: each has its own code for it.
- The width of the menu in all three looks; the guide's list of entries; release note; counts in `README.md` and the website text if they name the number.
- The owner's yes for a full list, with the songs it touches named.
