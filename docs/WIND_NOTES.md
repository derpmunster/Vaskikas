# The recorded players and what they say

Tools: `tools/bench/players/`. The recordings are measured outside of the repository and never go into it.

## The yardstick (28 December 2026)

Figures of `tell.py`, on notes of 0.32 s and longer, only keys that both play. *Motion* and *forest* are per cent of
notes a program puts to the right player (50 is a guess), *apart* is how far the two are from each other figure by
figure in the spread of one player's notes, *tone* the overtones in dB with the microphone's color taken out.

| | motion | forest | apart | tone |
|---|---|---|---|---|
| Two recorded players of one instrument, ten pairs | 86 to 100 | 77 to 99 | 0.56 to 1.25, middle 0.87 | 3.3 to 7.7, middle 4.9 |
| One player against themselves, five players | 50 to 72 | 52 to 75 | 0.20 to 0.38 | 2.0 to 3.6 |

**The per cent say less here than they did for strings.** Two wind players are told apart nearly always: by the start of
their notes, the room and the vibrato. "Within ten points of two players" would then be reached by almost anything.
So the goal is held by figures that still move: *apart* under 0.6 and *tone* under 4 dB against a player, and a test
that asks what is asked of a listener: a program learns players against our notes from some players, and then hears a
player it has never met (`strange.py`).

## Set aside

Pieces whose place in the alphabet, counted from 0, divided by 4 leaves 3 are never used to choose a value
(ChoraleBricks). The players of URMP are the second opinion.

## Starts, as ChoraleBricks' players tongue them

Nearly every note of a chorale is tongued: the sound falls by 22 dB (half of the notes between 16 and 30) about 40 ms
before the note. It is back within 20 ms on a clarinet, all overtones at once. On a trumpet the lowest are back after
20 ms and the ones above the eighth are 6 dB late there and take 200 ms. On a flute the first takes 30 ms, the
fourth to eighth 60 to 80 ms.

## The trial of three: a drawn wave or a blown tube (28 December 2026)

Clarinet, trumpet and flute were built both ways, told what to do by the same `WindPlayer`, and set by the same program
(`fit.py`) to the notes of the same players. The tubes got everything they needed to compete: every key tuned, and a filter
that gives each overtone the strength of the recorded one.

| | apart, drawn | apart, tube | tone, drawn | tone, tube |
|---|---|---|---|---|
| Clarinet | 0.61 | 0.77 (four pieces) | 4.5 dB | about 6 dB |
| Trumpet | 0.69 | 2.02 | 2.3 dB | 6.6 dB |
| Flute | 0.56 | 0.92 | 2.2 dB | 3.9 dB |

(Two recorded players: apart 0.56 to 1.25, tone 3.3 to 7.7 dB.) A drawn soloist costs 0.17 % of a core, a tube more than twice
that without a section. **All three families are drawn.** Why the outcome is the other way round from the strings: a wind
note stays locked to its overtones, and nearly every note is tongued, so there is little for a tube to work out between two
notes. What the tubes did badly: the flute needs 80 ms to speak at any pressure that sounds right, and the lips burst into
noise at the tongue. Two attempts were made at both, not three. The tubes stay in the code (`WindTubes.h`) for the
hybrids, where a synth is blown through a horn.
