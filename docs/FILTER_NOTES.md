# Cutoff on everybody, and the filter types

> **History, 28 and 29 December 2026.** Current. `filterType` was the last parameter then; those of the hits stand behind it now. New kinds in `FilterType` shift old automation: see [choice-lists](playbooks/choice-lists.md).

`Source/DSP/ToneFilter.h`; render test 20, the last part of the MIDI test. (Jousimies has the same knobs, built differently: its `docs/V13_FILTER_NOTES.md`.)

**What was wrong.** Players and organ never got Cutoff, Resonance, Key follow or the filter envelope: only the synth did, and every preset has players in it. The presets were made and approved like that, with cutoffs that nobody heard.

**A figure for each overtone, not a filter.** Players and pipes are drawn overtone by overtone (`DrawnWind`, `PipeOrgan`). So `OvertoneFilter` is no filter that sound runs through: it says how much a filter of that kind would let by of each overtone, and of each band of breath, and the amplitudes go there in a line over the block, as they always do. It has no memory, cannot ring on or click, and costs next to nothing (eight notes of the full brass: 9.9 % of a core before, 10.0 to 11.4 % with it). Every line of `WindBand` and every key of the organ has its own.

**Home.** A low-pass rests while Cutoff stands where the preset has it (`cutoffHomeHz`): no figure is touched, every sample is what it was. Home is not a parameter. It is the property `cutoffHome` of a project and the attribute of the same name of a saved preset; where it is missing (the factory bank, everything from before) it is the Cutoff stored beside it.

- Below home the filter goes from open to 40 Hz at the left end, along the whole way that is left, starting from 4 kHz: most of what is blown lies below 3 kHz. The first half octave of the knob comes in gently, an octave down it is all there.
- At the left end it stands no lower than about 150 Hz. The lowest overtone of low brass is weak; a filter on it alone leaves nothing of a tuba.
- Above home the overtones come up from the second one on, by 12 dB at the right end.
- Envelope, velocity, key follow, pressure and matrix move the filter once it closes. Envelope and velocity close it from where the knob has it and do not open it further. The other types stand where Cutoff says, at once.
- What pressure, Mod X and the matrix do to a player's brightness stays as it was.

**Loudness.** Players get half of what the filter takes (in dB) back, measured on their overtones block by block. The organ gets a rise by where the filter stands, the same for all pipes of a key: measured pipe by pipe it would change the balance of the stops.

**Players beside the synth.** All 111 presets that mix players or organ with the synth were played at eleven settings, layer by layer. The synth's filter takes hardly any loudness, so as Cutoff closed the players fell up to 21 dB further than the synth, and by 6 dB or more in 42 of them (muted trumpets and low brass most). Beside the synth players therefore get back all that the filter takes, up to 12 dB more than the half that players alone get (`WindColor::beside`, from the pad: all of it from a sixth of the synth on). The largest shift with a low-pass is now 10 dB (Muted Night Lead), in all the others 7 or less. Players alone and the organ sound as they did, and at home not a sample is different. Render test 20 e.

**Type** (`filterType`, the last parameter of 0.1.0). Low-pass 24 dB is for the synth the ladder of `LadderFilter.h`, unchanged; its others are the state variable filter `ToneCurve`, and come in after 5 ms of silence. Players and organ cross over within 12 ms. No setting is silent: a band-pass and a high-pass never leave the note altogether (`filterStandsAt`). New kinds only at the end of `FilterType`.

**The presets of players alone** have `filterEnvAmt=0` (`ALONE` in `tools/make_presets.py`). The envelope they had by default was never heard; with it, a trumpet with Cutoff turned down would open late on every note.

**Proof.** `tools/bench/hash_presets.cpp` plays every preset, a chord and its own Forgerun (`phrases`), and prints a sum of all samples. All 355 were the same before and after.
