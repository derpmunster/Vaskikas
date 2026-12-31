# Release, and what goes with it

Read this to prepare a version, or to update the guide, the website or the reel. **Nothing is released without the owner's yes,** given for that version. Pushing a tag that starts with `v` publishes at once: there is no draft.

## Steps

1. **Settle what is in it:** `git log v<last>..main`, and [what STATUS lists for the next version](../STATUS.md#to-do-in-the-next-version).
2. **The version number,** in all of these. `tools/check_docs.py` checks that they agree, and reminds you of the guide (needs `pdftotext`); no test does:
   - `CMakeLists.txt` (names the packages) and `kVersionString` in `Source/Plugin/PluginProcessor.h` (About page, saved state);
   - `README.md`, `docs/INSTALL.txt`, `docs/INSTALL-MAC.txt`, `docs/RELEASE_NOTES.md`, the guide.

   `git grep -n -F "0.2.0" -- CMakeLists.txt Source/Plugin README.md 'docs/*.txt' docs/RELEASE_NOTES.md`, with the old number, finds what is left. Lines about the past stay.
3. **Texts users get:** release notes (new section on top of the older ones), WHAT IS NEW in `docs/INSTALL.txt`, the counts of presets and phrases in `README.md`, the guide.
4. **Push without `[skip ci]`** and wait until Windows and Mac are green: 10 to 15 minutes. No free Apple Silicon machine: start the workflow by hand with `mac` = `macos-26-intel`; the packages are for both kinds either way.
5. **Ask the owner,** with the build's packages and what changed in the sound.
6. **After the yes:** tag that commit `v<version>` and push the tag, or publish a release on GitHub's page. A tag with a hyphen (`v0.3.0-test`) becomes a pre-release. The tagged commit must not have `[skip ci]` in its message, or no workflow starts (inferred from GitHub's rule).
7. **Check:** the release has seven files: two installers, two zips, the reel as MP3 and MP4, its timings.
8. **The website, only now:** `docs/website/page-text.md` gets the new names, exact sizes in bytes, new features and counts, and pictures if the window changed. The owner's site reads it from `main` once a day, so nothing goes in before it is out. `tools/check_docs.py` reminds you while it is behind. `[skip ci]` is right here.
9. [STATUS](../STATUS.md).

`tools/release.sh` looks through the last 20 successful builds for one with all four packages, of the tagged commit or of one that differs only in `Reel/`, `tools/` and `*.md`, and puts those on the release: under a minute. If there is none, everything is built again. Any other file counts as a change, even a picture for the website. GitHub keeps packages for 90 days (says the script).

## The user's guide

`docs/Vaskikas Users Guide.pdf` ships in every package. Its source is a private document that the owner has: ask the owner for access when the guide has to change, and never write its address here ([D20](../DECISIONS.md)). Do not edit or rebuild the PDF by other means; it would lose its source. Without access, write what the guide needs into your report. Every new feature belongs in it, for Windows and Mac.

## The reel

Agents make the reel with the scripts here, and the owner approves it before it is used or released ([D19](../DECISIONS.md)). `Reel/` holds the approved one, and every release gets it. A version does not always need a new one: ask before you make it.

The commands are in the headers of `tools/make_reel.py` and `tools/make_reel_video.py`. Mind this:

- **Only presets approved by ear.** Those are the 25 in `KEY` in `tools/make_presets.py` (all 17 of the present reel are) and two hits, Full Orchestra in Minor and Long Road to the Hit, each heard one key at a time. Ask before you use another.
- **Sound first:** build `tools/render_reel.cpp`, then `make_reel.py /tmp/render_reel OUTFOLDER`. It writes WAV, MP3, timings and the script of the reel. Write into a folder of your own, not into `Reel/`.
- **Every part needs its entry in `SHOTS`** in `make_reel_video.py`, in the same order; it stops if the numbers differ. Clicks and frames there are places in the window: check them after the window changed.
- **The example in its header passes `Reel/Vaskikas-demo-reel.mp3`, the old sound.** Give it the MP3 from OUTFOLDER.
- **The film shows the window you built:** build `build/film` (`FILM=1`) from the commit that is to be released.
- An X server with a screen of 2000 x 1100 x 24, as for the picture tool: `Xvfb :97 -screen 0 2000x1100x24`. Needs ffmpeg.
- With PART only those parts are filmed anew; the others come from the folder `-parts` beside the result, also stale ones.
- The site is the only address. After the owner's yes, MP3, timings and MP4 go into `Reel/`. The MP4 stays on GitHub's releases, linked directly, since it is too large for the site.

## Installers

`installer/Vaskikas.iss` (Windows) and `installer/mac/`, each with a test that runs on GitHub's machines. An installer that misses a file does so silently unless the test asks for it: add new files to `installer/test.ps1` and `installer/mac/test.sh`.

## A complete answer or change also covers

- All four packages, the guide inside them, and `INSTALL` for Windows and Mac.
- What changes in old songs, and what does not; sounds the owner has not heard yet, named.
- Every count and format in README, release notes, guide and website text. The formats differ: FL Studio's own on Windows only, Audio Unit on Mac only; per-note pan and volume in the native FL version only.
- New parameters: a version hint of their own ([parameters](parameters.md)).
- What nobody has tried by hand, said plainly (the Mac version).
- Fixes the relatives may need. After it: site text, STATUS, sizes read from the release itself.
