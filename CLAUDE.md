# Vaskikas

Freeware brass, woodwinds, pipe organ and cinematic orchestra hits, with a synth side for hybrids and pads. Native FL Studio plugin (Windows), VST3, Audio Unit (Mac) and standalone app. JUCE 8.0.10, C++20, CMake. Every sound is synthesized: no samples, no activation, no network access, no telemetry.

The owner is GitHub `derpmunster`. Work goes on in `main`. Released, open: [docs/STATUS.md](docs/STATUS.md).

## Read this for that task

| Task | Read |
| --- | --- |
| Find your way: parts, signal path, threads, generated files | [ARCHITECTURE](docs/ARCHITECTURE.md) |
| Add or change a parameter or its default | [parameters](docs/playbooks/parameters.md) |
| An effect knob, an effect type, a whole effect, a newer version of one | [effects](docs/playbooks/effects.md) |
| Add to any choice list, or change its order | [choice-lists](docs/playbooks/choice-lists.md) |
| Add a preset | [presets](docs/playbooks/presets.md) |
| Change, rename or move a released preset | [released-presets](docs/playbooks/released-presets.md) |
| Phrases (Forgeruns); fast lines; what plays by itself | [phrases](docs/playbooks/phrases.md) |
| An instrument, section, mute or ornament | [instruments](docs/playbooks/instruments.md) |
| Synth, envelopes, matrix, gate, organ, hybrids, orchestra, limiter | [sound](docs/playbooks/sound.md) |
| Notes, pitch, MIDI, program changes, window keyboard, the app | [input](docs/playbooks/input.md) |
| Projects, preset files, packs, favorites, user files | [saved-state](docs/playbooks/saved-state.md) |
| The window: controls, looks, colors, texts | [window](docs/playbooks/window.md) |
| Prove that sounds are unchanged; listen to one sound | [measure](docs/playbooks/measure.md) |
| What it costs the processor | [load](docs/playbooks/load.md) |
| CMake, compiler flags, JUCE, a new test, CI, installers, icon | [build](docs/playbooks/build.md) |
| Release, or a trial version | [release](docs/playbooks/release.md) |
| Guide, website text, reel | [guide-and-reel](docs/playbooks/guide-and-reel.md) |
| Compare players with recordings | [recorded-players](docs/playbooks/recorded-players.md) |
| Carry a fix to or from a relative | [carry-over](docs/playbooks/carry-over.md) |
| Something is wrong or behaves oddly | [TRAPS](docs/TRAPS.md), by symptom |
| Why is it like this? Before you undo a choice | [DECISIONS](docs/DECISIONS.md) |
| Measurements and listening rounds | [HISTORY](docs/HISTORY.md), an index |

## Rules that must hold

Released songs depend on 1 to 5. "No test" means that only you can catch the mistake.

**When a request goes against one of these rules,** the owner's too, change nothing yet. Say what would be lost, offer the nearest way that loses nothing, and go on only after the owner's second yes. (Proposed 2026-12-31; the owner hasn't confirmed it yet.)

1. **Parameters: append at the very end of `createParameterLayout()`, never rename, reorder or remove, and never change a released default or range.** FL Studio stores automation by position, saved sounds by id, and presets leave out what is at its default. Guard: the FL host test holds one place only (Filter Type, 322). No test for the rest.
2. **Do not just append to the `FxParam` enum,** or to anything else a loop of that list runs to (`Fx`, organ stops, matrix slots). The loops stand mid-list, so one more entry moves released parameters. The comment in `FxParams.h` is wrong. [The safe way](docs/playbooks/effects.md). Guard: the FL host test, by Filter Type.
3. **Choice lists: never insert or reorder, and append freely only where the list has spare places** (instruments, colors, ornaments, mutes, horn, phrases). Hosts store a fraction of the list, so growing any other one shifts old automation. No test. [How](docs/playbooks/choice-lists.md).
4. **Released presets keep name, order and sound; phrases keep their number.** Favorites go by name, hosts by preset number, songs by phrase number. Append to `tools/preset_list.py` and `PHRASES`. **Never run `tools/make_presets.py` without `--last N` or `--keep`:** it levels the whole bank again. The owner approved 25 key presets by ear ([D5](docs/DECISIONS.md)). Guard: `hash_presets` before and after, which cannot see defaults; no test.
5. **Identity never changes:** `Vask`, `Vsk1`, `fi.vaskikas.synth`, FL magic `VSKI`, file name `Vaskikas_x64`, installer id `Vaskikas`. Hosts, projects and installers know it by them. The FL host test checks the name only.
6. **No NaN or infinity into a parameter or the engine.** The engine then starts itself clean (`recover`) and every note is cut off. Each way in has a guard: `typedNumber`, `setStateInformation`, `loadPresetFromXml`, `ParameterReader::read`. A new way in needs one. Compiler flags that relax floating point remove them all. Tests: MIDI test 2, render test 6b.
7. **Every note is addressed by its own `NoteKey`; the engine has no global pitch-bend path.** Guards: render tests 2 and 3, MIDI test 1, FL host test 2.
8. **Audio thread:** no allocation after `prepare()`, no files, no locks. The one exception is the FL wrapper's mutex: hold it briefly, never while calling FL. The window talks to the audio through atomics. No test, no audit.
9. **With Players on and the pad at Players, nothing of the synth is heard, sample for sample.** Guard: render test 10d.
10. **`Source/DSP/` stays free of JUCE,** for the headless tests. Guard: the engine-only build.
11. **Generated files are never edited by hand** (list in [ARCHITECTURE](docs/ARCHITECTURE.md)). `Tests/TestPresets.jbank` is left alone, so that voicing never moves the tests that measure on it.
12. **Licenses:** MIT, BSD or JUCE-compatible code only, fonts SIL OFL, third parties listed in `LICENSE.txt`. The FL SDK headers are fetched, never committed. Recordings are never committed.
13. **The repository is public:** no secrets, private links or personal details.
14. **Users read US English, and are sent to eetusalin.fi, not to GitHub** (owner, 2026-12-26 and 12-29). Direct download links are fine. An address in a reel is always the site's.
15. **Nothing is released without the owner's yes, and only the owner's ears approve a sound.** Passing tests do not.

## Build and test (Linux)

```sh
# Engine and its tests: no JUCE, no SDK
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DVASKIKAS_BUILD_PLUGIN=OFF
cmake --build build                         # under a minute
./build/VaskikasRenderTests /tmp/renders    # 5 to 10 minutes; ends with "ALL TESTS PASSED (0 failures)"
./build/VaskikasRenderTests /tmp/renders 20 21    # only these sections

# Everything, in a folder of its own (JUCE 8.0.10 is downloaded unless you give -DJUCE_DIR=...)
cmake -S . -B build-all -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build-all                     # 12 minutes on two cores
./build-all/VaskikasMidiTest                # seconds; "ALL MIDI CHECKS PASSED"
VASKIKAS_SOAK_MINUTES=1 xvfb-run -a ./build-all/VaskikasFLHostTest build-all/fl/Vaskikas/Vaskikas_x64.so   # seconds; "ALL FL HOST CHECKS PASSED"
```

All three tests exit with 0 when everything passes. If only render test 15 (load) fails, run it alone: the machine was busy. A section number no test has passes too: look for PASS lines. Every push builds and tests on GitHub, Windows and Mac (the FL host test on Windows only), unless the message has `[skip ci]`; use it for documentation only.

## Update with your change, in the same commit

| Change | Document |
| --- | --- |
| Anything a user notices | `docs/RELEASE_NOTES.md`, and the [guide](docs/playbooks/guide-and-reel.md) |
| A parameter, list, part or generated file | `docs/ARCHITECTURE.md`; its playbook if the steps changed |
| Something decided, by the owner or by measurement | `docs/DECISIONS.md` |
| A mistake that cost time | `docs/TRAPS.md` |
| Released, merged, or a question answered | `docs/STATUS.md` |

Then run `python3 tools/check_docs.py`, a second.

## Relatives

Code is shared by copying, and fixes are carried over by hand, in both directions (owner, 2026-12-31). Name each in your report, with the products it may concern.

- **Jousimies** (strings and choirs): Vaskikas began as a copy of it, short strokes of the strings included. **Pelimanni** began as a copy of Vaskikas. Most files have counterparts there.
- **TapparSAW**: the effects (`FxSuite.h`), the design of the Browser and, by way of Jousimies, the phrase player (`Bowshots.h`, `BowshotsMidi.h`) and parts of the FL wrapper. **NiilBongo**: the cymbals (`Bronze.h`) and the drums' figures.
- Phrases are *Forgeruns* in everything a user reads, and *Bowshots* or `bow*` in code, so that fixes can be carried over.

Which files are the same, and what differs on purpose: [ARCHITECTURE](docs/ARCHITECTURE.md#shared-code).
