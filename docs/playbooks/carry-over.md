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
