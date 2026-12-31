# Vaskikas

Freeware brass, woodwinds, pipe organ and cinematic orchestra hits, with a synth side for hybrids and pads. Native FL Studio plugin (Windows), VST3, Audio Unit (Mac) and standalone app. JUCE 8.0.10, C++20, CMake. Every sound is synthesized: no samples, no activation, no network access, no telemetry.

The owner is GitHub `derpmunster`. Work goes on in `main`. What is released and what is open: [docs/STATUS.md](docs/STATUS.md).

## Read this for that task

| Task | Read |
| --- | --- |
| Find your way in the code: parts, signal path, threads, saved state, generated files | [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md) |
| Add or change a parameter, its default, an effect knob or effect type | [docs/playbooks/parameters.md](docs/playbooks/parameters.md) |
| Add an entry to any choice list, or change its order | [docs/playbooks/choice-lists.md](docs/playbooks/choice-lists.md) |
| Add or change a preset | [docs/playbooks/presets.md](docs/playbooks/presets.md) |
| Add or change a phrase (Forgeruns); what plays by itself | [docs/playbooks/phrases.md](docs/playbooks/phrases.md) |
| Add an instrument, section, mute or ornament | [docs/playbooks/instruments.md](docs/playbooks/instruments.md) |
| Change the window, its colors or its texts | [docs/playbooks/window.md](docs/playbooks/window.md) |
| Prove that sounds are unchanged; measure load | [docs/playbooks/measure.md](docs/playbooks/measure.md) |
| Release; update guide, website or reel | [docs/playbooks/release.md](docs/playbooks/release.md) |
| Compare players with recordings | [docs/playbooks/recorded-players.md](docs/playbooks/recorded-players.md) |
| Carry a fix to or from a relative; take over a newer effect | [docs/playbooks/carry-over.md](docs/playbooks/carry-over.md) |
| Something is wrong: hollow lows, a chord like an organ, silent or hanging notes, moved automation, load that looks too low, a click that does nothing, a tool that stops | [docs/TRAPS.md](docs/TRAPS.md), by symptom |
| Why is it like this? Before you undo a choice | [docs/DECISIONS.md](docs/DECISIONS.md) |
| Measurements and listening rounds | [docs/HISTORY.md](docs/HISTORY.md), an index |

## Rules that must hold

Released songs depend on 1 to 5. "No test" means that only you can catch the mistake.

1. **Parameters: append at the very end of `createParameterLayout()`, never rename, reorder or remove, and never change a released default or range.** FL Studio stores automation by position, saved sounds use the id, and factory presets leave out what is at its default. Guard: the FL host test holds one place only (Filter Type, 322). No test for the rest.
2. **Do not just append to the `FxParam` enum.** Its loop stands in the middle of the parameter list, so one more entry moves 50 released parameters. The comment in `FxParams.h` is wrong. [The safe way](docs/playbooks/parameters.md). Guard: the FL host test, by Filter Type.
3. **Choice lists: never insert or reorder, and append freely only where the list has spare places** (instruments, colors, ornaments, mutes, horn, phrases). Hosts store automation as a fraction of the list, so growing any other one, such as the filter types, shifts old automation. That needs the owner's yes. No test. [How](docs/playbooks/choice-lists.md).
4. **Released presets keep name, order and sound; phrases keep their number.** Favorites go by name, hosts by preset number, songs by phrase number. Append to the end of `tools/preset_list.py` and of `PHRASES`. **Never run `tools/make_presets.py` without `--last N` or `--keep`:** it levels the whole bank again. The owner approved 25 key presets one by one ([D5](docs/DECISIONS.md)). Guard: compare `hash_presets` before and after; no test does it, and it cannot see defaults ([measure](docs/playbooks/measure.md)).
5. **Identity never changes:** `Vask`, `Vsk1`, `fi.vaskikas.synth`, FL magic `VSKI`, file name `Vaskikas_x64`, installer id `Vaskikas`. Hosts, projects and installers know the plugin by them. The FL host test checks the name only.
6. **No NaN or infinity into a parameter or the engine.** The engine then starts itself clean (`recover`): every note is cut off, and `getRecoveryCount()` rises, which tests treat as a fault. Each way in has its own guard: typed values `typedNumber`, projects `setStateInformation`, presets `loadPresetFromXml`, hosts `ParameterReader::read`. A new way in needs one. Tests: MIDI test 2, render test 6b.
7. **Every note is addressed by its own `NoteKey`; the engine has no global pitch-bend path.** (A master bend over MIDI reaches it as a bend of each note.) Per-note slides are why the native FL version exists. Guards: render tests 2 and 3, MIDI test 1, FL host test 2.
8. **Audio thread:** no allocation after `prepare()`, no files, no locks. The one exception is the FL wrapper's mutex, since FL starts notes and changes state outside the render; hold it briefly, never while calling FL. The window talks to the audio through atomics. No test finds a breach, and nobody has audited it.
9. **With Players on and the pad at Players, nothing of the synth is heard, sample for sample.** Guard: render test 10d.
10. **`Source/DSP/` stays free of JUCE,** so that every wrapper and the headless tests can use it. Guard: the engine-only build.
11. **Generated files are never edited by hand** (list in [ARCHITECTURE](docs/ARCHITECTURE.md)). `Tests/TestPresets.jbank` is left alone, so that voicing never moves the tests that measure on it. (Render tests 16 and 21 play the factory bank.)
12. **Licenses:** MIT, BSD or JUCE-compatible code only, fonts SIL OFL, third parties listed in `LICENSE.txt`. The FL SDK headers are fetched, never committed. Recordings are measured, never committed.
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

All three tests exit with 0 when everything passes. If only render test 15 (load) fails, the machine was busy: run it alone. A section number no test has runs nothing and passes too: look for PASS lines. Every push builds and tests on GitHub, Windows and Mac (the FL host test on Windows only), unless the message has `[skip ci]`; use it for documentation only.

## Update with your change, in the same commit

| Change | Document |
| --- | --- |
| Anything a user notices | `docs/RELEASE_NOTES.md`, and the user's guide ([how](docs/playbooks/release.md)) |
| A parameter, list, part or generated file | `docs/ARCHITECTURE.md`; its playbook if the steps changed |
| Something decided, by the owner or by measurement | `docs/DECISIONS.md` |
| A mistake that cost time | `docs/TRAPS.md` |
| Released, merged, or a question answered | `docs/STATUS.md` |

Then run `python3 tools/check_docs.py`: it finds dead paths, missing symbols, versions and counts that disagree, and files over their limit, in a second.

## Relatives

Code is shared by copying. A fix to shared code is carried over by hand, in both directions (owner, 2026-12-31). What you fix here, name in your report to the owner with the products it may concern.

- **Jousimies** (strings and choirs): Vaskikas began as a copy of it. **Pelimanni** began as a copy of Vaskikas. The engine around the players, effects, phrases, Browser, FL wrapper and tools have counterparts there.
- **TapparSAW**: the effects (`Source/DSP/FxSuite.h`) and the design of the Browser. **NiilBongo**: the cymbals (`Source/DSP/Bronze.h`).
- Phrases are *Forgeruns* in everything a user reads, and *Bowshots* or `bow*` in code, so that fixes can be carried over.

Which files are still the same: [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md#shared-code).
