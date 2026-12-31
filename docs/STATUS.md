# Status

What is released, what is open and what waits for the owner. As of 2026-12-31.

## Where things stand

- **Latest release:** `gh api repos/derpmunster/Vaskikas/releases/latest --jq .tag_name` (`gh release list` is refused in some agent sessions).
- **Version in the code:** `project (Vaskikas VERSION ...)` in `CMakeLists.txt`; what each brought is in `docs/RELEASE_NOTES.md`. If it is higher than the latest release, a release is being prepared. `tools/check_docs.py` says when the website text is behind it.
- **Not released yet:** `git fetch --tags && git log $(git describe --tags --abbrev=0 origin/main)..origin/main`. The number in the code is raised only for a release, so a build of `main` can have the name of a released version and other content.
- **0.2.1 is published** (31 December 2026, with the owner's yes), and the website text has followed. It is 0.2.0 with one fix: To piano roll in FL Studio wrote notes with volume 0. Whoever has silent notes there needs 0.2.1.
- **Work goes on in `main`.** The four `claude/*` branches hold nothing new.

## Waits for the owner

| | Question | Recommendation | Blocks |
| --- | --- | --- | --- |
| Q5 | The largest hits miss the load aim. Accept it, or use fewer players, which changes approved sounds? | Accept until several keys at once have been heard | Whether it is a limit or a task |

## Known limits

- **Load:** the aim is 15 % of a core for one key and 35 % for four at the blow of a hit. 33 and 35 of the 46 hits meet it ([HITS_NOTES](HITS_NOTES.md), "Load").
- **Never tried by a person:** the Mac version in a music program; the window's keyboard and MIDI controllers with real FL Studio or hardware; hits with several keys at once.
- **Growing a full choice list** shifts old automation, and no mechanism prevents it ([choice-lists](playbooks/choice-lists.md)).
- **Audio Unit:** the 18 parameters added in 0.2.0 have the same version hint as the older ones, so their order in Logic and GarageBand changed between 0.1.0 and 0.2.0 ([TRAPS](TRAPS.md), T3).

## To do in the next version

- `docs/INSTALL.txt`, which ships in the zip, still says "This is the first version" under WHAT IS NEW, and "genre" where the window says Style. 0.2.1 went out with it.

## Known faults, not fixed

- `VaskikasProcessor()` looks for "Analog Night Pad", a preset of Jousimies. It is not in this bank, so the plugin opens on the first preset, Concert Trumpet. Harmless, and the guide says so too.
- `PresetManager::valuesOf` does not know "Cinematic Hits", so the Browser lists that category after Forgeruns, with those of packs.
- No test compares the two mappings from parameters to the engine (`ParameterReader::read` and `Tests/PresetLoader.h`).
