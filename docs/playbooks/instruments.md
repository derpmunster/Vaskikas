# Instruments, sections, mutes and ornaments

Read this to add somebody who plays, or a way of playing. The steps are **inferred from the code**: nobody has added an instrument since the first release. The lists have spare places, so appending does not move automation ([choice-lists](choice-lists.md)).

## An instrument

There is room for **five more** (places 19 to 23). The second instrument uses the same places, and its synth waves begin at 24 (`kMachineFirst`). Sections begin at 40.

1. `Source/DSP/WindInstruments.h`: at the end of `WindId`, before `kWindInstruments`, and as the last row of the table in `windInstruments`. The order of the two must agree.
2. Its tone. Either a measured one (`Source/DSP/WindTones.h` and `WindFits.h`, written by `tools/bench/players/tones.py` and `fit.py` from recordings that are not in the repository), or that of a relative moved by some keys, as Piccolo and Tenor Sax have it. `lower` is how many keys further down the relative's table is read. **Above 0: smaller and higher than the relative** (Piccolo is a flute with 12). **Below 0: larger** (Tenor Sax is an alto with -5). The comment beside the field can be read the other way.
3. What loud players add (`blare`, given by id under the table), if there are figures for it: not every instrument has them. If it rings or stands uneven like a large instrument, see `color.rugged` in `Source/DSP/WindBand.h`.
4. `WHO` in `tools/make_presets.py`, and `RING` if it rings.
5. If recordings were measured: credits in `LICENSE.txt`. Never the recordings.
6. The texts that count instruments: `README.md`, the first lines of `docs/RELEASE_NOTES.md`, `docs/website/page-text.md` (twice; with the release), the guide, `docs/ARCHITECTURE.md`. Sections are counted beside them.

Parameter lists, menus and render tests 9, 9b, 10b and 10d (as a horn) take it up by themselves.

**As Second Instrument** it gives only its tone table and `lower`: the overtones that Tone Morph goes over to. Range, breath, starts, vibrato, `blare` and habits stay those of the first instrument (`color` in `Source/DSP/WindBand.h`).

**Check:** render tests 9 (every key at three loudnesses and three sample rates: it speaks, in time, gets at least 15 dB louder over 24 dB of breath, and no neighbor is more than 5 dB off), 9b (in tune within 9 cents), 10b (one chord of five notes, C3 to G4, at velocity 0.75: its level lies between 6 dB under and 5 dB over that of the plain synth; it does not compare instruments with each other, nor soft with loud); `hash_presets` unchanged; then the owner's ears. Measured figures alone have misled before ([WIND_NOTES](../WIND_NOTES.md)).

## A section

Append to `windGroups` in `Source/DSP/WindBand.h` and raise `kWindGroups`. A group has at most six rows. There is room up to place 58; 59 is the hidden High Brass, 60 the organ. Do not change a group that exists: 152 presets play one, nine of the 25 key presets among them ([D5, D7](../DECISIONS.md)), and Orchestral Woodwinds stands behind the orchestra hits. That is why Marching Brass is a group of its own beside Full Brass. Add it to `WHO`. Render test 10 plays every group on every third key: somebody blows, and stops. 10b takes the level of one chord.

Low players in unison sound hollow. Put one tuba in front (`front`).

## A mute

End of `WindMute` and of `kWindMuteNames`, a row in `windMuteCurve`, a figure in `windMuteGives`, all in `Source/DSP/WindInstruments.h`; `MUTE` in `tools/make_presets.py`. Both tables are sized by `count`: a missing row compiles, and is a mute that does nothing. Mutes are for brass only. If it opens and closes, look for where plunger and harmon are asked for by name (`WindBand.h`, `VaskikasEngine.h`, `InstrumentPanel.cpp`).

## An ornament or a note color

`WindFrill` is what every note gets, `WindLane` what one color does; both are in `Source/DSP/WindBand.h`, each with its names array. Append to the end, add the case where the others are (`give` in the function that builds the stroke), and for a color that is an ornament map it there. A new color that is **not** an ornament has a catch: the code takes every color from Scoop on for an ornament (`lane >= WindLane::scoop`), so one appended after Growl needs that test changed. An order that reads better in the menu is no reason to insert: sounds store the place. `FRILL` and `LANE` are the words for presets.

**Check:** render tests 10 and 10b, `hash_presets` unchanged.

## A complete answer or change also covers

- **Tone made another way** (a blown tube, for one): only beside the drawn one ([D3](../DECISIONS.md)). Cutoff, mutes, Tone Morph and hybrids work on overtones.
- Cutoff and its types, mutes if it is brass, the horn of the hybrids, note colors and ornaments, phrases in parts: does the new one answer to each?
- Presets for it at the end of the bank, leveled alone; the bank's counts ([presets](presets.md)).
- Load: a section costs a player for each desk, and a hit more.
- The names in both menus, guide, release note, website text with the release, `LICENSE.txt` for recordings.
- Comparison with recordings ([recorded-players](recorded-players.md)), then the owner's ears: soft, loud, low, high, slurred, in a chord.
- Older versions of the plugin show "-" for the place.
