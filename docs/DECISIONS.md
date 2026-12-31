# Decisions

What was decided, why, and what was rejected. Read the entry before you undo something that looks odd. Dates are of December 2026. **Owner** marks the owner's own word; the others were made while building, with the evidence named.

A new decision gets the next number at the end and a line in the index. A replaced one stays, with "Superseded by" in its status, here and in the index.

| | Decision | Status |
| --- | --- | --- |
| D1 | A repository of its own, sharing code by copies | Holds |
| D2 | A native FL Studio plugin beside VST3 | Holds |
| D3 | Winds are drawn overtone by overtone, not blown tubes | Holds |
| D4 | Forgeruns for users, Bowshots in code | Holds |
| D5 | 25 key presets are fixed; the rest follow them | Holds |
| D6 | Cutoff for players is a figure per overtone, at rest at home | Holds |
| D7 | New bands are new groups | Holds |
| D8 | Look of hammered copper | Superseded by D9 |
| D9 | Three looks: Scene, Dark, Light | Holds |
| D10 | The Browser follows TapparSAW's | Holds |
| D11 | A whole orchestra behind the players of a hit | Holds |
| D12 | Every key of a chord has an orchestra of its own | Superseded by D13 |
| D13 | Keys struck within 60 ms share one orchestra | Holds |
| D14 | The site is the home of the plugin | Holds |
| D15 | A release takes the finished packages | Holds |
| D16 | US English everywhere a user reads | Holds |
| D17 | The owner provides the reels | Superseded by D19 |
| D18 | Parameters and lists are settled since 0.1.0 | Holds |
| D19 | Agents make the reel by script, the owner approves it | Holds |
| D20 | The guide's source is a private document of the owner's | Holds |
| D21 | A note from the window goes one of three ways | Holds |
| D22 | Floating point stays strict | Holds |

### D1. A repository of its own, sharing code by copies
28 December. Vaskikas began as a copy of Jousimies `8f5d480` ([ORIGIN](ORIGIN.md)) with an identity of its own, so that both can be installed side by side. The price: a fix to shared code is carried over by hand, both ways.
Status: holds. **Owner,** 31 December: fixes go on being carried over by hand, and each repository has a short Relatives section.

### D2. A native FL Studio plugin beside VST3
From Jousimies. FL Studio gives per-note slides, pan, volume, release and Mod X and Y only to native plugins. Hence a wrapper of our own, and a `NoteKey` for each note instead of a global pitch bend. Per-note pan and volume exist in that version only.
Status: holds.

### D3. Winds are drawn overtone by overtone, not blown tubes
28 December, `f9ed80e`. Clarinet, trumpet and flute were built both ways and compared with recorded players: drawn ones were closer in all three and cost less than half. Rejected: physical tubes, removed in `90dfc13`. They had a fair trial: every key tuned, a filter that gave each overtone its recorded strength, two attempts at each weakness. Figures: [WIND_NOTES](WIND_NOTES.md), "The trial of three".

What stands on it: Cutoff and Type for players (D6), mutes, Tone Morph, Brightness, the uneven heights of large instruments, the horn of the hybrids and every approved preset with players work on a level for each overtone. A tone made another way has no such levels. So it can only be **added beside** the present one, as a choice that is off by default, and needs its own answer for each of these. The last commit in which the tubes play is `4b8458f` ([how to run it](playbooks/recorded-players.md)).
Status: holds.

### D4. Forgeruns for users, Bowshots in code
28 December, `4c72bf8`. Users read the plugin's own name for its phrases. Files, classes and ids (`bow*`) keep the old one, so that fixes can be carried over to and from Jousimies.
Status: holds.

### D5. 25 key presets are fixed; the rest follow them
28 December, `3960f64`. **Owner** approved them by ear in rounds. They are in `KEY` in `tools/make_presets.py`; `carried` applies what was approved to the others. Code changes reach them too: a change to an instrument, a group, a filter or a default is a change to them. Of the hits, two were approved by ear one by one: Full Orchestra in Minor, and Long Road to the Hit once its high brass was turned down as asked ([HITS_NOTES](HITS_NOTES.md)).
Status: holds.

### D6. Cutoff for players is a figure per overtone, at rest at home
28 December, `3445ac2`. Players and organ had never heard Cutoff, and all presets were approved that way. So the filter rests where the preset has Cutoff (`cutoffHome`), and every sample stays what it was. As a figure for each overtone it has no memory, cannot click and costs next to nothing. Rejected: a real filter behind the players. [FILTER_NOTES](FILTER_NOTES.md).
Status: holds.

### D7. New bands are new groups
28 December, `5fdb53f`. "The tuba sounds too reverby and a bit hollow" (owner). The cure, one tuba in front, went into Marching Brass and Street Horns. Rejected: changing Full Brass and Pop Horns, which presets had been approved with. In the bank of 0.2.1, 46 presets play Full Brass (Full Brass and Braam among the 25 of D5) and 15 Pop Horns (one of the 25, Pop Horns). All eleven groups together carry 152 presets, nine of them key presets, and Orchestral Woodwinds also stands behind the 16 orchestra hits.
Status: holds.

### D8. Look of hammered copper
28 December, `bf4243f`. A surface of copper and bronze, as the first look of its own.
Status: Superseded by D9 the same day.

### D9. Three looks: Scene, Dark, Light
28 December, `a11e3d7`. **Owner:** classic brassworks scenes, and dark and light variations "that focus on accessibility and clarity". The choice belongs to the computer, not to a project or preset. Supersedes D8. [FORGE_LOOK_NOTES](FORGE_LOOK_NOTES.md).
Status: holds.

### D10. The Browser follows TapparSAW's
28 December, `b9a4721`. **Owner:** "let's align the browser to TapparSAW". Same words and pictures in the products that have it. [BROWSER_NOTES](BROWSER_NOTES.md) lists what differs and why.
Status: holds.

### D11. A whole orchestra behind the players of a hit
29 December, `73fdec0`. Strings are Jousimies' short strokes, cymbals NiilBongo's; both are copies. All levels are 0 by default, so older sounds keep every sample. [HITS_NOTES](HITS_NOTES.md).
Status: holds.

### D12. Every key of a chord has an orchestra of its own
29 December, `73fdec0`. The first form of D11. Four keys took up to twice a core at the blow.
Status: Superseded by D13.

### D13. Keys struck within 60 ms share one orchestra
29 December, `f6fdc52`. `VaskikasEngine::strikeKey` sets `shares` for every key that comes less than `kBlow` after the first of a blow, in sounds that strike a chord or have an orchestra. The first key has everybody. For the others (`few`) winds have one player to a row, strings half their desks, both louder to make up for it, and nobody is taken from the first key. Drums and cymbals are still struck by every key.

Why this way: one key alone, which is all the owner had heard, stays sample for sample as approved. The load had been missed at first because it was averaged over ten seconds. Rejected for now: fewer players for everybody, since it changes approved sounds (Q5). Supersedes D12.
Status: holds. Nobody has judged several keys by ear yet.

### D14. The site is the home of the plugin
29 December, `d199094`. **Owner:** everything made for the plugin names eetusalin.fi and never points to GitHub alone; a direct download link is fine; an address in a reel is always the site's.
**Owner,** 31 December: the README too sends people to the site, to the page of Vaskikas on it; it links to GitHub only for building and source. The reel's MP4, and files too large for the site, stay on GitHub's releases and are linked directly.
Status: holds.

### D15. A release takes the finished packages
29 December, `tools/release.sh`. A tag puts the packages of a finished build on the release instead of building again: under a minute, and what was tested is what is released. Rejected: building twice.
Status: holds.

### D16. US English everywhere a user reads
26 December. **Owner**, for all plugins. Released names of files and ids keep their spelling (`Favourites.txt`), and so do code comments.
Status: holds.

### D17. The owner provides the reels
22 December. **Owner.** Each release carries its reel.
Status: Superseded by D19. Releases still carry it.

### D18. Parameters and lists are settled since 0.1.0
29 December. FL Studio stores automation by position. The rule used to include "the `FxParam` enum: new entries at the end"; that part was unsafe and was corrected on the 31st ([T1](TRAPS.md)).
Status: holds.

### D19. Agents make the reel by script, the owner approves it
31 December. **Owner.** Nothing is released with a reel the owner has not approved. The reel of 0.1.0 and 0.2.0 was made this way (`ff138e3`). A new version does not always need a new reel. Supersedes D17.
Status: holds.

### D20. The guide's source is a private document of the owner's
31 December. **Owner.** The PDF is exported from it. An agent who has to change the guide asks the owner for access; the address never goes into this public repository.
Status: holds.

### D21. A note from the window goes one of three ways
27 and 28 December; the keyboard came with the copy of Jousimies, the Browser's note with `b9a4721`. **Owner** asked for a keyboard in all versions and a Browser like TapparSAW's; the ways were chosen while building.
- **Keyboard in FL Studio: through FL** (`FHD_NoteOnOff`), so that FL can record it and wakes a plugin that sleeps. Played directly, it would be silent in a sleeping plugin and could not be recorded.
- **Keyboard elsewhere: an atomic word for each key,** which counts presses. A plain "down" flag would lose a click shorter than a block; a queue would pile up while a host asks for no sound.
- **The Browser's note: inside the engine,** under keys no host can send. Trying presets must not end up in a recording, and stops for the song.

Assumed about FL and tried with the stand-in host only: the scale of its velocity, waking, recording. How they work: [input](playbooks/input.md#three-ways-a-note-starts-from-the-window).
Status: holds.

### D22. Floating point stays strict
Never written down before 31 December; the code depended on it all along. Rejected: `-ffast-math` and its like, for speed. Tried on that day: the safety net no longer sees a value that is no number (render test 6b fails), and all 401 hashes change, so that no later change can be proven silent. Load is brought down in the code instead (D13, and [load](playbooks/load.md)).
Status: holds.
