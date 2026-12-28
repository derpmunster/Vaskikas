# The look of the window: a forge

The layout, the letters and the controls are those of Jousimies 0.6.0, made to look as if a graphic designer
and an interface designer had made it. The surfaces are Vaskikas' own. The owner, 28 Dec 2026: "Let's make the
Vaskikas look and feel more reminiscient of a copper/bronze/brass forgeworks". Before that it was a flat navy panel.

## The idea

Vaski is an old Finnish word for copper, bronze and brass, and the window is a place where they are worked.
The panel is hammered bronze, the header a plate of copper, the knobs are turned brass, graphs and lists are
sunk into soot. What is on, or sounding, is metal out of the fire. A musician who opens it should still find
the preset, the instrument and the main knobs within three seconds.

## The rules

They are written down in `Source/Plugin/VaskikasLookAndFeel.h`, each color, letter size and distance
under the name of the job it does. No other file has a color or a letter size of its own.

| Color | Job |
|---|---|
| bronze #2d1f18 | the panel, hammered (`Metal::hammer`), with a breath of patina here and there |
| copper #713b23 | the plate of the header |
| brass #d79a5a | the faces of the knobs (`Metal::turned`), the lines over sections, the name |
| soot #150e0b | under graphs, lists and choices (`sunk`: shade above, light below) |
| patina #245a50 | what is shown or picked, and what the mouse points at |
| cream #f8ecdb | everything printed |
| pale brass #d8bd9e | values and second words |
| heat, #b8330f to #ff7d1f to #ffbc42 to #ffedb5 | **only** what is on, or sounding: lamps, meters, the fire in the pad, under curves |
| red #f0341f | **only** what calls for care: too loud, delete, panic, close |

- **Surfaces.** The sheet and the knobs are worked out once, when the first window opens, and kept as
  pictures: the sheet at the size it has on the screen, so that drawing it is copying. The marks of the hammer
  lie low (15 % of the panel's own light) so that small words stand clear on them.
- **The hearth.** The fire in the pad is where the sound is, and follows it when modulation moves it.
- **Letters.** One typeface, Barlow Semi Condensed, in three weights and four sizes: 15 for values, second
  words and the small knobs, 17 for names, lists and buttons, 22 for titles, 40 for the preset. Sentence
  case, whole words, figures of equal width. The name Vaskikas is drawn, not set.
- **Places.** Margins and gaps of 40, columns of 80, the rest on multiples of 8 or 4. A section is a
  brass line and a title; nothing has a frame around it. What belongs together stands together, and the
  space between does the work a box would.
- **Three ranks.** Eight large knobs for what is turned while playing; small knobs for the parts of the
  instrument; a value over a line for what is set once.
- **Heat is a signal.** The metal of the panel is brown and dull, so the lamps that are on, and the notes
  that sound, are what the eye finds.
- **Every state is real.** A lamp stands for a parameter, a meter for a level, a moving line for
  something that plays. What has no effect at the moment is dimmed.
- **Everything answers.** What can be clicked brightens under the mouse and is at least 24 units high.
  The value being dragged is shown large. Shift makes a drag eight times finer, a double-click brings the
  default back, a click on a number types a new one, the wheel moves it a little.
- **Words.** A tool tip says what a control does to the sound, in one sentence. No text explains what
  can be seen.

## What it never does

Frames round everything, cards within cards, one corner radius for all. Rivets, screws, cogs, pipes and
sparks as ornament: the metal is in the surfaces, not in pictures of machines. Heat on anything that is
neither on nor sounding. Small spaced capitals over sections, "steampunk" lettering, icons for their own sake.
Sentences that explain the obvious. Lamps without a state behind them, movement without a sound.

## Where things are

| File | What it draws |
|---|---|
| `VaskikasLookAndFeel.h` | The rules, the lamp, the arrows, the name, the horn, the metal; JUCE's own menus, lists, dialogs, tool tips and the title bar of the standalone app. |
| `Widgets.h`, `.cpp` | The controls every page is made of: knobs, values, choices, lamps, words that are buttons, lists, text fields, and `Page`, which places them. |
| `PluginEditor` | The header, the four pages, About, the computer keyboard, the scaling. |
| `SynthPage`, `InstrumentPanel`, `EnvelopeEditor` | The Synth page. |
| `FxPage`, `BowshotsPage`, `PresetsPage` | The other three. |

The window is laid out once, at 1840 x 880, and scaled as a whole (60 to 150 %, 90 % to begin with).

## Looking at it

`tools/bench/window.cpp` uses the window without anybody at the screen: it presses, drags, types, plays
notes and takes pictures of it, menus and tool tips included.

```sh
Xvfb :97 -screen 0 2000x1100x24 &
python3 tools/bench/build_window.py build/window
DISPLAY=:97 build/window preset "Concert Horn" on 57 0.8 wait 800 shot synth.png 2
DISPLAY=:97 build/window click 1355 36 size 1104 wait 300 shot bowshots-60.png 1
```

Two quick tests that say more than a long look: make the picture a quarter of its size, and take the
colour out of it. The preset, the instrument and the main knobs must still be the first things there.

## What was checked

All four pages, the keyboard and dimmed parts in pictures; the MIDI test and the FL host test. Drawing takes
0.6 % of a core of a slow server on the Synth page with a note held (`load` of `window.cpp`).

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
