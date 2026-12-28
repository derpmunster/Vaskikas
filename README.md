# Vaskikas

**Freeware brass, woodwinds and pipe organ**, played by synthesis alone, with a synth side for
hybrids and pads. No samples, no DRM, no activation, no telemetry. It works offline forever.

> *Vaski* is an old Finnish word for copper and brass.

Status: **0.1.0, in the making**. There is nothing to download yet. The synth side, the effects, the trance
gate and the phrase page work; the players are being built.

Vaskikas grew out of [Jousimies](https://github.com/derpmunster/Jousimies), an instrument for strings and
choirs ([docs/ORIGIN.md](docs/ORIGIN.md)). The two can be installed side by side.

## Building

```
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
```

JUCE 8.0.10 is fetched by CMake, or taken from `-DJUCE_DIR=...`. The FL Studio SDK headers are fetched too and
are not part of this repository. [CLAUDE.md](CLAUDE.md) says where everything is.

## Licence

Freeware. See [LICENSE.txt](LICENSE.txt), which lists the third-party code.
