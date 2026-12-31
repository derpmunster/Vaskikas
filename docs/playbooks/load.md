# Load: what it costs, and measuring it

Read this before you make something cheaper, or answer what a preset costs.

## What is known

Shares of one core at 48 kHz. **Only figures measured in the same minutes can be compared:** the same blow read 23 %, 50 % and 69 % at different hours and on different machines.

- **Aims:** 15 % at the blow of a hit for one key, 35 % for four. 33 and 35 of the 46 hits meet them. Whether the rest is a limit or a task is OPEN (Q5).
- **Held sounds are cheap:** four keys of synth and players 2.6 %, four organ keys on two stops 1.8 %, ten keys on all sixteen stops 16 %.
- **Hits are dear at the blow:** up to 58 wind players and 136 strings for one key. Full Orchestra in Minor and Long Road to the Hit are the dearest.
- **What an instance costs without a note** a song pays for each instance: `silent` in `load.cpp`.
- **The window:** Scene 8 % while the fire burns, Dark 0.5 %.

**Already done:** keys struck within 60 ms share one orchestra ([D13](../DECISIONS.md)); what never changes is worked out once (`WindLadder`); levels and `tanh` four at a time (`Source/DSP/Four.h`); waves in two rows. A player takes 37 % less than before, and not a sample changed (`53ff21a`). **What is left has no large piece:** overtone levels 22 %, waves 22 %, breath 21 %, exp 8 %. So the largest hits get cheaper only with fewer players, which changes approved sounds and needs the owner's yes.

**Nobody has heard** hits with several keys at once, so the shared orchestra is approved by measurement only (within 1.2 dB). Figures and history: [HITS_NOTES](../HITS_NOTES.md) "Load", [WIND_NOTES](../WIND_NOTES.md) "What a player costs". The 28 % there is an average over ten seconds by `cpu`, from before High brass and before keys shared players; it is not the blow.

## Measure

```sh
mkdir -p build
g++ -std=c++20 -O2 -I. tools/bench/bench.cpp -o build/bench
build/bench Presets/Factory.jbank cpu "Full Brass" /tmp/x.wav                       # held notes
build/bench Presets/Factory.jbank blow "Full Orchestra in Minor" /tmp/x.wav         # hits
SECS=5 build/bench Presets/Factory.jbank blow "Long Road to the Hit" /tmp/x.wav     # a hit with a Lead
```

- **Hits with `blow`, never with `cpu`.** `cpu` averages ten seconds, and a hit is over long before: 12 % by `cpu`, 69 % at the blow, measured in one go.
- **`blow` stops after two seconds.** A hit with a Lead strikes later: Long Road to the Hit at 4 s, since the bench plays at 120. Without `SECS=5` you measure the roll and miss the blow (tried: at most 49 % without, 68 % with it).
- `blow` takes the least of four goes, `cpu` runs once: repeat it. `NOTES` sets the keys (8 for `cpu`, 4 for `blow`). One thread; denormals are off as in the plugin.
- Compare old and new in turn, a dozen rounds, and take the least of each. Build the old one with `-I/tmp/before` ([measure](measure.md)).
- These lines do not go through `CMakeLists.txt`: a compiler flag set there is not measured, and the plugin itself is built by JUCE's flags, not by this `-O2` ([build](build.md#compiler-flags)).
- The whole bank: `tools/bench/load.cpp`, about twenty minutes.
- Render test 15 fails above 20 % of a core with everything on, 7 above 15 %. They can fail on a busy machine: run one alone (`./build/VaskikasRenderTests /tmp/renders 15`) before you look for a cause.

## A complete answer or change also covers

- Which figure (silent, held, struck, at the blow), how many keys, which machine, old and new in turn.
- `hash_presets` the same with a chord, `phrases` and `keys`; if not, `diff_presets` and the owner's ears.
- The key presets among those that change, by name.
- Other sample rates and small blocks; several instances; the window open.
- The relatives that have the same code ([ARCHITECTURE](../ARCHITECTURE.md#shared-code)).
