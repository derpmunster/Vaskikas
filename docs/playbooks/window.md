# The window

Read this to change controls, layout, colors or texts. The rules of the look and their reasons are in [FORGE_LOOK_NOTES](../FORGE_LOOK_NOTES.md).

- **Places** are in units of the 1840 x 880 design, and the window scales as a whole. Controls come from `Source/Plugin/Widgets.h`; an addition looks like its neighbors (`fine (...)` for a value set once).
- **Colors and letter sizes** only in `Source/Plugin/VaskikasLookAndFeel.h`. In Dark and Light words have a contrast of 7 to 1, words that are switched off 4.5 to 1. `contrast.py` checks the palette, not what a page makes of it.
- **Room for a new control:** take a picture of the page first. In the tab Hits both columns of the orchestra are full, and High brass already stands beside the heading. On the Synth page both lower rows are full from edge to edge: Synth, Grains, Filter, Ensemble, Output; and LFO 1 and 2, Modulation, Touch, Trance gate, Forgeruns. For other pages there is no list: the places are the numbers in `SynthPage.cpp`, `InstrumentPanel.cpp`, `EnvelopeEditor.cpp` and `FxPage.cpp`.
- **Moving a control that stands in the Scene's picture** (knobs, frames, the hearth) means its room has to be rendered again with `tools/look/hall.py`, which needs Blender as a Python module (`bpy` 5.3). If you cannot do that, place the control where the picture has nothing, or tell the owner. Before you render:
  - `hall.py` has **its own places**, copied by hand from the pages: `KN` for the Synth page, numbers in the text for the others. Change both.
  - `KN` is cut **by index**: the first 8 are the large knobs, 8 to 20 the players' Tone tab, the rest the row below and the LFOs. An entry in the wrong part, or the slices not moved with it, puts a knob on the wrong boards.
  - The shipped pictures are at **scale 2** (3680 x 1760, the boards 864 x 640). The example in the header has scale 1. Its "four minutes on four cores" was not measured again; four times the pixels take longer.
  - A place on the players' panel is in four pictures: `synth.jpg` and the boards for the other tabs, `TAB=bare`, `blend` and `wind`.
  - Save as JPEG, quality 93, no color subsampling. Dark and Light have no pictures.
- **Texts:** US English, a tool tip of one sentence that says what it does to the sound. Say Forgeruns, never Bowshots; Browser, not Presets; Style, not genre.
- **The Browser** follows TapparSAW's words and pictures (owner, 2026-12-28), and Jousimies and Pelimanni have it too. What plays by itself is read from a preset's settings by `playsOf` in `Source/Plugin/PresetManager.cpp`, never written by hand.
- A moved control may be in the reel's film: look at `SHOTS` in `tools/make_reel_video.py` before that is used again.

## Check

```sh
python3 tools/bench/contrast.py          # "contrast is as it should be"

# Pictures, after a full Linux build in build-all
python3 tools/bench/build_window.py build-all/window build-all
xvfb-run -a -s "-screen 0 2000x1100x24" build-all/window look Dark preset "Concert Horn" on 57 0.8 wait 800 shot synth.png 1
```

The tool takes about three minutes to build. Rebuild `build-all` first if a header changed since: with old objects in it the tool crashed at the start.

Commands for the mouse, keys and menus are at the top of `tools/bench/window.cpp`. Look at all three looks (`look Scene`, `Dark`, `Light`), and at a small window (`size 1104`). The words `VASKIKAS_IN_FL=1` before it show it as in FL Studio.

Then MIDI test and FL host test. The FL host test right-clicks a knob of the Synth page. If it no longer finds one, look first whether that page is open ([TRAPS](../TRAPS.md), T12).

## A complete answer or change also covers

- Three looks, 60 to 150 % size, FL Studio's frame, the app with its title bar and keyboard.
- The host's side: right-click menu, automation that moves the control, a double-click back to the default, typed values, a controller link in the app.
- Dimmed when it has no effect; not told by color alone; a tool tip.
- Drawing cost with a note held (the Scene's fire is the dearest).
- Tests that click at a place, `SHOTS` for the reel, the website's nine pictures, the guide's pictures and words.
- The same page in the relatives. The owner sees pictures before it is released.
