# Effects

Read this to add an effect knob, a type of effect, or a whole effect, or to take over a newer version from TapparSAW. `Source/DSP/FxSuite.h` is generated: never edit it. What is ours goes into `Source/DSP/FxExtras.h`, which the suite calls through `FxHooks`.

**What the hook `after` gets:** the sound behind each effect, also when that effect's mix is 0. **It is not called for the Compressor,** which leaves the loop before it (`processStep`). The header of `FxExtras.h` says "after each effect"; that is wrong.

## Add an effect parameter

`FxParam` in `Source/DSP/FxParams.h` is an enum with a table, `kFxParams`. The host's list, the reader and `Tests/PresetLoader.h` go over it in loops; the control does not follow by itself. **The loop for the later entries stands before the envelope curves in the host's list. One more entry would move the 50 parameters behind it.** The comments in that file say the opposite.

1. Append to the enum, before `kNumFxParams`, and to the end of `kFxParams`.
2. Freeze the old loop: in `FxParams.h` add `constexpr int kNumFxParamsV2 = <your first new entry>;`, and in `createParameterLayout` let the loop that begins at `kNumFxParamsV1` end at `kNumFxParamsV2`.
3. At the very end of `createParameterLayout`: `for (int i = dsp::fx::kNumFxParamsV2; i < dsp::fx::kNumFxParams; ++i) addFx (i);` with a higher version hint ([parameters](parameters.md#add-a-parameter), step 3).
4. Its control in `Source/Plugin/FxPage.cpp`, and its use in `FxExtras.h`.

**Check:** Filter Type is still 322 in the FL host test, and your parameter is the last. Tried on 2026-12-31, hint left at 1: the plain append fails that test, this passes.

## Add an effect type (as Smoke, a chorus, in `5fdb53f`)

A type is an entry in a full choice list: read [choice-lists](choice-lists.md) first. Only the chorus has hooks that let a type of ours take over within 8 ms (`chorusType`, `chorusShare`). Any other effect needs one made first, by a replacement in `tools/port_fx.py`.

## Add a whole effect

Nobody has done it. The order was tried in a throwaway copy, the rest is read in the code.

1. **Its number:** append to `Fx` before `kNumFx`, and fill `kFxNames`, `kFxOnIds` and `kFxMixParam`. A forgotten row compiles: a missing mix is parameter 0, so switching the new effect off would silence the distortion.
2. **Its place in the host's list:** the loop that makes the On switches runs to `kNumFx` and stands mid-list. Let it end at 7, and append the new switch and knobs at the very end.
3. **The order.** It is saved as one hex digit for each effect, in every project and user preset (`fxOrder`). With eight, an old order has a 0 as its last digit, is taken for damaged, and **falls back to the default: everybody loses an order of their own** (tried). So `unpackOrder` must first see that only the last place is wrong, and put the new effect there. Eight digits fill the 32 bits; a ninth effect needs another form. An older version of the plugin reads the first seven digits, or falls back.
4. **The sound:** a branch for its number in `FxExtras::after`. That is enough, and the suite stays as it is. The suite does not know its mix, so `after` always gets 0: read the value from `v` and smooth it yourself. If only the new effect is on, a new order comes in without its 5 ms dip.
5. **The FX page:** `timerCallback` calls `setDimmed` on every effect up to `kNumFx`, so one without an `effect (...)` of its own is a null pointer. In `OrderStrip::tick` the factor 128 is 2 to the 7: make room for one more. The tiles share the width by themselves; the page is full, and in the Scene its room is a picture ([window](window.md)).
6. The words "seven effects" in the comments, website text and guide.

**Check:** every hash is the same; Filter Type at 322; an old project with an order of its own keeps it; render test 13 (it rotates the order) and 15.

## Take over a newer version of a copied effect

Say TapparSAW has a better reverb. **Released sound stays:** 356 of the 401 presets use the reverb, 41 the delay, and songs use all seven. So the newer one comes in **beside** the old one, off by default.

1. Compare: `tools/port_fx.py` with TapparSAW's tag `v1.11.0` gives today's `FxSuite.h`; what later tags changed is the difference. A fix that leaves every hash as it was goes into the script's replacements ([T9](../TRAPS.md)).
2. Put newer code into a class of its own beside `FxExtras.h`, and make a hook that lets it take over.
3. The choice between old and new is a new parameter at the very end, not an entry in the type list, which is full.
4. Going from one to the other must not click; the one that is off costs nothing and leaves no tail.
5. Its picture on the page, presets, guide, license lines in `LICENSE.txt`, the owner's ears.

## A complete answer or change also covers

- Hashes of all presets; render tests 13 and 15; FL host test.
- Old projects and packs; both mappings (`ParameterReader::read` and the test loader).
- Load when off; tails and Panic; mono and other sample rates.
- The same page in Jousimies and Pelimanni; a fix to an effect may belong in TapparSAW.
