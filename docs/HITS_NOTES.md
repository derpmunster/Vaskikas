# Cinematic hits, and the full orchestra

`Source/DSP/Hits.h` and `Orchestra.h`; render test 21. The ten parameters stand at the end of the list and on the tab Hits of the envelopes.

**One key strikes, One shot, Tail** are those of Jousimies: a chord on a key whose notes follow the key, a note that ends after Attack and Decay, and a hall behind the hit. Where one of the first two is on, players and pipes strike together (`WindParams::strikes`): short rises, 5 ms between them.

**The orchestra** stands behind the players, whoever they are, and is heard with them (so not at the synth's end of the pad).

- Woodwinds: a second `WindBand`, the group Orchestral Woodwinds, an octave over the players, and none of the basses.
- Strings: five players for each of up to sixteen notes, from contrabass to violin, with the short strokes of Jousimies (`AcousticStrokes.h`, `AcousticStrokeTrims.h`: a copy, a fix is carried over by hand).
- Timpani on the note of the key, moved into the octave that kettledrums have; a concert bass drum; cymbals from NiilBongo (`Bronze.h`, a copy too): a clash, a ring, and a roll.
- Length goes for strings, drums and cymbals. Lead is a run-up in seconds: cymbals and timpani roll, strings and drums strike at its end. The players do not wait: a preset lets them climb with the mod envelope (`swells_to` in `tools/preset_list.py`). A key that is up before the hit calls it off, unless it is a one shot.
- Cutoff and Type reach all of it, and rest where the preset has them.

**Load,** 48 kHz: one key of a full hit 3 to 8 % of a core, four keys 7 to 29 %.

**Beside a recording:** the first chord of Beethoven's Seventh in the PHENICX set (zenodo 840025, a file for every player) has its strength in the same bands within a few dB. The players of that recording begin up to a tenth of a second apart; ours land within a few milliseconds, since a hit has to sit on the beat with a drum.

With all seven levels at nothing not a sample is different: the 355 presets before the hits have the same sums.
