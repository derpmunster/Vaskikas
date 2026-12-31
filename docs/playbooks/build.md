# Building, tests, CI and installers

Read this to add a source file, font or picture, change flags, JUCE or the SDK, add a test, or touch CI or an installer. Commands for every day: [CLAUDE.md](../../CLAUDE.md#build-and-test-linux).

## CMake

- **A new source file** goes into `target_sources` in `CMakeLists.txt`, headers nowhere. A picture or font goes into `VaskikasData` and is reached as `BinaryData::name_ext`; a font also needs its OFL text in `Resources/Fonts/`, in `LICENSE.txt` and on the About page (`PluginEditor.cpp`).
- **Switches:** `VASKIKAS_BUILD_PLUGIN=OFF` (engine and render tests only), `VASKIKAS_BUILD_FL`, `VASKIKAS_BUILD_TESTS`, `JUCE_DIR`.
- **JUCE** is pinned at 8.0.10. A newer one may change the order of the Audio Unit's list, how VST3 hands over MIDI, and what the window looks like: run every test, compare parameter order, look at the three looks and the app, and read its license. It is a step of its own, never beside a feature. The owner decides.
- **The FL SDK** comes from a public archive, pinned by hash in `cmake/FetchFLSDK.cmake`, into `third_party/flsdk/`, which git ignores. Never commit it.
- No network library, browser or usage report is built in (`JUCE_USE_CURL=0` and its neighbors): the product promises that.

## Compiler flags

The plugin is built with JUCE's release flags (`-O3` or `/Ox`, and link-time optimization), tests and bench with `-O2`. **Never relax floating point** (`-ffast-math`, `-Ofast`, `/fp:fast`), for speed or otherwise ([D22](../DECISIONS.md)):

- The compiler then takes for granted that no value is ever "not a number", and removes the checks for it. The safety net is gone: render test 6b fails with it (tried).
- Sums are done in another order. All 401 hashes changed (tried), so nothing can be proven unchanged any more.

`-march=native` or AVX also changes sums and stops older computers. **The `g++` lines of bench and hashes do not read `CMakeLists.txt`:** a flag set there is neither measured nor hashed. Give it by hand on both sides.

## Add a test

| Test | For | How |
| --- | --- | --- |
| `Tests/RenderTests.cpp` | The engine, without JUCE | `if (section ("22", "Title")) { ... check (ok, "what is promised"); }`. It must run alone, so it takes nothing from another section |
| `Tests/MidiTest.cpp` | Processor, state, MIDI, presets | A numbered block with `check` |
| `Tests/FLHostTest.cpp` | The FL plugin as a file, in a stand-in host | The same. It reaches the inside only through the exported functions at the end of `Vaskikas_FL.cpp` |

Do not measure on a factory preset unless the test is about it: use `Tests/TestPresets.jbank`, which never changes, and never edit it. Compare load with several tries. Let a new test fail once, with the fault put back.

## CI

`.github/workflows/build.yml` runs at every push, tags too, on Windows and Mac: build, tests, packages, installers and their tests. A newer push to the same branch cancels the older run. On the Mac there is no FL plugin and no FL host test. `cmake/`, tests and workflow count as "other files" for `tools/release.sh`, so a change there asks for a new build before a release. Changes to CI need the owner's yes.

## Installers

| | Windows | Mac |
| --- | --- | --- |
| Files | `installer/Vaskikas.iss` (Inno Setup) | `installer/mac/`: `build.sh`, `Vaskikas.xml` (pages, choices), two HTML pages |
| Test | `installer/test.ps1` | `installer/mac/test.sh`, with Apple's `auval` |
| Rights | Administrator | One user without a password, or everybody |
| Signed | No: a blue box the first time | Ad hoc, not notarized: Open Anyway |

- They take the finished folder `Vaskikas-<version>-<system>` that the workflow puts together. **A new file has to go into that step, both installers and both tests.** What is missing is not reported otherwise ([T14](../TRAPS.md)).
- Identity stays: `AppId=Vaskikas`, `fi.vaskikas.synth.*`, target folders. A new one would leave the old version installed beside it.
- The Windows installer never closes a program: it asks, since a song may be unsaved. It finds up to 8 FL Studios.
- Both tests refuse to run outside GitHub, since they change the machine. Nobody has tried the installers' looks on a Mac by hand.
- Signing would need a paid certificate or account: the owner's decision.

**Icon and installer pictures:** `tools/look/sign.py` (Blender) makes `icon.png` and `side-250.png`; `tools/make_brand.py` makes every other size and writes over `Resources/Brand/` and `installer/pictures/`.

## A complete answer or change also covers

- Windows, Mac (both processors) and Linux, on which agents work.
- What the packages, `INSTALL` texts and guide say; `LICENSE.txt` for anything new inside.
- Hashes before and after, if anything about the compiler changed.
- Whether `[skip ci]` is right: only for documentation.
- The same file in Pelimanni, whose workflow is the same, and Jousimies.
