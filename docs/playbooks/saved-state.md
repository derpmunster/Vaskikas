# Projects, preset files, packs, and the user's files

Read this to store something new, change how sounds are loaded or saved, or explain what a song or a file keeps. Factory presets: [presets](presets.md).

## Who keeps what

| Kept by | What | Where in the code |
| --- | --- | --- |
| Project (all formats) | Every parameter in real units by id; `fxOrder`, `cutoffHome`, `keyboard`; `presetName` and `version` | `getStateInformation`, `setStateInformation` in `Source/Plugin/PluginProcessor.cpp`; FL's header in `SaveRestoreState` |
| Preset, pack | The same parameters, `fxOrder`, `cutoffHome`, its name and tags | `createPresetXml`, `loadPresetFromXml` in `Source/Plugin/PresetManager.cpp` |
| Computer (`Documents/Vaskikas/`) | Look, Play on click, favorites, Recent, links of controllers | `Looks`, `PresetsPage`, `PresetManager`, `ControllerMap` |
| The app's own settings | Audio device, switched-off MIDI inputs, the last sound | JUCE; `Source/Standalone/StandaloneApp.cpp` |

`presetName` and `version` are written and never read: a song's sound does not depend on a preset's name, and a project loads its values, not a preset. (It also means that the window cannot name the preset of a reopened song: STATUS, known faults.)

## Store something new

1. Decide whose it is. What is heard belongs to project **and** preset; what the window looks like to the computer; what is wanted for one song to the project (as `keyboard`).
2. If a host should automate it, it is a parameter ([parameters](parameters.md)). Otherwise a property of `apvts.state`, as `fxOrder`: a name that never changes, set in the constructor, read into an atomic for the audio thread by `valueTreePropertyChanged` and `setStateInformation`, written and read by both preset functions.
3. **A file without it must sound as before.** Say what its absence means, as `cutoffHome` does. A value out of range or no number falls back to that.
4. `Tests/PresetLoader.h` reads presets by itself: `fxOrderOf` is the pattern. `cutoffHome` it takes from the parameters.
5. In FL a property change marks the project as changed (`dirty`). Nothing else is needed there.

**Never change** the root names `VaskikasState`, `VaskikasPreset`, `VaskikasBank`, the magic `VSKI`, or a file name in the user's folder. An older version ignores what it does not know, and saves the project without it.

## Files

- A user preset is found by its **file name**, and its key is `User/<name>`; a pack is named by the bank's `name`. Two packs of one name share their favorites.
- Saving under a name that exists writes over that file. Deleting goes to the trash if there is one. Factory and pack presets cannot be changed or deleted from the window.
- `refresh` reads the folders again: at the start, after saving, deleting and importing, and whenever the Browser is opened.
- `importPack` copies the bank into `Packs/`, over one with the same file name.
- User text goes through JUCE's XML and `File::createLegalFileName`. Everything here runs on the message thread.

## Check

MIDI test 2 (damaged projects and sounds) and its last part (home of Cutoff), FL host test 6. By hand: save in the released version, open in the new one, and the other way round.

## A complete answer or change also covers

- Old projects, old presets, packs; a newer project in an older version.
- FL Studio, VST3, AU and the app, which keeps its last sound at quitting.
- The installers leave the user's folder alone, and their tests check that.
- Two windows open at once: `Recent.txt` is read again before it is written, `Favourites.txt` is not.
