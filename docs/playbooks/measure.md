# Measuring: same sound, single sounds, starts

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
- It goes through `Tests/PresetLoader.h`, not through the plugin: see below.
- These lines do not read `CMakeLists.txt`: a compiler flag set there is not in the hashes. If all 401 differ and no sound was touched, look for a flag ([build](build.md#compiler-flags)).
- Where lines differ, `tools/bench/diff_presets.cpp` says by how many dB; its header has the commands.

A change that was meant to alter approved sounds needs the owner's ears, however small it is.

## What `hash_presets` cannot see

It never runs `Source/Plugin/`. Equal hashes say nothing about a change there: a **default** in `Parameters.cpp`, a clamp or a sum in `ParameterReader::read`, the loading of presets, MIDI, the window. Nor does it hear a parameter that the loader does not know, a value no factory preset uses, or how a knob sounds while it moves.

For what a preset leaves out the loader takes the default of the engine's structs. Compared on 2026-12-31 for 137 parameters, 15 differ (plugin / loader): Sub Level 0.3 / 0.35, Resonance 0.08 / 0.1, Key Track 0.4 / 0.5, Filter Env 1 / 2, Filter Attack 0.3 / 0.4, Velocity 0.4 / 0.5, Ensemble Rate 0.4 / 0.6, AT > Cutoff 1.5 / 2, AT > Vibrato 15 / 20, Slide > Cutoff 1 / 1.5, XY Synth-Players 1 / 0.5 (every factory preset sets it), rate and division of both LFOs. The other parameters were not compared; most take their default from the struct itself.

So the bench is right for "before against after" in the engine, and slightly off for "how does this preset sound in the plugin". For changes in `Source/Plugin/` use the MIDI test and the FL host test, and compare values that the plugin has after loading.

## Measure load

In a playbook of its own: [load](load.md). Hits with `blow`, held notes with `cpu`.

## Listen to or measure one sound

`build/bench <bank> phrase "<preset>" out.wav [id=value ...]` with `PHRASE="start,length,note,velocity;..."` writes a WAV; all modes are in the header of `tools/bench/bench.cpp`. Judge what players do on many notes in one engine: the same seed draws the same people every time.

**When a note is there** (for lines that feel late): play one note with the effects off, `PHRASE="0,0.4,36,0.8,4" SECS=1 build/bench Presets/Factory.jbank phrase "Marching Tuba" /tmp/n.wav fxRvOn=0 fxDlOn=0`, and read in 10 ms windows when its level first comes within 6 dB of its highest. The fifth number is the note color, counted from 0: 4 is color 5, accented. What this gave: [phrases](phrases.md#fast-lines-and-low-players). For a whole phrase, `BOW=1` plays it from one key at `BPM`: compare the starts with the beat.

## A complete answer or change also covers

- What was compared (chord, `phrases`, `keys`), against which commit, on which machine, and what that cannot show.
- Presets switched off from the start: a change to phrases, gate or hits needs its own run.
- Other sample rates and block sizes, if the change depends on them (render tests 9, 19).
- Load before and after, in turn: silent, held, at the blow.
- Windows and Mac round otherwise: hashes hold for one machine, the tests on GitHub for all.
- Differences named preset by preset in dB, and which of the 25 key presets are among them.
