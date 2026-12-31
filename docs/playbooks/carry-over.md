# Carry a fix to or from a relative

Read this when you mended code that Jousimies or Pelimanni also has, or when they mended something Vaskikas has. Which files are shared: [ARCHITECTURE](../ARCHITECTURE.md#shared-code).

1. Look first whether the other product has the fault: names differ, and some code differs on purpose.
2. Make the patch with the other product's names, and try it there without changing anything:

```sh
git format-patch -1 <commit> --stdout -- Source Tests | sed 's/Vaskikas/Pelimanni/g; s/vaskikas/pelimanni/g; s/VASKIKAS/PELIMANNI/g' > /tmp/fix.patch
cd <checkout of the other product> && patch -p1 --dry-run < /tmp/fix.patch
```

3. Pieces that fail are carried by hand. Expect few with Pelimanni and more with Jousimies: for the piano roll fix (`ee450e6`) all of it fitted the first, and 3 of 6 pieces the second.
4. Leave out release notes, presets and generated files. For `FxSuite.h` the fix goes into each product's `tools/port_fx.py`.
5. Run the other product's own tests and its `hash_presets`: a fix that is silent here may change a sound there.
6. Work in the other repository only if your task includes it. Otherwise name the fix, the commit and the products it concerns in your report to the owner.

**Fixes to the effects themselves** may belong in TapparSAW, where they come from; cymbals (`Bronze.h`) in NiilBongo.

## Take over a newer version of a copied effect

Say TapparSAW has a better reverb or delay than the one here. **Released sound stays:** 356 of the 401 presets use the reverb, 41 the delay, and songs use all seven effects. So the newer one never replaces the old one; it comes in **beside** it, as a choice that is off by default.

1. Compare first. `tools/port_fx.py` with TapparSAW's tag `v1.11.0` gives today's `FxSuite.h`; what later tags changed is the difference to look at. A fix that leaves every hash as it was can go into the script's replacements ([T9](../TRAPS.md)). Everything else goes on here.
2. Put the newer code into a class of its own beside `Source/DSP/FxExtras.h`, not into the generated `FxSuite.h`.
3. The hooks that exist (`FxHooks`): `after` is called behind each effect, also when its mix is 0, with the finished sound; `chorusType` and `chorusShare` let a chorus of ours take over from the suite's within 8 ms. **For any other effect a hook that lets it take over has to be made first,** by a replacement in `tools/port_fx.py`. Then every hash must still be the same.
4. The choice between old and new: not a new entry in the effect's type list (full, shifts automation), but an effect parameter at the very end, default the old one ([parameters](parameters.md#add-an-effect-parameter)).
5. Going from one to the other must not click, and the one that is off costs nothing and leaves no tail.
6. Its control, the effect's picture on the FX page, new presets that use it, guide, license lines in `LICENSE.txt`, and the owner's ears.

**Check:** `hash_presets` equal for all presets, render tests 13 and 15, FL host test.

The same goes for other copies whose sound is released: the strings (`AcousticStrokes.h`) and cymbals of the hits.

## A complete answer or change also covers

- Which released sounds move in **each** product, proven by that product's own hashes.
- Both directions, and Pelimanni as well as Jousimies; the origin (TapparSAW, NiilBongo) for effects and cymbals.
- What differs on purpose and must stay ([ARCHITECTURE](../ARCHITECTURE.md#shared-code)).
- Generated files made again by the script, not patched. The test that guards the fix goes along.
- The table of shared files, if two files have parted; a trap, if the mistake cost time.
