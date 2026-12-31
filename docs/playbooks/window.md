# The window

Read this to change controls, layout, colors or texts. The rules of the look and their reasons are in [FORGE_LOOK_NOTES](../FORGE_LOOK_NOTES.md).

- **Places** are in units of the 1840 x 880 design, and the window scales as a whole. Controls come from `Source/Plugin/Widgets.h`; an addition looks like its neighbors (`fine (...)` for a value set once).
- **Colors and letter sizes** only in `Source/Plugin/VaskikasLookAndFeel.h`. Every word must be readable in Dark and Light: 7 to 1.
- **Moving a control that stands in the Scene's picture** (knobs, frames, the hearth) means its room has to be rendered again with `tools/look/hall.py`, which needs Blender as a Python module (`bpy` 5.3), about four minutes on four cores. If you cannot do that, place the control where the picture has nothing, or tell the owner.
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

The tool takes about three minutes to build. Rebuild `build-all` first if a header changed since: with old objects in it the tool crashes at the start.

Commands for the mouse, keys and menus are at the top of `tools/bench/window.cpp`. Look at all three looks (`look Scene`, `Dark`, `Light`), and at a small window (`size 1104`). The words `VASKIKAS_IN_FL=1` before it show it as in FL Studio.

Then MIDI test and FL host test. The FL host test clicks a knob of the Synth page: a test that no longer finds it usually means the wrong page is open ([TRAPS](../TRAPS.md), T12).
