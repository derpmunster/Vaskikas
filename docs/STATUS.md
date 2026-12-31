# Status

What is released, what is open and what waits for the owner. As of 2026-12-31.

## Where things stand

- **Released:** 0.1.0 and 0.2.0, both on 2026-12-29. Check: `git tag` after `git fetch --tags`, or `gh api repos/derpmunster/Vaskikas/releases --jq '.[].tag_name'` (`gh release list` is refused in some agent sessions).
- **Version in the code:** `project (Vaskikas VERSION ...)` in `CMakeLists.txt`.
- **`main` is ahead of the release without a new version number.** Since `v0.2.0` it has a fix: To piano roll in FL Studio wrote notes with volume 0 (`ee450e6`). So the packages a build of `main` makes have the same names as the released files, and other content. See `git log v0.2.0..main`.
- **Work goes on in `main`.** The four `claude/*` branches hold nothing new.

## Waits for the owner

| | Question | Recommendation | Blocks |
| --- | --- | --- | --- |
| Q1 | Release the piano roll fix as 0.2.1 now, or with the next features? | Now: the button is useless in the released version | The next release |
| Q2 | Where is the source of the user's guide? The PDF was exported from Claude Docs; no address is in the repository | The owner gives the address to whoever updates the guide; it stays out of this public repository | Updating the guide |
| Q3 | May the README link to GitHub's Releases page? The rule of 2026-12-29 sends people to the site | Keep the link, name the site first: the README is read on GitHub | One line of the README |
| Q4 | Should texts name eetusalin.fi, or the page of Vaskikas on it? | One form for all products | Nothing |
| Q5 | The largest hits miss the load aim. Accept it, or use fewer players, which changes approved sounds? | Accept until several keys at once have been heard | Whether it is a limit or a task |
| Q6 | Do fixes to copied code go on being carried over by hand? | Yes, with a shared map | Nothing here |

## Known limits

- **Load:** the aim is 15 % of a core for one key and 35 % for four at the blow of a hit. 33 and 35 of the 46 hits meet it ([HITS_NOTES](HITS_NOTES.md), "Load").
- **Never tried by a person:** the Mac version in a music program; the window's keyboard and MIDI controllers with real FL Studio or hardware; hits with several keys at once.
- **Growing a full choice list** shifts old automation, and no mechanism prevents it ([parameters](playbooks/parameters.md)).
- **Audio Unit:** the 18 parameters added in 0.2.0 have the same version hint as the older ones, so their order in Logic and GarageBand changed between 0.1.0 and 0.2.0 ([TRAPS](TRAPS.md), T3).

## To do at the next release

- `docs/INSTALL.txt` still says "This is the first version" under WHAT IS NEW, and "genre" where the window says Style. It ships with the zip.
- `docs/RELEASE_NOTES.md`: "Mended after 0.2.0 (not released yet)" becomes the section of the new version.

## Known faults, not fixed

- `VaskikasProcessor()` looks for "Analog Night Pad", a preset of Jousimies. It is not in this bank, so the plugin opens on the first preset, Concert Trumpet. Harmless, and the guide says so too.
- `PresetManager::valuesOf` does not know "Cinematic Hits", so the Browser lists that category after Forgeruns, with those of packs.
- No test compares the two mappings from parameters to the engine (`ParameterReader::read` and `Tests/PresetLoader.h`).
