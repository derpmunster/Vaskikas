# Parameters

Read this before you add or change anything a host can automate. For a new entry in a list: [choice-lists](choice-lists.md). For an effect knob, type or a whole effect: [effects](effects.md). A mistake here damages people's songs, and mostly no test notices.

FL Studio stores automation by a parameter's **position**; saved sounds store real values by **id**; Logic and GarageBand go by position in a list that JUCE sorts for the Audio Unit (from JUCE's documentation, not tried). So a new parameter needs the last position, an id of its own, and a higher version hint. A released one keeps its range, since hosts keep a fraction of it, and its default.

## Add a parameter

1. `Source/Plugin/Parameters.h`: the id in `ParamIDs`, and a pointer in `ParameterReader`.
2. `Source/Plugin/Parameters.cpp`, three places:
   - push it as the **last** entry of `createParameterLayout`, after `orcHigh` and whatever came later. Not beside its relatives, and not by making a constant larger that one of the loops runs to: organ stops, matrix slots, gate steps, colors, Forgeruns lanes, effects and their switches all stand mid-list ([sound](sound.md));
   - `get (...)` in the constructor of `ParameterReader`;
   - copy it in `ParameterReader::read`.
3. **Version hint:** the number after the id in `juce::ParameterID { id, 1 }`. Everything up to 0.2.1 has 1. Give each later release's new parameters a higher one (2 next). `addFloat` and `addFx` have 1 built in, `addFx` also for its switches and lists: give them an argument for it. JUCE sorts the Audio Unit's list by hint, then by a hash of the id, so a new parameter with hint 1 lands in the middle (verified in JUCE 8.0.10, `GetParameterList`; not tried in Logic). FL Studio and VST3 do not use it.
4. Its field in the engine's struct, with a default that changes nothing. **At the end of the struct:** `OrchestraParams` is filled by position, in `ParameterReader::read` and again in `Tests/PresetLoader.h`, so a field in the middle shifts all behind it without an error. Continuous values that reach the sound directly need a smoother (`sCutoff` and its neighbors in `Source/DSP/VaskikasEngine.h`), or they click.
5. **`Tests/PresetLoader.h:parametersFromValues`: the same mapping again.** Without it tests, bench and leveling silently ignore the parameter. Give it the same default as in `Parameters.cpp`: nothing compares them.
6. The control on its page ([window](window.md)), with a tool tip of one sentence.
7. A section or a check in `Tests/RenderTests.cpp`: it does what it says, and at its default nothing changes.
8. `checked` in `tools/make_presets.py` finds the ranges by reading `addFloat (id, "Name", Range (lo, hi` in `Parameters.cpp`. A parameter written another way has no range check there, silently.
9. The name must be one no other parameter has (the FL host test checks). To hold its place, add a check like the one for "Filter Type" in `Tests/FLHostTest.cpp`.

`55e864f` (High brass) is a complete example, except for the version hint.

**Check:** `hash_presets` prints the same before and after ([measure](measure.md)); render tests pass; the FL host test prints one parameter more than before (341 in 0.2.1) and still finds Filter Type at 322.

## A released default never changes

A factory preset holds only what differs from the default. The loader fills in the rest, and so it does for packs, preset files and projects saved before a parameter existed. A new default for Velocity would change all 401 factory presets, one for Resonance 396, for Sub Level 287, and key presets among them. No test notices, nor can `hash_presets` ([why](measure.md#what-hash_presets-cannot-see)).

What to do instead, if new sounds should start elsewhere:

- write the value into the new presets, or into the helper they are made from;
- for a new way of behaving, append a parameter whose default is the old way.

If the owner insists: first write the old value into every factory preset that leaves it out, and compare what the **plugin** loads for all presets, before and after. Packs and older files of users cannot be mended: say so.

## A complete answer or change also covers

- Old songs and packs that lack the parameter get its default: the old sound.
- All formats: FL Studio by position, VST3, Audio Unit (version hint), the app. The control in all three looks.
- `ParameterReader::read` **and** the test loader, with one default; smoothing; values that are no number.
- Whether players, organ and synth all hear it, and the orchestra of a hit.
- Load when it is off: an instance pays for what always runs.
- Render test, FL host test, `hash_presets`, guide, release note; the owner's ears once a preset uses it.
- The relatives ([carry-over](carry-over.md)).
