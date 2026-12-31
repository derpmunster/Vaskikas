# The recorded players and what they say

> **History, 28 and 29 December 2026.** The outcome holds: all winds are drawn ([D3](DECISIONS.md)). The blown tubes (`WindTubes.h`) are no longer in the code, and `strange.py` was never committed.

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
noise at the tongue. Two attempts were made at both, not three. The tubes were kept for the
hybrids at first and then removed (`90dfc13`): there the synth goes through `Hybrid.h` instead.

## Listening round 1 (28 Dec 2026)

- Side by side with recorded players on the same notes, single long notes broke out: overtones 8 to 14 up to 25 dB too strong. The overtones' own wandering
  (fitted at its limit, 6 dB, times the restlessness of a note) had a tail without an end. It is now held within 8 dB (`kMostWander`), and the restlessness is drawn narrower.
- Set-aside pieces, before and after: tone 3.4 to 3.2 dB (trumpet), 4.2 to 4.0 (trombone), 4.1 to 3.8 (tuba), 1.6 to 1.5 (flute), 3.0 to 2.9 (oboe), 3.9 (clarinet), 4.0 to 3.7 (alto sax), 3.2 to 2.8 (baritone sax);
  apart 0.70 to 0.94 (0.04 to 0.08 more than before; two real players: 0.56 to 1.25). Horn and bassoon have no set-aside piece.
- Habits: these players hardly use vibrato, but for the flute (13 to 17 cents, 2 dB, 5 a second, growing from 0.3 to 1 s); trumpet about 5 cents, alto sax 5 to 10.
  A slur dips by 3 to 6 dB (treble 7 to 25) for 15 to 30 ms. A note's end falls from 3 to 20 dB down in 60 to 120 ms.
- Trap: the engine's grains are on by default (15 %, an octave down). A preset of soloists has to set granMix to 0.

## The pipe organ (28 Dec 2026)

`PipeOrgan.h`: sixteen stops from a table (`organStops()`), a pipe for every key and rank, drawn from up to 24 overtones. The overtones were measured on single pipes
of two recorded organs (`tools/bench/players/organ_measure.py`): Heers church (Zenodo 22707773) and a Silbermann positive (22151507). Figures only, no sound of them is in here.

- Overtones 1 to 6 of single pipes, ours against the recorded ones: within 1 to 6 dB (middle of three to eleven neighboring pipes; in the church recordings the room alone moves a single pipe by as much).
- Starts of flue pipes: overtones come 10 to 50 ms before the tone and are 3 to 10 dB over their held level at first. String pipes and reeds speak nearly at once.
- Neighboring pipes differ a lot (recorded, room included: 4 to 7 dB for each overtone). Ours differ by up to 4 dB, always the same for the same pipe.
- A level must begin and end without a corner: one follower alone gave clicks up to 12 kHz at the start of each pipe. Two in a row cured it.
- The swell box takes 8 dB of a middle C and 19 dB of its sixth overtone. Striking a key harder changes nothing.
- Load: four keys on two stops 1.8 % of a core, ten keys on all sixteen 16 %.
- Not measured, set by common knowledge: wind sag, tremulant depth, the swell box, 32 foot.

## Hybrids (28 Dec 2026)

`Hybrid.h`. One Breath lends each synth voice the loudness, the vibrato, the scoops and the falls of the player with the same key (an organ lends its wind).
Synth Through Horn steepens loud waves (a delay that is shorter where the wave is high, as in a long brass tube) and colors them with the average of the instrument's measured
overtones when it is blown hard; mutes work on it too. Start From gives the start to one side and the rest to the other. Eight synth waves can be the Second Instrument.

- With the pad at Players nothing of the synth is left, sample for sample (test 10d).
- Steepening folds back above 10 kHz unless the way in is filtered: 7 kHz, two poles, in front of it and one behind.
- Two saws of a voice without detune have random phases and may cancel (13 dB): measure levels with the sub, not with them.
- Load: four keys of synth and players 2.6 % of a core, 3.4 % with all of it on.

## Loud low notes, and the ring of a large instrument (28 Dec 2026, round 4 of the key presets)
Heard as "a synth filter" on the loud notes of the tuba and the saxes. Measured against the ff notes of the University of Iowa recordings:
- **Unevenness.** Neighboring overtones of a recorded loud note differ by 3 to 5 dB, and each stands still (1 to 3 dB of wander). Ours differed by 1.5 to 2.3 dB and wandered by 4 to 5.5. `WindColor::rugged` gives a solo player uneven heights that stay at their frequency, as the tube and its holes make them, and calms the wander with loudness.
- **Reach.** The preset, not the tone, was too dull: with `windDynamics` under 1 a full-strength note never got to the level at which the tone opens up. Key presets of large instruments have it at 1. Compare a preset with a recording, not only the tone.
- **Filling.** A low loud note of a tuba is all there after 0.2 to 0.4 s, its upper overtones last. `WindStroke::fills` (solo tuba and bassoon) starts it up to 11 dB softer and fills it by a curve that is steep first.
- **Ring.** `Chamber.h`, parameter `windChamber` "Instrument Ring": eight short paths (5 to 39 ms) that ring for half a second.
Sounds that were approved before have none of the four; proven by comparing the renders of all of them with the version before.

## Somebody in front (28 Dec 2026, after the first listening to the Forgeruns)
"The tuba sounds too reverby and a bit hollow" (March, Score, Parade, Ska). Each part was rendered alone and compared with the approved Marching Tuba:
- In Full Brass a bass trombone plays along on keys 34 to 50, 1 dB under the tuba, 14 dB stronger at 1.5 to 2.2 kHz and cut off above; in Pop Horns the bass was baritone sax, trombone and tenor sax in one. Two or three low players in unison, on different chairs, by way of the hall: that is what was hollow.
- The groups were approved with it, so they stay. **Marching Brass** and **Street Horns** are the same bands with one tuba under them (`WindRow::front`): alone on its keys, blown as the soloist is (rugged, filling, whole), 1.25 times the dynamics, with 45 % of the others' way through the hall, and the ring (`windChamber`) is its alone. Above key 51 the two are the old groups, note for note.
- Low trombones that growl: in close fifths (C2 G2 C3) the level of the 250 to 700 Hz band moved by 23 to 32 % at 20 to 90 Hz, in an octave with the fifth on top (C2 C3 G3), softer and darker, by 13 %.

## A synth under a low player (28 Dec 2026, Low Gear on Tuba and Saw)
- "Remove some of the hollowness": two saws that are hardly detuned start at random places in their waves and cancel overtones, other ones on every note (overtones 2 to 4 differed by 5 to 8 dB from note to note, with one saw by 2 to 3). On short bass notes that is a comb. One saw (`synSection` 0) cures it. Between the lows of the synth and the tuba's own strong place (450 to 700 Hz) 160 to 400 Hz lay 6 dB too low: a wide bell there, and a small cut at 530 Hz.
- "Stilll a bit faster attack": an accented tuba does not wait to fill (`WindStroke::fills`): its bright part is there after 26 ms instead of 72.

The same cure went to Growling Horn Bass, Bari Bass and Dirty Bari Bass: with one saw their lowest overtone differs about a decibel less from note to note, and the second one fills up by 2 to 4 dB. Brass Edge Bass and Round Horn Bass gained nothing from it and keep the pair.

## What a player costs (29 Dec 2026)

A full orchestra on one key is up to 58 wind players at the blow (eleven on average over the ten seconds of `bench cpu`, which is why that
figure flatters a hit: see "Load" in `HITS_NOTES.md`), and two thirds of all the work was in `DrawnWind::render`. What
never changes (where an overtone stands, the heights of an uneven tube) is worked out once now, in `WindLadder`; the levels are worked out
four at a time (`Four.h`), and the waves in two rows side by side, because one row spends half its time waiting for its own last result.
A player takes 37 % less, four keys of Long Road to the Hit 28 % of a core in place of 36.
(An average over ten seconds by `cpu`, not the blow, and from before High brass and before keys struck together shared their players: [load](playbooks/load.md).)

Every sum is made in the order it always had, so not a sample is different: 112 million samples of random players, mutes, filters and
sample rates against the old code, and all 401 presets. `std::tanh` was 28 % of a player and is worked out four at a time as well (`bent`, the
steps of a C library: the last bit is right for each of the 1.06 billion numbers under 0.53). Timed with the processor's own clock inside
the loop a player takes 13 to 21 % less by it; in the plugin as a whole it is 5 % of a hit. What is left has no large piece: the levels of
the overtones 22 %, the waves 22 %, the breath 21 %, exp 8 %, the start of the waves 7 %, the breath's levels 7 %.

Measure hits with the `blow` mode of the bench, held notes with `cpu`, and take the best of eight runs: on a machine that others share, single runs were off by half.
