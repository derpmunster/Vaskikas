# Vaskikas

**Freeware brass, woodwinds and pipe organ**, played by synthesis alone, with a synth side for
hybrids and pads. No samples, no DRM, no activation, no telemetry. It works offline forever.

> *Vaski* is an old Finnish word for copper and brass.

Home and downloads: **[eetusalin.fi/projects/vaskikas](https://eetusalin.fi/projects/vaskikas/)**

Status: **version 0.2.2**. Installers and zips for Windows and Mac are on [its page](https://eetusalin.fi/projects/vaskikas/); how to play it is in the [user's guide](docs/Vaskikas%20Users%20Guide.pdf).

- **Nineteen instruments**, piccolo to tuba, and eleven sections. They tongue, slur, breathe, scoop, fall, shake and use mutes;
  the color of a note says how it is played.
- **A pipe organ** with sixteen stops on one wind supply, a tremulant and a swell box.
- **Cinematic hits**: one key strikes a whole orchestra, brass in front of woodwinds, strings, timpani, bass drum and cymbals. The tab
  Hits on the Synth page makes a hit of any sound.
- **Hybrids**: the synth breathes with the player, is blown through a horn, or takes over where the tongue leaves off.
- **401 presets**, and **1,308 phrases** on the Forgeruns page, 108 of them in parts for the players. Fifteen presets, the Forges, have one switched on: hold one key.
- **One filter for everybody**: Cutoff darkens and brightens players, organ and synth, with five types to choose from (low-pass with 24 or 12 dB, band-pass, high-pass, notch).
- **Three looks**: a brassworks at night whose fire answers the pad, and a plain Dark and a plain Light one made to be read easily.
- Every note bends, swells and slides by itself: in FL Studio, with the native plugin, per-note pitch, pan, volume, Mod X and Mod Y; in any MPE host per-note pitch, pressure and slide.
- Windows: FL Studio's own plugin format, VST3 and a standalone app. macOS: VST3, Audio Unit and a standalone app.

Vaskikas grew out of [Jousimies](https://eetusalin.fi/projects/jousimies/), an instrument for strings and
choirs ([docs/ORIGIN.md](docs/ORIGIN.md)). The two can be installed side by side.

## Building

```
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
```

JUCE 8.0.10 is fetched by CMake, or taken from `-DJUCE_DIR=...`. The FL Studio SDK headers are fetched too and
are not part of this repository. [CLAUDE.md](CLAUDE.md) says where everything is.

## License

Freeware. See [LICENSE.txt](LICENSE.txt), which lists the third-party code.
