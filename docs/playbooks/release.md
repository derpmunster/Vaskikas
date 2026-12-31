# Release, and what goes with it

Read this to prepare a version, or to update the guide, the website or the reel. **Nothing is released without the owner's yes,** given for that version. Pushing a tag that starts with `v` publishes at once: there is no draft.

## Steps

1. **Settle what is in it:** `git log v<last>..main`, and [what STATUS lists for the next version](../STATUS.md#to-do-in-the-next-version).
2. **The version number,** in all of these. `tools/check_docs.py` checks that they agree, but for the guide; no test does:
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

The commands are in the headers of `tools/make_reel.py` and `tools/make_reel_video.py`. Use only presets approved by ear, and the site as the only address. The MP4 stays on GitHub's releases, linked directly, since it is too large for the site.

## Installers

`installer/Vaskikas.iss` (Windows) and `installer/mac/`, each with a test that runs on GitHub's machines. An installer that misses a file does so silently unless the test asks for it: add new files to `installer/test.ps1` and `installer/mac/test.sh`.
