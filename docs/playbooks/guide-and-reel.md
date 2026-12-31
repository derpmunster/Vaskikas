# The user's guide, the website text and the reel

Read this when a version needs a changed guide, website text, or a new reel. Releasing itself: [release](release.md).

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

## The website text

`docs/website/page-text.md` and `docs/website/pictures/`. The owner's site reads them from `main` once a day, so they change **after** a release, never before ([release](release.md), step 8). Pictures are 3680 x 1760, made with the picture tool at scale 2 ([window](window.md)). The site itself is another project.

## A complete answer or change also covers

- Windows and Mac; which formats have what.
- Counts of presets, phrases and instruments in every text.
- What the owner must hand over or approve: access to the guide, the reel, the pictures.
- The address in guide and reel is the site's.
