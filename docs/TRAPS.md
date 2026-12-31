# Traps

What went wrong before, or would, how it shows, and what to do instead. Search it for your symptom. Playbooks point here where a trap concerns them.

## Saved songs

**T1. An effect parameter was appended, and the automation of other controls moves.** The loop over the later `FxParam` entries stands before the envelope curves in the host's list, so 50 parameters shift by one. The comments in `Source/DSP/FxParams.h` promise the opposite. Do it as in [parameters](playbooks/effects.md#add-an-effect-parameter). Shown by: FL host test, "keeps its place among the parameters". Found by reading, before it was released.

**T2. A choice was appended to a full list, and old automation picks another one.** Hosts store automation as a fraction of the list's length. See [the lists that have room](playbooks/choice-lists.md). The comment "New ones only at the end" in `Source/DSP/Hits.h` is right for saved sounds and says nothing of automation. No test.

**T3. In Logic or GarageBand, automation is on another parameter after an update.** JUCE sorts the Audio Unit's list by version hint, then by a hash of the id. All parameters have hint 1, those added in 0.2.0 too, so their order changed between 0.1.0 and 0.2.0. Do not raise the hints of released ones: it would move them again. Give new ones a higher hint. Verified in JUCE's source, not in a host. No test.

**T4. All presets have moved a little in level.** `tools/make_presets.py` ran without `--last N` or `--keep`. `--only` alone counts as neither: it levels everything too. Take back `Presets/Factory.jbank` and `tools/preset_trims.json`.

**T24. After an effect was added, songs have lost their own order of the effects.** The saved order has a digit for each effect; an old one looks damaged and gives way to the default. See [effects](playbooks/effects.md#add-a-whole-effect), step 3.

**T5. A new parameter works in the plugin but not in render tests, bench or preset leveling.** It is missing in `Tests/PresetLoader.h:parametersFromValues`. Nothing reports it.

## FL Studio

**T6. Notes from To piano roll are silent.** The SDK's C++ header calls a note's volume an int, but FL reads a float from 0 to 1 (as the Delphi header has it). Copy the float's bits with `memcpy`, as `toPianoRoll` does. Mended in `ee450e6`, released in 0.2.1; 0.1.0 and 0.2.0 have the fault. Guard: FL host test 7b2. If an SDK field behaves oddly, compare with the Delphi header.

**T7. A phrase plays on after Stop.** `reset()` silences voices only, and the phrase returns with its next note. Call `stopBowshotsWithSong()` first (`bd6c5de`, `b80e9f3`). Guard: FL host test 5.

**T8. After a change to the wrapper FL could freeze, or a note hang.** (From the design, not from an accident.) FL calls back into the plugin from `Voice_Kill`. Make FL's calls outside the plugin's own lock, as `Gen_Render` does. A slot that FL never frees is taken back after two seconds; the host test tries that on purpose (5b), and fails if it is needed anywhere else.

## Tools and tests

**T9. `tools/port_fx.py` stops with an AssertionError.** TapparSAW's `engine/Effects.h` has moved on. With its tag `v1.11.0` the result is exactly today's `FxSuite.h`; with `v1.12.0` it differs, and by `v1.18.0` it stops. Carry a fix over by hand into the script's replacements, and compare all presets. To take over a newer version of an effect: [effects](playbooks/effects.md#take-over-a-newer-version-of-a-copied-effect).

**T10. A hit looks cheap in the load figures.** `bench cpu` averages ten seconds: use `blow`. And `blow` stops after two: a hit with a Lead needs `SECS=5` ([load](playbooks/load.md)).

**T25. Every hash differs, or render test 6b fails, and no sound was touched.** Another compiler, machine or flag: relaxed floating point does both ([D22](DECISIONS.md)).

**T26. A renamed preset is too loud, or `make_presets.py` stops with a KeyError or "phrases for sounds that are not there".** Levels and phrases go by name ([released-presets](playbooks/released-presets.md)).

**T11. Hits pass on Linux and touch the limiter on Windows.** No two strikes are alike. Level by the tallest of thirty strikes, before the limiter (`--last` does), and leave the tolerance in render test 21 (`2c8767b`, `7ee852d`). Why not by a held chord, and where time can be saved: [presets](playbooks/presets.md#how-a-hit-is-measured).

**T12. A click does nothing on GitHub; the FL host test cannot find a knob.** A new window opens on the Browser, and the build machine's screen is 1024 pixels wide where the window has 1656. What lies right of about x = 1130 in units of the design gets no click: the tabs, and controls too. Set the page with `VaskikasWindowPage` **before** the window opens, as the test does (`d296244`), and choose a control on the left. Another program's window in front takes the click as well; the test names it. In the picture tool a click needs an X server.

**T13. A load test fails now and then.** Other work on the machine. The tests take the least of several tries. Run the section alone before you look for a cause.

**T14. The installer lacks a file and says nothing.** A path was wrong (`edda718`). Let the installer test ask for every file.

**T15. A tag starts no workflow.** Its commit has `[skip ci]` in the message (inferred from GitHub's rule). Tag a commit without it.

**T16. A build of `main` looks like the released version.** The number is raised only when a release is prepared. Go by the commit, not by the file name.

## Sound

**T17. Players vanish as Cutoff closes, in sounds that mix them with the synth.** The synth's filter hardly loses loudness, theirs does. `WindColor::beside` gives it back (`13a36c6`). Guard: render test 20 e.

**T18. A soloist has a murky octave below.** Grains are on by default (15 %, an octave down). Set `granMix=0`, as `ALONE` does.

**T19. Low synth notes sound hollow, different on each note.** Two saws start at random places and cancel. Use one (`synSection` 0). Figures, and the two basses that kept the pair: [WIND_NOTES](WIND_NOTES.md#a-synth-under-a-low-player-28-dec-2026-low-gear-on-tuba-and-saw). Low players in unison are hollow too: one tuba in front (`WindRow::front`).

**T20. A held chord of a hit sounds like an organ.** After the blow the woodwinds stand alone. Held strings (`orcHeld`) and players who give way (`gives` in `tools/preset_list.py`) cure it (`1452233`). For new hits only: the two approved ones have it, the others are released without ([HITS_NOTES](HITS_NOTES.md)).

**T27. A fast line drags, or low notes run together.** A tuba needs 30 to 50 ms to speak. Color 5, `tight`, a dry preset: [phrases](playbooks/phrases.md#fast-lines-and-low-players).

**T21. Every note and tail stops at once, now and then.** A value that is no number got into the engine, which started itself clean (`recover`). `getRecoveryCount()` counts it and must be 0 in a healthy run. Look for the way in that lacks a guard (rule 6 in [CLAUDE.md](../CLAUDE.md)). Before that net existed, the plugin stayed silent until it was reloaded.

**T22. A filter for the players clicks or rings.** They have none: Cutoff is a figure for each overtone, without memory ([D6](DECISIONS.md)). Do not put a real filter behind them.

**T23. A preset sounds or measures otherwise in the bench than in the plugin,** or a new default shows in the plugin and `hash_presets` says nothing changed. The bench has defaults of its own ([measure](playbooks/measure.md#what-hash_presets-cannot-see)). Never change a released default to make them agree.
