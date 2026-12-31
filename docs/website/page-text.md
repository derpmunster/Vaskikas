# Vaskikas: text for the project page

*The home of Vaskikas is eetusalin.fi: anything that says where to find it names the site, and never points to GitHub alone. Where the files themselves are kept does not matter.*

**One line:** Free brass, woodwinds, pipe organ and full orchestra hits for Windows and Mac, made by synthesis alone.

**Short:** Vaskikas is a freeware instrument with nineteen brass and woodwind instruments, eleven sections and a pipe organ. There are no samples in it: every note is made while you play. A synth sits beside the players, and breathes with them for hybrids and pads that neither could make alone. And one key can strike a whole orchestra.

**The name:** *Vaski* is an old Finnish word for copper and brass.

## What it does
- **Nineteen instruments**, from piccolo to tuba. They tongue, slur, breathe, scoop, fall and shake, and the brass takes mutes.
- **Eleven sections**, where the players share out the notes of a chord by themselves.
- **A pipe organ** with sixteen stops, a tremulant and a swell box.
- **Hybrids and pads:** the synth takes its breath from the player, or is blown through a horn.
- **Cinematic hits:** 46 sounds that strike from one key, sixteen of them with a full orchestra: brass, woodwinds, strings, timpani, bass drum and cymbals, each with a level of its own. A tab in the window makes a hit of any other sound.
- **Forgeruns:** 1,308 phrases to play from one key, 108 of them in parts for the players.
- **401 presets**, for scores, trailers, bands, church and club, in a browser that plays each one as you click it.
- **One filter for everybody:** Cutoff darkens and brightens players, organ and synth alike, with five types to choose from.
- **Three looks:** a brassworks at night whose fire answers the pad, and a plain Dark and a plain Light one made to be read easily.
- **Every note for itself:** pitch, pan, volume, Mod X and Mod Y per note in FL Studio's native version; pitch, pressure and slide in every MPE host.

## Formats
FL Studio's own plugin format, VST3 and a standalone app on Windows. VST3, Audio Unit and a standalone app on Mac. Windows 10 or macOS 10.15, 64-bit, or later.

## Price
None. No key, no account, no trial, and it never goes online.

## Downloads of 0.2.1
Each is at `https://github.com/derpmunster/Vaskikas/releases/download/v0.2.1/` and its name:

| File | Size in bytes |
| --- | --- |
| `Vaskikas-0.2.1-Windows-Installer.exe` | 25,970,099 |
| `Vaskikas-0.2.1-Windows.zip` | 24,869,056 |
| `Vaskikas-0.2.1-Mac-Installer.pkg` | 42,703,123 |
| `Vaskikas-0.2.1-Mac.zip` | 42,699,488 |

A download that is linked to GitHub is linked to the file itself, so that one click starts it, never to the release page.

The installers are the main downloads, the zips are for installing by hand. The steps for both, with the warnings Windows and macOS show the first time, are in [the release notes](../RELEASE_NOTES.md), `docs/INSTALL.txt` and `docs/INSTALL-MAC.txt`. The user's guide is `docs/Vaskikas Users Guide.pdf`, the same file that is in the zips.

## Pictures
In `docs/website/pictures`, each 3680 x 1760. The first two are the best ones to begin with.

- `night-shift-2-synth.jpg`: the Synth page, with the fire that answers the pad.
- `night-shift-1-browser.jpg`: the Browser, with all 401 presets.
- `night-shift-5-hits.jpg`: the Synth page with a full orchestra on one key, its groups in the tab Hits.
- `night-shift-3-fx.jpg`: the seven effects.
- `night-shift-4-forgeruns.jpg`: the phrases.
- `dark-1-browser.jpg`, `dark-2-synth.jpg`: the plain dark look.
- `light-1-browser.jpg`, `light-2-synth.jpg`: the plain light look.

The icon is `Resources/Brand/icon.png`.

## Colors of the window
Dark wood `#150e0b` and `#2d1f18`, copper `#713b23` and `#d79a5a`, brass `#d99a3c`, the light of the fire `#ffbc42` and `#ff7d1f`, letters `#f8ecdb`.

## The reel
`Vaskikas-demo-reel.mp3` and `Vaskikas-demo-reel-timings.txt` on the release. Every sound in it is Vaskikas. Its video ends on eetusalin.fi.

## How it is built, facts only
- C++20, JUCE 8, CMake and the FL Studio SDK. Freeware, also for commercial music.
- Every sound is made by synthesis while you play. It never goes online.
- It grew out of Jousimies, and its effects come from TapparSAW.
- On every build, automated tests render its sound on Windows and Mac, and play the FL Studio plugin in a small test host on Windows.
- Nobody has tried the Mac version by hand in a music program yet.
