# The look of the window: a brassworks at night, and two plain looks

> **History, 28 December 2026.** The rules hold. "The Notes part of the Acoustic panel" is the Colors tab of the players here. "Not tried yet: Windows, Mac" is of that day.

The layout and the controls are those of Jousimies 0.6.0. The surfaces are Vaskikas' own. The owner, 28 Dec 2026: "I want classic
brassworks scenes to inspire the look", picked from three moods as "Night shift", with "Make the large knobs background a matte, darker
brass to improve clarity", and then: "let's include dark and light mode variations for the look, that focus on accessibility and clarity".

## The three looks

`Look` in the header, right of Keyboard. The choice is one for the computer (`Documents/Vaskikas/Look.txt`, class `Looks`): it is in no
preset, no project and no parameter, and all windows change at once. A window that hears of another look builds itself anew (`VaskikasEditor::build`),
so no part needs to know how to change its colors.

| Look | What it is |
|---|---|
| Scene | Vaski is an old Finnish word for copper, bronze and brass, and the window is a place where they are worked, at night: a hearth, a bench of old oak, slates in frames, plates of matte brass, knobs that are cast. A rendered picture for each page. |
| Dark | Flat umber. No pictures, no fire: only what is read or turned. |
| Light | The same on paper. |

**Scene.** The rooms are rendered with Blender (`tools/look/hall.py`, all shapes and materials are made there, nothing is taken from anywhere) at twice
the size of the design, and lie in `Resources/Look`. Knobs, frames and the hearth are in the picture where the pages have them: **move a control, and its
room has to be rendered again.** The players' other tabs have boards of their own (`Rooms::boards`). `Rooms` scales a picture once for the size of the
screen. The fire (`Hearth` in `SynthPage.cpp`) is worked out while it burns: it leans to where the sound is, stands tall and golden for the players, low
with the green of burning copper for the synth, and throws sparks for the grains. The pointer of a knob is pale in a dark groove, since its brass can be light or dark.

**Icon and installers.** A brass horn on the same boards, rendered by `tools/look/sign.py`; `tools/make_brand.py` makes all sizes of it and draws the smallest as the flat sign.

**Dark and Light** are for clarity, and `tools/bench/contrast.py` checks them from the code: every word 7 to 1 with all it can stand on, a word that is
switched off 4.5 to 1, a line that means something 3 to 1. What is on is never told by color alone: a lamp is filled when it is on and hollow when it is
off. The accent of Light is a dark orange, since gold on paper cannot be seen. Titles are in the plain face; only the synth's name keeps its lettering.

## The rules

They are written down in `Source/Plugin/VaskikasLookAndFeel.h`, each color, letter size and distance under the name of the job it does
(`Palette`, three rows of it). No other file has a color or a letter size of its own.

- **Letters.** Barlow Semi Condensed in three weights and four sizes: 15 for values, second words and the small knobs, 17 for names, lists and
  buttons, 22 for titles, 40 for the preset. The name Vaskikas is in Uncial Antiqua. In the Scene the preset's name is too, and titles are in Almendra.
  Sentence case, whole words, figures of equal width.
- **Places.** Margins and gaps of 40, columns of 80, the rest on multiples of 8 or 4. A section is a
  line and a title in Dark and Light, and a drawer, a plate or a slate in the Scene.
- **Three ranks.** Eight large knobs for what is turned while playing; small knobs for the parts of the
  instrument; a value over a line for what is set once.
- **Heat is a signal.** Beside the hearth, only what is on or sounds glows.
- **Every state is real.** A lamp stands for a parameter, a meter for a level, a moving line for
  something that plays. What has no effect at the moment is dimmed.
- **Everything answers.** What can be clicked brightens under the mouse and is at least 24 units high.
  The value being dragged is shown large. Shift makes a drag eight times finer, a double-click brings the
  default back, a click on a number types a new one, the wheel moves it a little.
- **Words.** A tool tip says what a control does to the sound, in one sentence. No text explains what
  can be seen.

## What it never does

Pictures made by a machine that draws from words, or taken from stock. Letters nobody can read. Heat on a control that is neither on nor
sounding. Icons for their own sake. Sentences that explain the obvious. Lamps without a state behind them, movement without a sound (but for the fire).

## Where things are

| File | What it draws |
|---|---|
| `VaskikasLookAndFeel.h` | The palettes, the rules, the lamp, the arrows, the name, the horn, the rooms; JUCE's own menus, lists, dialogs, tool tips and the title bar of the standalone app. |
| `Widgets.h`, `.cpp` | The controls every page is made of: knobs, values, choices, lamps, words that are buttons, lists, text fields, and `Page`, which places them. |
| `PluginEditor` | The header, the four pages, About, the computer keyboard, the scaling. |
| `SynthPage`, `InstrumentPanel`, `EnvelopeEditor` | The Synth page. |
| `FxPage`, `BowshotsPage`, `PresetsPage` | The other three. `PresetsPage` is the Browser, which stands first ([BROWSER_NOTES.md](BROWSER_NOTES.md)). |

The window is laid out once, at 1840 x 880, and scaled as a whole (60 to 150 %, 90 % to begin with).

## Looking at it

`tools/bench/window.cpp` uses the window without anybody at the screen: it presses, drags, types, plays
notes and takes pictures of it, menus and tool tips included.

```sh
Xvfb :97 -screen 0 2000x1100x24 &
python3 tools/bench/build_window.py build/window
DISPLAY=:97 build/window look Light preset "Concert Horn" on 57 0.8 wait 800 shot synth.png 2
DISPLAY=:97 build/window click 1470 36 size 1104 wait 300 shot bowshots-60.png 1
```

Two quick tests that say more than a long look: make the picture a quarter of its size, and take the
colour out of it. The preset, the instrument and the main knobs must still be the first things there.

## What was checked

- 28 Dec 2026: pictures of the four pages in all three looks, of the players' other tabs, the keyboard, the header of the standalone app, the menu, and the window at half
  size. MIDI test and FL host test pass with the window in it. `contrast.py` finds nothing in Dark or Light.
- Drawing with a note held, in a bench built with -O1 on a busy cloud computer: Scene 8 % of a core (the fire), Dark 0.5 %.
- Not tried yet: Windows, Mac, and a window that is moved between screens of different sharpness.

## The one set of colours that is not the panel's own

The Notes part of the Acoustic panel shows the sixteen note colours of a piano roll, so that a
colour there can be found here (`Colours::note` in `VaskikasLookAndFeel.h`). They are a likeness of
FL Studio's stock note colours, sixteen pale hues around the wheel from its green: FL Studio keeps its
palette with its theme, lets the user change it, and gives a plugin no way to ask for it. They are
small swatches beside a number, never a fill, a text or a state: what is on or sounding stays hot.

## Traps

- JUCE's look-and-feel has colours of its own left in it (the buttons of a window's title bar, its
  frame). Look at the standalone app too, not only at the plugin.
- Barlow has no arrows and no signs for sharp and flat. Draw them, or use words.
- A combo box prints its "nothing chosen" text at half strength whatever colour it is given.
- A hairline of one unit vanishes at 60 %. Lines are 1.5 units.
- The picture tool has to put the window on the desktop, or its timers do not run and nothing moves.
