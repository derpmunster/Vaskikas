Vaskikas is a freeware instrument with nineteen brass and woodwind instruments, eleven sections and a pipe organ. A synth sits beside the players, and breathes with them for hybrids and pads that neither could make alone. Everything is synthesis, there are no samples. No activation, no account, and it never goes online.

The home of Vaskikas is [eetusalin.fi](https://eetusalin.fi).

## Download and install

- **Windows, the quick way:** `Vaskikas-0.2.2-Windows-Installer.exe`. It finds your FL Studio and puts in the FL Studio plugin, the VST3 plugin and the standalone app, whichever you want. Close FL Studio first. Vaskikas is not signed by a company, so Windows may show a blue box the first time: click More info, then Run anyway. A virus scanner may look at it for a minute before it starts.
- **Windows, by hand:** `Vaskikas-0.2.2-Windows.zip`. Nothing has to be installed and the app runs from anywhere, also from a USB stick.
- **Mac, the quick way:** `Vaskikas-0.2.2-Mac-Installer.pkg`, for Intel and Apple Silicon: the VST3 plugin, the Audio Unit and the standalone app, whichever you want, for everybody on the Mac or only for you. macOS stops it the first time, because Vaskikas is not sold through Apple: click Done, open System Settings > Privacy & Security, scroll down and click Open Anyway. What it has put in opens without a question.
- **Mac, by hand:** `Vaskikas-0.2.2-Mac.zip`, with the same three.

The user's guide, `Vaskikas Users Guide.pdf`, comes with all four, and `INSTALL.txt` in the zips has the steps. On Windows by hand, in short:

- **FL Studio (recommended there):** copy the folder `FL Studio\Vaskikas` into `...\Image-Line\FL Studio <version>\Plugins\Fruity\Generators\`, then scan for plugins. Only this native version gets FL Studio's slide notes and per-note pitch, pan, volume, Mod X and Mod Y.
- **VST3:** copy `VST3\Vaskikas.vst3` to `C:\Program Files\Common Files\VST3\`.
- **Standalone:** run `Standalone\Vaskikas.exe`. It can be played from the computer keyboard.

The Mac version is built and tested automatically, but nobody has tried it by hand in a music program yet.

## New in 0.2.2

- **Cutoff closes every preset.** In 277 of the 401 presets, turning Cutoff down did not darken the players until the song had been saved and opened again. Now it does at once.

Nothing else has changed: presets sound as they did until you turn Cutoff, and saved songs sound as they did.

## New in 0.2.1

- **To piano roll** in FL Studio gives every note its volume. In 0.2.0 the notes arrived with a volume of 0, so nothing was heard.

Nothing else has changed: songs and presets sound as they did.

## New in 0.2.0

- **The full orchestra on one key.** Brass in front, and behind it woodwinds, strings, timpani, bass drum and cymbals, each with a level of its own. Sixteen presets: chords for the concert hall, trailer hits with a synth edge, dark clusters, the sampled orchestra hit of the 80s and 90s built anew without a sample, and hits with a roll that leads up to them.
- **Thirty more hits** of brass, woodwinds and organ, in the new category **Cinematic Hits**: jabs, hammers, stings, swells, rips and falls. That makes 401 presets.
- **A tab Hits** beside the envelopes on the Synth page, for every sound: **One key strikes** puts octaves, a fifth, a minor or major chord or a cluster on each key, and all of its notes follow the bend of the key. **One shot** makes the sound end by itself, after Attack and Decay. **Tail** is a hall of its own behind the hit. The orchestra's levels are beside them, with **Weight** for fuller lows, **Top** for violins and woodwinds over the brass, **Strings left**, and **Players** for how loud the brass is among them. **Hit on the beat** lets a hit with a Lead land on a beat of the song at any tempo, and with **Tremolo** the strings tremble on the way there. **Held strings** keeps violins and violas playing after the blow. **High brass** adds trumpets and horns up to an octave over the chord.
- **Players no longer vanish under the synth when Cutoff closes,** in sounds that mix the two. With Cutoff where the preset has it, everything sounds as before.

Songs and presets made with 0.1.0 sound as they did.

## What was in 0.1.0

- **Nineteen instruments, eleven sections:** piccolo to tuba. They tongue, slur, breathe, scoop, fall and shake, and the brass takes mutes. The color of a note says how it is played.
- **A pipe organ** with sixteen stops on one wind supply, a tremulant and a swell box.
- **Hybrids and pads:** the synth takes its breath from the player, is blown through a horn, or goes on where the tongue leaves off.
- **355 presets**, in a Browser that lists them from A to Z and plays each one as you click it. Small pictures mark those that play by themselves.
- **Forgeruns:** 1,308 phrases to play from one key, 108 of them in parts for the players: classical, film, jazz, soul, gospel, folk, pop, hip-hop, house, trance, drum and bass, jungle and ambient. Every preset has one that suits it. Fifteen presets, the Forges, have theirs switched on: hold one key and the whole band plays.
- **One filter for everybody:** Cutoff darkens and brightens players, organ and synth, with five types to choose from: low-pass with 24 or 12 dB, band-pass, high-pass and notch.
- **Seven effects** in any order, among them Smoke, a chorus type of its own: a small, late room heard from an old record.
- **Three looks**, under Look in the header: a brassworks at night whose fire answers the pad, and a plain Dark and a plain Light one made to be read easily.
- **Every note for itself:** pitch, pan, volume, Mod X and Mod Y per note in FL Studio's native version; pitch, pressure and slide in every MPE host.
