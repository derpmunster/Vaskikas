# Parameters, choice lists and effect knobs

Read this before you add or change anything a host can automate. A mistake here damages songs that people have already made, and mostly no test notices.

What hosts keep: FL Studio stores automation by a parameter's **position**; saved sounds store real values by **id**; Logic and GarageBand go by position in a list that JUCE sorts for the Audio Unit. So a new parameter needs the last position, an id of its own, and a higher version hint.

## Add a parameter

1. `Source/Plugin/Parameters.h`: the id in `ParamIDs`, and a pointer in `ParameterReader`.
2. `Source/Plugin/Parameters.cpp`, three places:
   - push it as the **last** entry of `createParameterLayout`, after `orcHigh` and whatever came later. Not beside its relatives;
   - `get (...)` in the constructor of `ParameterReader`;
   - copy it in `ParameterReader::read`.
3. **Version hint:** the number after the id in `juce::ParameterID { id, 1 }`. Everything up to 0.2.0 has 1. Give each later release's new parameters a higher one (2 next). `addFloat` has 1 built in: give it an argument for it, or push the parameter without it. JUCE sorts the Audio Unit's list by hint, then by a hash of the id, so a new parameter with hint 1 lands in the middle (verified in JUCE 8.0.10, `GetParameterList`; not tried in Logic). FL Studio and VST3 do not use it.
4. Its field in the engine's struct, with a default that changes nothing. Continuous values that reach the sound directly need a smoother (`sCutoff` and its neighbors in `Source/DSP/VaskikasEngine.h`), or they click.
5. **`Tests/PresetLoader.h:parametersFromValues`: the same mapping again.** Without it render tests, bench and preset leveling ignore the parameter without a word.
6. The control on its page ([window](window.md)), with a tool tip of one sentence.
7. A section or a check in `Tests/RenderTests.cpp`: it does what it says, and at its default nothing changes.
8. The name must be one no other parameter has (the FL host test checks). If you want its place held, add a check like the one for "Filter Type" in `Tests/FLHostTest.cpp`.

`55e864f` (High brass) is a complete example, except for the version hint.

**Check:** `hash_presets` prints the same before and after ([measure](measure.md)); render tests pass; the FL host test prints one parameter more than before (341 in 0.2.0) and still finds Filter Type at 322.

## Add an effect parameter

`FxParam` in `Source/DSP/FxParams.h` is an enum with a table, `kFxParams`. Everything is built by loops over it, also in `Tests/PresetLoader.h`. **The loop for the later entries stands before the envelope curves in the host's list. One more entry would move the 50 parameters behind it.** The comments in the enum and in the file's header do not say so.

1. Append to the enum, before `kNumFxParams`, and to the end of `kFxParams`.
2. Freeze the old loop: in `FxParams.h` add `constexpr int kNumFxParamsV2 = <your first new entry>;`, and in `createParameterLayout` let the loop that begins at `kNumFxParamsV1` end at `kNumFxParamsV2`.
3. At the very end of `createParameterLayout`: `for (int i = dsp::fx::kNumFxParamsV2; i < dsp::fx::kNumFxParams; ++i) addFx (i);` For the version hint see step 3 above.
4. Use the value in `Source/DSP/FxExtras.h`. `FxSuite.h` is generated.

**Check:** Filter Type is still 322 in the FL host test, and your parameter is the last. Tried both ways on 2026-12-31: the plain append fails that test, this one passes it.

## Add an effect type (as Smoke, a chorus, in `5fdb53f`)

An effect type is a new entry in a choice list, and the lists of effect types are full: read the next section first. The sound goes into `Source/DSP/FxExtras.h`, called through the hooks (`FxHooks`) that `tools/port_fx.py` puts into the suite. Never into `FxSuite.h` by hand.

## Add a choice to a list

Never insert, reorder or remove. Saved sounds hold the number of the entry, so an insertion changes what they mean.

Asked to show it first, or anywhere but last? Append it to the list, and change only the order on screen: `Choice` in `Source/Plugin/Widgets.cpp` gives every menu line the entry's number plus one as its id, so the order of its `addItem` calls is free. Mind numbers that differ on purpose: in Second Instrument and Horn 0 means none, so an instrument stands one place later there than in Instrument.

Appending is safe for **saved sounds** always, but for **automation** only where the list has spare places. A host stores automation from 0 to 1 over the length of the list. In a list of five the fourth is 0.75; in a list of six, 0.75 is the fifth (JUCE's range and `ProcessParam` in `Source/FL/Vaskikas_FL.cpp`; worked out from the code, not tried in a host).

| Has spare places: append | Places | Full: every entry shifts automation |
| --- | --- | --- |
| Instrument (`windWho`) | 96 | Filter Type (`FilterType`) |
| Second Instrument, Horn (`windOther`, `hybBell`) | 40 | Chord on a Key (`HitChord`) |
| Colors (`WindLane`) | 32 | Matrix sources and destinations, LFO shapes and divisions |
| Ornament (`WindFrill`) | 24 | Gate rates |
| Mute (`WindMute`) | 16 | All effect types, delay times and routes |
| Phrase (`bowPhrase`) | 4,096 | Forgeruns speed, key, scale, automation lanes |

**A full list has to grow?** Nothing here translates old automation. Tell the owner what it does to songs that automate that control and get a yes, or put the new choice in a parameter of its own at the end, off by default.

After appending: the enum and its names array together; the behavior; the clamp in `ParameterReader::read` and in `Tests/PresetLoader.h` if they clamp by anything but `count`; the word lists at the top of `tools/make_presets.py`, if presets use it; tables with one row for each entry (a mute has two, an instrument one). `hash_presets` must stay the same.
