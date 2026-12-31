# Notes, pitch, controllers, and the app

Read this to change how notes or MIDI get in, the keyboard in the window, the Browser's sample note, or the standalone app. Read in the code on 2026-12-31. JUCE's part was read in 8.0.15, not in the 8.0.10 that is built. What FL Studio does by itself is assumed where marked.

## What each format does with what comes in

| | FL Studio's own version | VST3, Audio Unit, app |
| --- | --- | --- |
| Way in | `TriggerVoice`, `Voice_Release` and `MIDIIn` in `Source/FL/Vaskikas_FL.cpp` | `processBlock` -> `handleMidi` -> `Source/Midi/MidiExpressionRouter.h` |
| Pitch wheel | Not read. Channel Pitch, slides and bends come with each note's `FinalLevels.Pitch`; that FL's wheel moves Channel Pitch is assumed | MPE on (default): on channel 1 all notes, on 2 to 16 that channel's note. MPE off: all notes of its channel |
| Pressure, brightness | Mod Y, Mod X | Channel or key pressure; CC 74 |
| Pan, volume of a note | Yes | No |
| Release velocity | Yes | Yes |
| Mod wheel (CC 1), breath (CC 2) | Through `MIDIIn` to the same router | Router: `setModWheel`, `setBreath` |
| Sustain (CC 64) | FL's own; `MIDIIn` drops 64 and everything from 120 up | JUCE's `MPEInstrument` |
| Program change | Not read | A MIDI message does nothing. VST3 hosts and Audio Unit hosts have the presets as programs, and call `setCurrentProgram` |
| Tempo | `FPE_Tempo`; the place in the song only while it plays | The host's; 120 where there is none, as in the app |

**A preset is loaded on the message thread only:** `loadPreset` sets hundreds of parameters and tells the window. So a program change by MIDI would have to leave its number in an atomic, and a timer would load it. Factory presets are numbered by their place in the bank, packs and the user's own come behind them.

**What follows a key's pitch:** its note, all notes of its chord, the orchestra behind a hit, and a phrase, which follows the lowest key held (`forKey`, `forStruck` in `Source/DSP/VaskikasEngine.h`). The Browser's own note follows nothing.

**A new controller:** a line in `MidiExpressionRouter::handle` and a setter in the engine; FL's version gets it by the same line. Check that JUCE does not use the number (64, 66, 70, 74, 102, 106), that users may have it linked in the app, and that nothing changes until the first message comes. Jousimies reads CC 11, Vaskikas CC 2: on purpose.

## Three ways a note starts from the window

| | Keyboard under the pages, in FL | The same elsewhere, and the letters in the app | The Browser's note |
| --- | --- | --- | --- |
| Call | `pressKey` -> `playThroughHost` -> `FHD_NoteOnOff`; the note comes back as a voice | `pressKey` -> `windowKeys`, played by `playWindowKeys` in the next block | `tryKeys` -> `tryRequest` -> the engine's own `tryKeys` |
| Why so | FL can record it, and wakes a plugin that sleeps | An atomic word counts presses, so a click shorter than a block is still heard, and nothing piles up while no block comes | No host may see or record it |
| Hardness | 25 to 100 % by the place on the key | The same; letters 80 % | 80 % |
| Ends | At key up | At key up; letters also when the window loses the keyboard | After its beats, on Stop or Panic, or when the song starts |
| Host's part | Assumed: velocity 0 to 127, waking, recording. Tried with the stand-in host only | None: the host does not learn of it | None |

They share `strikeKey` and the phrase player, so chords, hits and phrases work in all three, and the keyboard lights what sounds. With a key held or the song playing the Browser stays silent (`hear` in `Source/Plugin/PresetsPage.cpp`). Reasons: [D21](../DECISIONS.md). History: [V11_KEYBOARD_NOTES](../V11_KEYBOARD_NOTES.md).

## The standalone app

`Source/Standalone/StandaloneApp.cpp` is JUCE's window with a player of ours that opens every MIDI input as it is plugged in. What the user switched off is kept in JUCE's settings file, by the device's identifier. The computer's letters are `kPcKeys` in `Source/Plugin/PluginEditor.cpp`; `;` and `/` are left out because on Finnish and German keyboards they are Shift with a note key.

**Links** (right-click, Link to controller) are `Source/Plugin/ControllerMap.cpp`: `takes` runs on the audio thread and only stores the value, `deliver` moves the parameters 60 times a second. One line of `Controllers.txt` is channel, controller, parameter id, so a renamed id would lose the link. A linked controller does nothing else. `canBeLinked` names those that cannot be.

## Check

MIDI test (1: MPE; 3: keyboard; 4: links; 5: Browser), FL host test (1 to 5 notes, 7b keyboard), render tests 2 and 3. Pictures of the app: `VASKIKAS_APP=1` before the picture tool ([window](window.md)). None of this replaces a try with real FL Studio or a real controller: nobody has made one.

## A complete answer or change also covers

- All four formats, MPE on and off, FL's version without MIDI notes.
- Keys that hang: Panic, Stop, a closed window, a lost keyboard.
- Values that are no number (rule 6), and no work for the message thread done in the audio thread.
- `INSTALL` texts, guide and release note; the relatives, which have the same router and keyboard.
