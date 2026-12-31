# Carry a fix to or from a relative

Read this when you mended code that Jousimies or Pelimanni also has, or when they mended something Vaskikas has. Which files are shared: [ARCHITECTURE](../ARCHITECTURE.md#shared-code).

1. Look first whether the other product has the fault: names differ, and some code differs on purpose.
2. Make the patch with the other product's names, and try it there without changing anything:

```sh
git format-patch -1 <commit> --stdout -- Source Tests | sed 's/Vaskikas/Pelimanni/g; s/vaskikas/pelimanni/g; s/VASKIKAS/PELIMANNI/g' > /tmp/fix.patch
cd <checkout of the other product> && patch -p1 --dry-run < /tmp/fix.patch
```

3. Pieces that fail are carried by hand. Expect few with Pelimanni and more with Jousimies: for the piano roll fix (`ee450e6`) all of it fitted the first, and 3 of 6 pieces the second. Look first whether a fix is in already in other words.
4. Leave out release notes, presets and generated files. For `FxSuite.h` the fix goes into each product's `tools/port_fx.py`.
5. Run the other product's own tests and its `hash_presets`: a fix that is silent here may change a sound there.
6. Work in the other repository only if your task includes it. Otherwise name the fix, the commit and the products it concerns in your report to the owner.

**Fixes to the effects themselves** may belong in TapparSAW, where they come from; cymbals in NiilBongo.

**`Bronze.h`** is NiilBongo's file of that name (in niilbongo/engine there), with the parts of its Dsp.h that it needs: the same code, statement for statement, in another namespace, with `Four` for `F4` and three of its cymbals (compared on 2026-12-31). So a fix there fits here nearly as it is, and the other way round. Cymbals are released in both: what changes their sound needs a switch, or the owner's yes. The figures of timpani and bass drum in `Orchestra.h` come from there too.

**To take over a newer version of an effect,** or of the strings (`AcousticStrokes.h`) and cymbals, whose sound is released too: [effects](effects.md#take-over-a-newer-version-of-a-copied-effect).

## Who has what

The same table stands in all three repositories: change it in all of them, or name the change in your report. Compared on 2026-12-31.

| | Jousimies | Vaskikas | Pelimanni |
| --- | --- | --- | --- |
| Notes to the piano roll with their volume | `f12cd19` | `ee450e6` | `2ceb347` |
| Stop of the song stops the phrase | `songStopped` | `stopBowshotsWithSong` | as Vaskikas |
| A phrase's notes at the ends of the piano | clamped to 12 to 120 | folded back by octaves | folded; left hand kept from G2 and G3 (`bowSeat`) |
| Notes in one pass (`kBowMost`) | 512 | 512 | 768 |
| A menu finds its entry | by row, so never in another order | by number; spare places are a line | as Vaskikas |
| Chorus type Smoke, and its hooks in the suite | no | yes | yes |
| Comment on appending in `FxParams.h` | wrong | wrong | mended |
| Factory presets without a stored Cutoff (their home is its default since 2026-12-31) | none | 277 of 401 | 394 of 504 |
| Test that holds order and lists | names only, by place | one place | all (`Tests/FrozenLists.txt`) |
| `draws.py`: two draws of chance in one expression | yes | no; run there, found nothing | no; run there, found nothing |
| MIDI besides the mod wheel | CC 11, by channel | CC 2 | CC 2 |
| Packages without a guide | stop the build | allowed | allowed |

## A complete answer or change also covers

- Which released sounds move in **each** product, proven by that product's own hashes.
- Both directions, and Pelimanni as well as Jousimies; the origin (TapparSAW, NiilBongo) for effects and cymbals.
- What differs on purpose and must stay ([ARCHITECTURE](../ARCHITECTURE.md#shared-code)).
- Generated files made again by the script, not patched. The test that guards the fix goes along.
- The table of shared files, if two files have parted; a trap, if the mistake cost time.
