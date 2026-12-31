# Change or rename a released preset

Read this when a request touches the sound, name or place of a preset that is out. New ones: [presets](presets.md).

## Its sound

Only if the owner asks for that preset. Change its line, then `--keep`. If its level has to follow: `--last 401 --only "Its Name"` (the first number is the size of the bank) levels it alone, by the plain target, without the extra room some presets have in `ORGAN` and `ROOM`. Name it in the release notes.

The 25 key presets were approved one by one ("Nothing may change them"): for those, ask even if the request is about something else that reaches them. A preset's sound also hangs on defaults, on the code it plays through, and on its phrase ([phrases](phrases.md)).

## Its name or place

**A request is not yet a yes** ([CLAUDE.md](../../CLAUDE.md#rules-that-must-hold)). Say first what is lost: its star and its place among Recent, for everybody (`Factory/<name>` in both files); for a new place, the program numbers of all presets between. Songs keep their sound, since a project stores values and not the name. Offer what costs nothing: a new description, or a new preset with the better name at the end. The Browser sorts by name, so a place in the bank is not seen there anyway. After the second yes, to rename:

1. The line in `tools/preset_list.py`, and every other place that knows it by name: `git grep -n "Old Name"`. `sound` and `also` in `tools/bowshots_parts.py` (else the tool stops: "phrases for sounds that are not there"), `KEY`, `HELD`, `QUICK`, `ROOM` in `tools/make_presets.py`, tests, reel, documents.
2. **Its key in `tools/preset_trims.json`.** Levels are kept by name. With `--keep` a renamed preset gets 0 instead, without a word, and is up to 17 dB too loud or 6 too quiet; `--last` stops with a KeyError (both tried).
3. Code that finds the old name in `Favourites.txt` and `Recent.txt`. There is none yet: `PresetManager::refresh` would translate the lines as it reads them.
4. `--keep` again: `git diff Presets/Factory.jbank` shows the name and nothing else, `hash_presets` the same sum.

**A new place** has no safe recipe: every preset between gets another program number, and `--last N` levels by place. Removing one is the same, and its users lose it.

## A complete answer or change also covers

- What is lost, said before anything is done, and the way that loses nothing.
- Both text files of the user, program numbers in VST3 and Audio Unit hosts, songs (untouched).
- The level key, phrases, `KEY`, `ROOM`, tests that play it by name, reel, guide, website text, release notes.
- Hashes of all others unchanged; the owner's ears if the sound moved.
