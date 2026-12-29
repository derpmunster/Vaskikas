# Vaskikas

Freeware brass, woodwinds and pipe organ, with a synth side for hybrids and pads: native FL Studio plugin, VST3, Audio Unit and standalone app for Windows and Mac. JUCE 8.0.10, CMake, C++20. 100% synthesis, no samples. No DRM, activation, network access or telemetry, ever. It began as a copy of Jousimies (`docs/ORIGIN.md`): the two share no files, and a fix to code that both have is carried over by hand.

## Where things are
- `Source/DSP/` the engine, plain C++20 with no JUCE, so any wrapper can use it. Every note is addressed by its own `NoteKey`; there is no global pitch-bend path (a hard requirement). `EngineA.h` is the synth, `PerNoteVoice.h` one note, `VaskikasEngine.h` all of it.
- The players: `WindInstruments.h` (nineteen instruments and mutes), `WindFits.h` and `WindTones.h` (figures of their sound), `WindDrawn.h` (the tone), `WindPlayer.h` (one player), `WindBand.h` (who takes which note, note colors, sections). `PipeOrgan.h` and `OrganTones.h` the organ, `Hybrid.h` players and synth as one. Notes and figures: `docs/WIND_NOTES.md`.
- `Source/DSP/Hits.h` a chord on a key, one shot, tail; `Orchestra.h` who strikes behind the players (strings with `AcousticStrokes.h` of Jousimies, cymbals with `Bronze.h` of NiilBongo, both copies; the woodwinds are a second `WindBand`). Tab Hits in `EnvelopeEditor`. Keys struck within 60 ms are one blow of one orchestra: the first key has all of its players, the others share (`strikeKey`). Its load is measured with the `blow` mode of the bench, never as an average. Notes: `docs/HITS_NOTES.md`. New presets: `make_presets.py Presets --last N` levels only the newest N.
- `Source/DSP/ToneFilter.h` Cutoff and Type: for the synth a filter, for players and organ a figure per overtone. At home (where the preset has Cutoff, `cutoffHome`) it rests, and every sample stays what it was. Notes: `docs/FILTER_NOTES.md`.
- `Source/DSP/StagePlaces.h` the places of players on a stage, `Four.h` four numbers at once: for the sections of players. `Chamber.h` the ring of a large instrument (`windChamber`).
- `Source/Plugin/` the JUCE processor, parameters, presets and the four-page window (Browser / Synth / FX / Forgeruns). `VaskikasLookAndFeel.h` is the sheet of rules it is drawn by, `Widgets` the controls every page is made of, `KeyboardView` the keyboard under the pages, then one file per page. Every place is given in units of the 1840 x 880 design.
- The Browser (`PresetsPage`, page 3 in the code though its tab stands first) follows TapparSAW's (its `Panel.cpp` and `engine/Browse.h`); the three keep the same words and pictures. What a preset does by itself (`Plays` in `PresetManager.h`: gate, filter pattern, phrase) is read from its settings by `playsOf`, never written by hand, so the user's own presets are marked too. A click plays the sound through `tryKeys`, whose notes end by themselves, at Stop and at Panic, and never start while the song plays. A new window opens on the Browser, one opened again where it was left (`getWindowPage`). Notes: `docs/BROWSER_NOTES.md`.
- `Source/FL/Vaskikas_FL.cpp` the native FL Studio wrapper (Image-Line FL SDK): FL voices -> engine NoteKeys, FL's FinalLevels -> per-note bend, pan, volume, Mod X (brightness), Mod Y (pressure).
- `Source/Standalone/StandaloneApp.cpp` the standalone app; `Source/Plugin/ControllerMap` links the knobs of a MIDI controller to controls there. Notes: `docs/V11_KEYBOARD_NOTES.md`.
- **Forgeruns** (the phrases) are what Jousimies calls Bowshots. Everything a user can read says Forgeruns; files, classes and parameter ids keep the old name, so that a fix can be carried over between the two.
- `Source/DSP/FxSuite.h`, `Bowshots*.h` contain code from TapparSAW (MIT, notice in LICENSE.txt). `tools/port_fx.py` regenerates FxSuite.h: never edit it by hand, additions go in `FxExtras.h`.
- `Tests/RenderTests.cpp` headless DSP tests (`VaskikasRenderTests <dir> 12 16` runs only those sections, so several can run at once); `Tests/FLHostTest.cpp` a stand-in FL host with a ten-minute soak at its end (`VASKIKAS_SOAK_MINUTES=1` shortens it); `Tests/MidiTest.cpp` plays MIDI into the processor and gives it what can go wrong there.
- `Tests/TestPresets.jbank` the presets the tests measure on. Leave it alone, so voicing never moves a test. `Presets/Factory.jbank` is written by `tools/make_presets.py` from the lines in `tools/preset_list.py`: never edit it by hand.
- `tools/make_bowshots.py` writes `Source/DSP/BowshotsLibraryData.h`; the phrases in parts for the players are in `tools/bowshots_parts.py`. Phrases are stored by number: once a build is out, only append.
- `tools/bench/` measures the engine without a host and takes pictures of the window; its README lists the traps. Measure load only with denormal numbers off (`Tests/DenormalsOff.h`), as the plugin runs.
- `tools/make_reel.py` + `tools/render_reel.cpp` make the demo reel (its music is written there), `tools/make_reel_video.py` + `tools/bench/film.cpp` the video of it: the plugin's own window, filmed frame by frame. `SHOTS` says what the camera shows, in places of the 1840 x 880 design: look at them again when a control has moved. The owner approves a reel before it is used anywhere: `Reel/` holds the approved one (MP3, timings, video), and `tools/release.sh` puts it on every release.
- `docs/website/` what the owner's site takes for the page of Vaskikas: text, facts, pictures. Bring it up to date with every release; the site's daily update reads it from main.
- `installer/` the Windows installer (Inno Setup) and `installer/mac/` the Mac one, each with a test that runs on GitHub's machines.

## Rules that must hold
- Parameters, choice lists and the `FxParam` enum are settled since 0.1.0: new entries at the end only, since FL Studio stores automation by position.
- A value that is no number (NaN, infinity) must never get into a parameter or the engine. Text becomes a value only through `typedNumber` (`Parameters.cpp`) and the two loaders, and `ParameterReader::read` puts back what a host sends past them (MIDI test 2). A new way in needs the same guard.
- With the synth side at nothing, the acoustic sound has no trace of it.
- The FL SDK headers are Image-Line's: fetched by `cmake/FetchFLSDK.cmake`, never committed.
- Only MIT / BSD / JUCE-licence-compatible code (fonts: SIL OFL). Keep LICENSE.txt's third-party list current.
- Look (`docs/FORGE_LOOK_NOTES.md`): three of them, picked in the header: Scene (a brassworks at night, rendered rooms in `Resources/Look`), Dark and Light (flat, checked by `tools/bench/contrast.py`). No color or letter size outside `VaskikasLookAndFeel.h`. Knobs are part of the rooms' pictures: move a control, and `tools/look/hall.py` has to render its room again.
- Text that anybody reads is in US English.
- The home of the plugin is the owner's site, eetusalin.fi: anything made for it (guide, page, reel, texts) that says where to find it names the site, and never points to GitHub alone. An address inside a reel is always the site's. Where the files themselves are kept does not matter, nor what is linked beside a reel.
- The repository is public: no secrets or personal details. Recordings are measured, never committed.
- Every build the owner gets has Windows, Mac and the standalone app, and an installer for both systems. Nothing is released without the owner's yes.
- A new version number goes into `CMakeLists.txt`, `kVersionString` (`PluginProcessor.h`), `docs/INSTALL.txt`, `docs/INSTALL-MAC.txt`, `docs/RELEASE_NOTES.md` and `README.md`.

## Quick checks (Linux)
```
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DJUCE_DIR=/path/to/JUCE
cmake --build build
./build/VaskikasRenderTests /tmp/renders
./build/VaskikasMidiTest
xvfb-run ./build/VaskikasFLHostTest build/fl/Vaskikas/Vaskikas_x64.so
```
