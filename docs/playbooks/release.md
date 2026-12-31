# Release

Read this to prepare a version or a trial. Guide, website text and reel: [guide-and-reel](guide-and-reel.md). **Nothing is released without the owner's yes,** given for that version. Pushing a tag that starts with `v` publishes at once: there is no draft.

## Steps

1. **Settle what is in it:** `git log v<last>..main`, and [what STATUS lists for the next version](../STATUS.md#to-do-in-the-next-version).
2. **The version number,** in all of these. `tools/check_docs.py` checks that they agree, and reminds you of the guide (needs `pdftotext`); no test does:
   - `CMakeLists.txt` (names the packages) and `kVersionString` in `Source/Plugin/PluginProcessor.h` (About page, saved state);
   - `README.md`, `docs/INSTALL.txt`, `docs/INSTALL-MAC.txt`, `docs/RELEASE_NOTES.md`, the guide.

   `git grep -n -F "0.2.0" -- CMakeLists.txt Source/Plugin README.md 'docs/*.txt' docs/RELEASE_NOTES.md`, with the old number, finds what is left. Lines about the past stay.
3. **Texts users get:** release notes (new section on top of the older ones), WHAT IS NEW in `docs/INSTALL.txt`, the counts of presets and phrases in `README.md`, the guide.
4. **Push without `[skip ci]`** and wait until Windows and Mac are green: 10 to 15 minutes. No free Apple Silicon machine: start the workflow by hand with `mac` = `macos-26-intel`; the packages are for both kinds either way.
5. **Ask the owner,** with the build's packages and what changed in the sound.
6. **After the yes:** tag that commit `v<version>` and push the tag, or publish a release on GitHub's page. A pushed tag with a hyphen (`v0.3.0-test`) becomes a pre-release; for a release made by hand on GitHub **you have to tick "pre-release"**, since the workflow then only adds files. The tagged commit must not have `[skip ci]` in its message, or no workflow starts (inferred from GitHub's rule).
7. **Check:** the release has seven files: two installers, two zips, the reel as MP3 and MP4, its timings.
8. **The website, only now:** `docs/website/page-text.md` gets the new names, exact sizes in bytes, new features and counts, and pictures if the window changed. The owner's site reads it from `main` once a day, so nothing goes in before it is out. `tools/check_docs.py` reminds you while it is behind. `[skip ci]` is right here.
9. [STATUS](../STATUS.md).

## A trial version

First choice: **no release at all.** Every push has its packages on the page of its run; the owner, signed in to GitHub, can load them there for 90 days. If others shall try it:

1. Ask for the yes, as for a release: a pre-release is public, and stands on the repository's Releases page. The site and "latest" do not show it.
2. Work on a branch, and raise the version there, in all places of step 2. `main` keeps the README, the site's text and the number of what is released.
3. Push without `[skip ci]`, wait for green, then tag that commit `v0.3.0-test1`. The packages are named by `CMakeLists.txt` alone, without "test", and the title says "(test build)".
4. Next round: a new tag, `-test2`. Never move a tag. Say in the notes what is not settled: a parameter in a trial can still move, so songs made with it may not last.
5. The final version: merge, tag `v0.3.0` on a green build. Delete nothing without the owner's word.

Commands that ask for the newest tag find trials too, once their branch is merged: add `--exclude '*-*'`, as STATUS does.

`tools/release.sh` looks through the last 20 successful builds for one with all four packages, of the tagged commit or of one that differs only in `Reel/`, `tools/` and `*.md`, and puts those on the release: under a minute. If there is none, everything is built again. Any other file counts as a change, even a picture for the website. GitHub keeps packages for 90 days (says the script).

**Installers and packages:** [build](build.md#installers). A new file has to be asked for in both tests.

## A complete answer or change also covers

- All four packages, the guide inside them, and `INSTALL` for Windows and Mac.
- What changes in old songs, and what does not; sounds the owner has not heard yet, named.
- Every count and format in README, release notes, guide and website text. The formats differ: FL Studio's own on Windows only, Audio Unit on Mac only; per-note pan and volume in the native FL version only.
- New parameters: a version hint of their own ([parameters](parameters.md)).
- What nobody has tried by hand, said plainly (the Mac version).
- Fixes the relatives may need. After it: site text, STATUS, sizes read from the release itself.
