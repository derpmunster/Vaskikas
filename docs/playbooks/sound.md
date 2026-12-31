# The engine: synth, matrix, gate, organ, hybrids, orchestra

Read this to change how something sounds that is not an instrument ([instruments](instruments.md)), an effect ([effects](effects.md)) or a phrase ([phrases](phrases.md)). Read in the code; the recipes were not tried unless it says so.

## Before anything else

**Released sounds stay.** 401 presets and people's songs go through this code, so every change is one of three:

1. **Nothing audible** (cheaper, tidier): every hash is the same with a chord, `phrases` and `keys` ([measure](measure.md)).
2. **Something new,** off by default: a parameter at the very end ([parameters](parameters.md)) and equal hashes.
3. **A fault that is heard:** name the presets that move, by how many dB, and which of the 25 key presets are among them. The owner's ears decide.

**Never make a constant larger that a loop of `createParameterLayout` runs to.** Each step of such a loop is a parameter, so all behind it move: `kOrganStops`, `kNumModSlots`, `kGateMaxSteps`, `kBowLanes`, the 16 colors, `kNumFx`, `kNumFxParams`. Leave the old loop as long as it was, and append the new ones at the very end.

## Where to change what

| What | Where | What to know | Render test |
| --- | --- | --- | --- |
| Synth waves, sub, detune, sections, drift | `EngineA.h`, `PerNoteVoice.h`, `AnalogDrift.h` | Two saws start at random places ([T19](../TRAPS.md)) | 1, 4 |
| Envelopes | `Envelope.h` | The window draws with the same formulas; retriggering starts from the present level | 18 |
| LFO, matrix | `Modulation.h` | Below | 14 |
| Cutoff, types | `ToneFilter.h`, `LadderFilter.h` | Synth, players and organ each have code of their own ([D6](../DECISIONS.md)) | 20 |
| Ensemble, grains | `Ensemble.h`, `Granular.h` | Grains always record; they come after the ensemble | 1, 8 |
| Gate | `TranceGate.h` | `kGatePatterns` only fills the 16 steps when picked in the window: nothing stores its number, so patterns can be added and reordered | 11 |
| Organ | `PipeOrgan.h` | Below | 10c |
| One Breath, Horn, Start From, synth waves for players | `Hybrid.h` | Below | 10d |
| Chords, one shot, Tail | `Hits.h` | A chord is an entry in a full list | 21 |
| Strings, drums, cymbals behind a hit | `Orchestra.h`, `AcousticStrokes.h`, `Bronze.h` | Below | 21 |
| Saturation, limiter | `MasterBus.h` | The limiter looks 1.5 ms ahead; `setLatencySamples` tells VST3 and AU, the FL wrapper has no call for it | 6, 17 |
| Voices | `kNumVoices` in `VaskikasEngine.h` | 32. More of them changes who is cut off in dense songs, and the load | 5, 7, 15 |

## Recipes

**A source or destination in the matrix.** Both lists are full: [choice-lists](choice-lists.md) and the owner's yes. Then: `isGlobalSource` or the voice's `getSourceValues`; `isPerVoiceDest`; `modDestScale`, whose `default` is 0, so a forgotten destination does nothing without an error; the place where it is used; `SRC` and `DST` in `tools/make_presets.py`. A source of one note on a destination for all takes the newest note.

**An organ stop.** A row at the end of `organStops`. The pedal's three are told by `pedal`, not by their place. Its level is a parameter: leave the old loop at 16 and append the new one last. Then `STOP` in `tools/make_presets.py`, the loader of the tests, a place in the panel, the word "sixteen" in the texts. `kPipes` is 288 for all.

**A synth wave that players can blow.** `kMachineToneList` has 8 at places 24 to 31 of Second Instrument, and there is room for 7 more. Add the row, `kMachineTones`, a `case` in `strength` (the present last one is `default`: give it its number first), and `OTHER` in `tools/make_presets.py`. Automation does not move.

**Somebody new in the orchestra.** A level at the end of `OrchestraParams`, 0 by default; count it in `strikes ()` or it stays silent alone; it follows the key's bend (`Orchestra::bend`), Cutoff (`filterOrchestra`), Lead and the call-off of a key that is up in time; add its id to `desks` in render test 21.

**A value that reaches the sound at once** needs a smoother, or it clicks. Work per overtone or per sample shows in the load: [load](load.md).

## A complete answer or change also covers

- Which of the three kinds of change it is, and the proof.
- Players, organ, synth and orchestra: who hears it; MPE and FL slides; phrases; the pad at either end (rule 9).
- 44.1 to 192 kHz, odd block sizes, `reset`, Panic, Stop.
- Both mappings, the control, matrix arcs, guide, release note.
- Jousimies and Pelimanni, which share most of these files ([ARCHITECTURE](../ARCHITECTURE.md#shared-code)).
