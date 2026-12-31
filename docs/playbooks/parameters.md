# Parameters and effect knobs

Read this before you add or change anything a host can automate. For a new entry in a list: [choice-lists](choice-lists.md). A mistake here damages songs that people have already made, and mostly no test notices.

What hosts keep: FL Studio stores automation by a parameter's **position**; saved sounds store real values by **id**; Logic and GarageBand go by position in a list that JUCE sorts for the Audio Unit (from JUCE's documentation, not tried). So a new parameter needs the last position, an id of its own, and a higher version hint. The range of a released one stays too: hosts keep a fraction of it.

## Add a parameter

1. `Source/Plugin/Parameters.h`: the id in `ParamIDs`, and a pointer in `ParameterReader`.
2. `Source/Plugin/Parameters.cpp`, three places:
   - push it as the **last** entry of `createParameterLayout`, after `orcHigh` and whatever came later. Not beside its relatives;
   - `get (...)` in the constructor of `ParameterReader`;
   - copy it in `ParameterReader::read`.
3. **Version hint:** the number after the id in `juce::ParameterID { id, 1 }`. Everything up to 0.2.1 has 1. Give each later release's new parameters a higher one (2 next). `addFloat` and `addFx` have 1 built in, `addFx` also for its switches and lists: give them an argument for it. JUCE sorts the Audio Unit's list by hint, then by a hash of the id, so a new parameter with hint 1 lands in the middle (verified in JUCE 8.0.10, `GetParameterList`; not tried in Logic). FL Studio and VST3 do not use it.
4. Its field in the engine's struct, with a default that changes nothing. **At the end of the struct:** `OrchestraParams` is filled by position, in `ParameterReader::read` and again in `Tests/PresetLoader.h`, so a field in the middle shifts all behind it without an error. Continuous values that reach the sound directly need a smoother (`sCutoff` and its neighbors in `Source/DSP/VaskikasEngine.h`), or they click.
5. **`Tests/PresetLoader.h:parametersFromValues`: the same mapping again.** Without it render tests, bench and preset leveling ignore the parameter without a word.
6. The control on its page ([window](window.md)), with a tool tip of one sentence.
7. A section or a check in `Tests/RenderTests.cpp`: it does what it says, and at its default nothing changes.
8. `checked` in `tools/make_presets.py` finds the ranges by reading `addFloat (id, "Name", Range (lo, hi` in `Parameters.cpp`. A parameter written another way has no range check there, silently.
9. The name must be one no other parameter has (the FL host test checks). If you want its place held, add a check like the one for "Filter Type" in `Tests/FLHostTest.cpp`.

`55e864f` (High brass) is a complete example, except for the version hint.

**Check:** `hash_presets` prints the same before and after ([measure](measure.md)); render tests pass; the FL host test prints one parameter more than before (341 in 0.2.1) and still finds Filter Type at 322.

## Add an effect parameter

`FxParam` in `Source/DSP/FxParams.h` is an enum with a table, `kFxParams`. The host's list, the reader and `Tests/PresetLoader.h` go over it in loops; the control on the FX page does not, and has to be placed. **The loop for the later entries stands before the envelope curves in the host's list. One more entry would move the 50 parameters behind it.** The comment in the enum says the opposite, and the file's header says an entry is enough.

1. Append to the enum, before `kNumFxParams`, and to the end of `kFxParams`.
2. Freeze the old loop: in `FxParams.h` add `constexpr int kNumFxParamsV2 = <your first new entry>;`, and in `createParameterLayout` let the loop that begins at `kNumFxParamsV1` end at `kNumFxParamsV2`.
3. At the very end of `createParameterLayout`: `for (int i = dsp::fx::kNumFxParamsV2; i < dsp::fx::kNumFxParams; ++i) addFx (i);` For the version hint see step 3 above.
4. Its control in `Source/Plugin/FxPage.cpp`.
5. Use the value in `Source/DSP/FxExtras.h`. `FxSuite.h` is generated.

**Check:** Filter Type is still 322 in the FL host test, and your parameter is the last. Tried both ways on 2026-12-31, with the hint left at 1: the plain append fails that test, this one passes it.

## Add an effect type (as Smoke, a chorus, in `5fdb53f`)

An effect type is a new entry in a choice list, and the lists of effect types are full: read [choice-lists](choice-lists.md) first. The sound goes into `Source/DSP/FxExtras.h`, called through the hooks (`FxHooks`) that `tools/port_fx.py` puts into the suite. Only the chorus has a hook that lets a type of ours take over (`chorusType`); another effect needs a new one, by way of that script. Never change `FxSuite.h` by hand.
