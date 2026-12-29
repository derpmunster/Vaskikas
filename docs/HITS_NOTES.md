# Cinematic hits, and the full orchestra

`Source/DSP/Hits.h` and `Orchestra.h`; render test 21. The thirteen parameters stand at the end of the list and on the tab Hits of the envelopes.

**One key strikes, One shot, Tail** are those of Jousimies: a chord on a key whose notes follow the key, a note that ends after Attack and Decay, and a hall behind the hit. Where one of the first two is on, players and pipes strike together (`WindParams::strikes`): short rises, 5 ms between them.

**The orchestra** stands behind the players, whoever they are, and is heard with them (so not at the synth's end of the pad).

- Woodwinds: a second `WindBand`, the group Orchestral Woodwinds, an octave over the players, and none of the basses.
- Strings: five players for each of up to 48 notes (three where they double another), from contrabass to violin, with the short strokes of Jousimies (`AcousticStrokes.h`, `AcousticStrokeTrims.h`: a copy, a fix is carried over by hand).
- Timpani on the note of the key, moved into the octave that kettledrums have; a concert bass drum; cymbals from NiilBongo (`Bronze.h`, a copy too): a clash, a ring, and a roll.
- Length goes for strings, drums and cymbals. Lead is a run-up in seconds: cymbals and timpani roll, strings and drums strike at its end. The players do not wait: a preset lets them climb with the mod envelope (`swells_to` in `tools/preset_list.py`). A key that is up before the hit calls it off, unless it is a one shot.
- Weight, Top and Strings left (from the notes of listening round 3: lows hollow and guttural, strings and woodwinds not heard on top, strings to the left). Weight doubles the low notes of a chord an octave down, lifts timpani and bass drum by 3 and 5 dB and takes treble from the low brass. Top puts violins one and two octaves over the upper notes and the woodwinds up there with them. A long, low brass chord alone piles up between 500 Hz and 1 kHz: that is the hollowness, and `wide` in `tools/preset_list.py` is the cure.
- Players, Tremolo and Hit on the beat (from the notes of round 4: an organ in it, more strings and flutes on top, less fuzz, the hit off the drums). A chord whose brass stands still for half a second and then stops is an organ: `gives` in `tools/preset_list.py` lets the players give way after the blow, and Players turns them down against the rest. Short strokes smear their overtones: with Length at 80 % the noise between them is 10 dB lower. Hit on the beat rounds Lead to 1, 2, 4 or 8 beats of the song (`OrchestraParams::leadAt`); whoever blows is held back on the way and takes a breath in the last 90 ms, so that the hit stands 8 dB or more above it. The bench has to be given the tempo of the cue (`BPM`), or the hit lands where it would at 120.
- Held strings (from the notes of round 5: still an organ). There was none: the bows were off the strings after 0.4 s, and from there on the woodwinds stood alone, 30 dB over everything else. Pipes that hold a chord by themselves are an organ, whatever they are made of. `orcHeld` keeps violins and violas on the string to the end of the note (`sings` in `StringDesks::strike`: a slow start, vibrato, and a bow that gives way), one and two octaves up with Top. Measure a hit part by part after its blow, not only at it.
- Cutoff and Type reach all of it, and rest where the preset has them.

**Load,** 48 kHz: one key of a full hit 2 to 10 % of a core, four keys 6 to 28 % (the hits with a lead are the costly ones: up to 43 wind players at once). Six tenths of it are the tones of those players: see "What a player costs" in `WIND_NOTES.md`.

**Beside a recording:** the first chord of Beethoven's Seventh in the PHENICX set (zenodo 840025, a file for every player) has its strength in the same bands within a few dB. The players of that recording begin up to a tenth of a second apart; ours land within a few milliseconds, since a hit has to sit on the beat with a drum.

With all levels at nothing not a sample is different: the 355 presets before the hits have the same sums.
