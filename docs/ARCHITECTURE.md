# Architecture

The parts, how sound and data flow, and what the parts promise each other. Read it before you change code you do not know. For steps, go to the [playbooks](playbooks/); for reasons, to [DECISIONS](DECISIONS.md).

## Signal path

`Source/DSP/VaskikasEngine.h` is the whole instrument, in plain C++.

```
keys -> phrase player (Bowshots.h, only when on) -> strikeKey: one note, or the chord of a hit (Hits.h)
  -> 32 x PerNoteVoice (synth) -> Ensemble ----------------------------+
  -> WindBand winds (players), or PipeOrgan ---------------------------+-> grains (Granular.h)
  -> behind the players: WindBand woods and heights, Orchestra --------+
  -> trance gate -> tail of a hit (HitHall) -> 7 effects in the user's order -> saturation -> output -> limiter
```

The XY pad blends: X from ensemble to grains, Y from synth to players.

## Where things are

| Path | What |
| --- | --- |
| `Source/DSP/EngineA.h`, `PerNoteVoice.h`, `Envelope.h`, `Modulation.h` | The synth's oscillators, one note, envelopes, LFOs and matrix |
| `Source/DSP/ToneFilter.h`, `LadderFilter.h` | Cutoff and Type: a filter for the synth, a figure for each overtone for players and organ |
| `Source/DSP/WindInstruments.h` | The 19 instruments, `WindId`, mutes |
| `Source/DSP/WindPlayer.h`, `WindDrawn.h` | A player's habits; the tone, overtone by overtone |
| `Source/DSP/WindBand.h` | Who takes which note, sections, note colors, ornaments |
| `Source/DSP/PipeOrgan.h`, `Hybrid.h`, `Chamber.h`, `StagePlaces.h` | Organ; players and synth as one; ring of a large instrument; places on the stage |
| `Source/DSP/Hits.h`, `Orchestra.h`, `AcousticStrokes.h`, `Bronze.h` | Hits; strings, timpani and drum behind the players; string strokes; cymbals |
| `Source/DSP/FxSuite.h`, `FxExtras.h`, `FxParams.h` | TapparSAW's effects (generated); Vaskikas' additions to them; the table of their parameters |
| `Source/Plugin/Parameters.cpp` | Every parameter, in the host's order; `ParameterReader` |
| `Source/Plugin/PluginProcessor.cpp`, `PresetManager.cpp` | JUCE processor, state; banks, favorites, Browser data |
| `Source/Plugin/PluginEditor.cpp` and one file for each page | The window. `SynthPage`, `InstrumentPanel` and `EnvelopeEditor` (with the tab Hits) are the Synth page; `BowshotsPage` is Forgeruns; `PresetsPage` is the Browser |
| `Source/Plugin/VaskikasLookAndFeel.h`, `Widgets.h` | All colors and letter sizes; the controls |
| `Source/FL/Vaskikas_FL.cpp` | FL Studio's native wrapper |
| `Source/Midi/MidiExpressionRouter.h` | MIDI and MPE for VST3, AU and the app |
| `Source/Standalone/StandaloneApp.cpp`, `Source/Plugin/ControllerMap.cpp` | The app; its links from controller knobs to controls |
| `Tests/RenderTests.cpp`, `Tests/MidiTest.cpp`, `Tests/FLHostTest.cpp` | Engine; processor; the FL plugin in a stand-in host |
| `tools/bench/` | Measuring programs, and a way to use and photograph the window |

Pages by number in code (`PageIndex` in `Source/Plugin/PluginEditor.h`): 0 Synth, 1 FX, 2 Forgeruns, 3 Browser. The Browser's tab stands first, and a new window opens on it.

## From a parameter to the sound

1. `Source/Plugin/Parameters.cpp:createParameterLayout` makes the list. Position is the host's number, and the id is what is saved. Values are saved in real units (Hz, seconds, dB).
2. `ParameterReader::read` copies the atomics into `EngineParameters` once per block, and puts back any value that is no number.
3. `VaskikasEngine::setParameters` takes the targets; most continuous ones are smoothed.
4. **`Tests/PresetLoader.h:parametersFromValues` is a second mapping, written by hand,** without JUCE. Render tests, bench and preset leveling use it. A parameter that is missing there is silently ignored by all of them (the 16 `bowF*` settings of Flair are). What a preset leaves out it takes from the engine's structs, not from `Parameters.cpp`, and **15 defaults differ** ([measure](playbooks/measure.md#what-hash_presets-cannot-see)).

## Threads

- **VST3, AU, app:** `processBlock` -> `startBlock` (parameters, transport, requests of the window) -> render, split at every MIDI event -> `finishBlock` (meters).
- **FL Studio:** `Gen_Render` drives the engine directly, in chunks of 256 samples, under its own recursive mutex. FL's own calls (`Voice_Kill`, the mix lock) are made outside that lock, because FL calls back. `Idle_Public` runs on the window's thread and tells FL which parameters moved.
- **Window to audio:** atomics only (`windowKeys`, `tryRequest`, `panicRequested`, `bowDeckRequest`).
- **Presets load on the message thread only.**
- **The engine** has no lock. Call it from the audio thread, or under the lock in FL.

## Notes and keys

Every note has a `NoteKey`. FL's begin at 0x10000000 and phrases' at 0x40000000. Notes of the Browser and the extra notes of a hit's chord are negative. Pitch, pan, volume, brightness and pressure go to one key. What each format does with wheel, pedals and program changes, and the three ways a note starts from the window: [input](playbooks/input.md). In the native FL version all of them come from `FinalLevels` (Mod X is brightness, Mod Y is pressure). **Everywhere else there is no pan or volume per note:** MPE gives pitch, pressure and slide (`MidiExpressionRouter.h`), polyphonic aftertouch gives pressure, and JUCE 8.0.10 drops VST3 note expression before it reaches us. Comments in `PerNoteVoice.h` and the router that speak of VST3 note expression describe a plan. There are 32 voices. When all are busy a new note takes the quietest that is ringing out, else the oldest held.

## Saved state

- The processor's state is APVTS XML with the properties `fxOrder`, `cutoffHome`, `presetName`, `version` and `keyboard`. FL wraps it in a header: magic `VSKI`, 1, size.
- `cutoffHome` is where the preset has Cutoff. While Cutoff stands there, the filter does nothing to players and organ, so older sounds stay the same sample for sample. It is a property, not a parameter; where it is missing, the stored Cutoff counts ([D6](DECISIONS.md)).
- To store something new: [saved-state](playbooks/saved-state.md).
- User files are in `Documents/Vaskikas/`: `Presets/*.preset`, `Packs/*.jbank`, `Favourites.txt`, `Recent.txt`, `Play on click.txt`, `Look.txt`, `Controllers.txt`. Keep the British spelling of `Favourites.txt`: it is released, and users' stars are in it.

## Generated files

Change the source and run the generator. Never edit the result.

| File | Made by |
| --- | --- |
| `Presets/Factory.jbank`, `tools/preset_trims.json` | `tools/make_presets.py` from `tools/preset_list.py` ([presets](playbooks/presets.md)) |
| `Source/DSP/BowshotsLibraryData.h` | `tools/make_bowshots.py`, with `tools/bowshots_parts.py` |
| `Source/DSP/FxSuite.h` | `tools/port_fx.py`; fits TapparSAW's tag `v1.11.0`, not `v1.12.0` or later ([T9](TRAPS.md)) |
| `Source/DSP/WindTones.h`, `WindFits.h`, `OrganTones.h` | `tools/bench/players/tones.py`, `fit.py`, `organ_tones.py`; they need recordings that are not in the repository |
| `Source/DSP/AcousticStrokeTrims.h` | A script that only Jousimies has |
| `Resources/Look/*.jpg` | `tools/look/hall.py` (Blender) |
| `Resources/Brand`, `installer/pictures` | `tools/make_brand.py` from the renders of `tools/look/sign.py` |
| `Reel/` | `tools/make_reel.py`, `tools/make_reel_video.py` |

## Shared code

Compared on 2026-12-31 at `d136171`, product names aside, with Jousimies `f12cd19` and Pelimanni `3a03685`. Compare again before you rely on it: replace the names, then `diff`.

- **The same in all three:** `AnalogDrift`, `Ensemble`, `Envelope`, `Granular`, `Hits`, `LadderFilter`, `MasterBus`, `TranceGate` (all `Source/DSP`), `ControllerMap`, `FxPage.h`, `StandaloneApp`, `Tests/DenormalsOff.h`, `cmake/FetchFLSDK.cmake`, `tools/release.sh`, `load.cpp`, `diff_presets.cpp`, `build_window.py`. In Jousimies also `AcousticStrokeTrims`.
- **Nearly the same in Jousimies:** `AcousticStrokes.h` (`restsFor`, for a hit with a Lead), `Four.h` (two helpers more), `FxSuite.h` (the hooks for a chorus of ours), `FxParams.h` (Smoke), `BowshotsMidi.h`, `StagePlaces.h`, `FxPage.cpp`, `PresetManager` (its lists of categories). Parted further: `FxExtras.h`, `Bowshots.h`, `MidiExpressionRouter`.
- **The same in Pelimanni too:** `Chamber`, `Four`, `FxExtras`, `FxSuite`, `StagePlaces`, `MidiExpressionRouter`, `FxPage`, `KeyboardView`, `tools/port_fx.py`, the build workflow; `FxParams`, but for a comment. A few lines apart: `PerNoteVoice`, `ToneFilter`, `BowshotsMidi`, `PluginProcessor`, `PresetManager`, `Widgets`, the FL wrapper.
- **Different on purpose:** the engine, the parameters, the look; against Jousimies also `PerNoteVoice` and `ToneFilter`.

Which fix is where, and what differs on purpose: [carry-over](playbooks/carry-over.md#who-has-what).
