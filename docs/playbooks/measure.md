# Measuring: same sound, load, single sounds

Read this after any change to `Source/DSP/`, the presets or their tools. More on measuring without fooling yourself: [tools/bench/README.md](../../tools/bench/README.md).

## Prove that sounds are unchanged

`hash_presets` prints a hash of all samples it played for each preset. The same line means not one of them is different.

```sh
git worktree add /tmp/before HEAD        # or v0.2.0: the engine to compare with
mkdir -p build
g++ -std=c++20 -O2 -I/tmp/before tools/bench/hash_presets.cpp -o build/hash_before -lpthread
g++ -std=c++20 -O2 -I. tools/bench/hash_presets.cpp -o build/hash_after -lpthread
build/hash_before /tmp/before/Presets/Factory.jbank > /tmp/before.txt      # about a minute
build/hash_after Presets/Factory.jbank > /tmp/after.txt
diff /tmp/before.txt /tmp/after.txt      # nothing, or only lines with > at the end for new presets
git worktree remove /tmp/before
```

- It plays one chord. Add the word `phrases` after the bank to play each preset's phrase, and `keys` for one key after the other (needed for hits, which share their players when keys are struck together).
- Compare on one machine with one compiler: others may round differently.
- It goes through `Tests/PresetLoader.h`, not through the plugin.
- Where lines differ, `tools/bench/diff_presets.cpp` says by how many dB; its header has the commands.

A change that was meant to alter approved sounds needs the owner's ears, however small it is.

## Measure load

```sh
g++ -std=c++20 -O2 -I. tools/bench/bench.cpp -o build/bench
build/bench Presets/Factory.jbank cpu "Full Brass" /tmp/x.wav                       # held notes
build/bench Presets/Factory.jbank blow "Full Orchestra in Minor" /tmp/x.wav         # hits
```

- **Hits with `blow`, never with `cpu`.** `cpu` averages ten seconds, and a hit is over long before. Full Orchestra in Minor with one key, measured in one go on a busy machine: 12 % by `cpu`, 69 % at the blow.
- **Never compare figures of two machines or hours.** The same blow read 23 % in an earlier, quieter hour, and up to 50 % on the machine of HITS_NOTES. Measure old and new in turn, in the same minutes.
- Aims at the blow: 15 % for one key, 35 % for four. The largest hits miss them (STATUS, Q5).
- One thread, best of several runs, denormals off. `blow` takes the least of four goes, `cpu` runs once: repeat it. `NOTES` sets the keys (8 for `cpu`, 4 for `blow`).
- The whole bank: `tools/bench/load.cpp`, about twenty minutes. Its column `silent` is what an instance costs without a note; a song pays that for each instance.
- Render test 15 fails above 20 % of a core with everything on. It has three tries, and can still fail on a busy machine: run it alone (`./build/VaskikasRenderTests /tmp/renders 15`) before you look for a cause.

## Listen to or measure one sound

`build/bench <bank> phrase "<preset>" out.wav [id=value ...]` with `PHRASE="start,length,note,velocity;..."` writes a WAV; all modes are in the header of `tools/bench/bench.cpp`. Judge what players do on many notes in one engine: the same seed draws the same people every time.
