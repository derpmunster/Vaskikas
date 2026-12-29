/*
  ==============================================================================
    Vaskikas - WindPlayer.h

    Somebody who blows: what the breath, the tongue and the lips do from one
    moment to the next, for one player who plays one note at a time. It knows
    nothing of the sound; the instruments (WindDrawn.h, WindTubes.h) are told
    how loud, how high and how open the tongue is, once in every control block.

    The habits are those of recorded players (docs/WIND_NOTES.md).
  ==============================================================================
*/
#pragma once

#include "DspUtils.h"

namespace vaskikas::dsp
{

/** What sets the players of one instrument apart from others. Times in seconds, pitch in cents, loudness in dB. */
struct WindHabits
{
    float rise = 0.012f;                             // the breath gets through after the tongue
    float settle = 0.10f, under = 1.5f;              // and how far under its level it starts, for how long
    float scoopMean = -5.0f, scoopSpread = 8.0f, scoopTime = 0.030f;      // how flat a tongued note begins
    float trendCents = 7.0f, trendDb = 3.5f, creep = 0.0f;     // a held note leans one way: how far it gets, about (creep: cents that it does so upwards on average)
    float slowCents = 1.0f, fastCents = 0.25f;       // the pitch is never quite still
    float slowDb = 0.5f, fastDb = 0.12f;             // nor is the breath
    float vibRate = 5.2f, vibCents = 0.0f, vibDb = 0.0f, vibFrom = 0.25f, vibGrow = 0.5f;      // vibrato: how much of each, after how long
    float fall = 0.030f;                             // how fast the sound goes when the breath stops
    float lead = 0.040f, early = 0.055f;             // how long before the beat a player begins to get ready, and how much sooner than written a note is let go
};

/** The way a note is begun, joined, bent and ended. All of it zero or as given: a plain tongued note. */
struct WindStroke
{
    enum Join { tongued = 0, slurred, legatoTongue };
    int   join = tongued;
    float hard = 0.0f;                               // -1 a "du" that hardly touches .. 0 .. 1 an accent that lands above its level
    float shortens = 0.0f;                           // seconds after which the tongue stops the note by itself (0: the key does)
    float gap = 0.022f;                              // how long the old note is silent before a new tongue stroke
    float louder = 0.0f;                             // dB (the second syllable of a double tongue is weaker)
    // joins
    float moveTime = 0.005f, dip = 5.0f, dipTime = 0.010f, offMean = 0.0f, offSpread = 0.0f;       // finger, valve, lip or slide: seconds, dB, seconds, cents
    bool  slides = false;                            // the pitch is heard on its way
    // ornaments (semitones, seconds, 0..1)
    float scoop = 0.0f, scoopFor = 0.12f;            // from so far under the note
    float fall = 0.0f, fallFor = 0.35f;              // and so far away at its end: below 0 a fall, above 0 a doit
    bool  steps = false;                             // (a fall through the keys of a woodwind goes in semitones)
    float shake = 0.0f, shakeRate = 6.0f, shakeFrom = 0.1f;        // up to the next note of the lips and back
    float trill = 0.0f, trillRate = 7.5f;            // keys: at once there, at once back
    float flutter = 0.0f, growl = 0.0f;
    bool  strikes = false;                           // a cinematic hit: the breath is there with the tongue
    float fills = 0.0f;                              // seconds until the tube is full: the note begins softer and is all there at the end of them
};

/** What a player is asked for from one moment to the next, besides the notes. */
struct WindAsked
{
    float louder = 0.0f;                             // dB: breath controller, expression, volume of the note
    float bend = 0.0f;                               // semitones
    float vibCents = 0.0f, vibDb = 0.0f, vibRate = 5.0f, vibFrom = 0.3f, vibGrow = 0.7f;       // (the vibrato of the hand, the jaw or the breath, on top of what the habits have)
    float life = 1.0f;                               // how alive: 0 a machine
    float ends = 1.0f;                               // how long the sound takes to go when the breath stops, against the habits
};

/** What the instrument is told. */
struct Blow
{
    float midi = 60.0f;       // the pitch, as a key with fractions
    float level = -90.0f;     // dB against a middle loudness of this instrument
    float since = 0.0f;       // seconds since the tongue let go
    float tongue = 0.0f;      // 1: on the reed or at the lips
    bool  fresh = false;      // a tongued note has just begun
    float stir = 0.0f;        // dB: how far the breath is from where it meant to be, without a swell or a fade
    float lively = 1.0f;      // how restless this note is, against the others
    float dark = 0.0f;        // dB that the tenth overtone is short of (between two slurred notes)
    float bite = 0.0f;        // how hard the tongue was: more noise at the start (-1 .. 1)
};

/** A walk that is pulled back to nothing, with a spread of about 1. */
class Wander
{
public:
    void prepare (float controlRate, float seconds) noexcept { keep = std::exp (-1.0f / (controlRate * seconds)); add = std::sqrt (1.0f - keep * keep) * 1.7320508f; lag = 1.0f - std::exp (-1.0f / (controlRate * std::min (0.02f, 0.35f * seconds))); }
    void start (Random& r) noexcept { a = b = r.nextBipolar(); }
    float next (Random& r) noexcept { a = a * keep + add * r.nextBipolar(); b += (a - b) * lag; return b; }
    float get() const noexcept { return b; }
private:
    float keep = 0.99f, add = 0.1f, lag = 0.1f, a = 0.0f, b = 0.0f;
};

class WindPlayer
{
public:
    void prepare (double sampleRate, int block, uint32_t seed) noexcept
    {
        rate = (float) sampleRate / (float) block; dt = 1.0f / rate; rng.setSeed (seed);
        pitchSlow.prepare (rate, 0.35f); pitchFast.prepare (rate, 0.018f); breathSlow.prepare (rate, 0.35f); breathFast.prepare (rate, 0.018f);
        rest();
    }
    void habitsOf (const WindHabits& h) noexcept { my = h; }

    /** level: dB against a middle loudness. Joined to a note that is still blown, a slur has no tongue: the breath goes on. */
    void begin (float midi, float level, const WindStroke& how) noexcept
    {
        const bool going = sounding && started && how.join == WindStroke::slurred;
        stroke = how; key = midi; wanted = level + how.louder; from = playing; stopAt = 0.0f;
        lean = rng.nextBipolar() + rng.nextBipolar(); leanDb = rng.nextBipolar() + rng.nextBipolar() - 0.6f;
        if (going) { scoop = how.offMean + how.offSpread * (rng.nextBipolar() + rng.nextBipolar()); dipped = 1.0f + 0.35f * (rng.nextBipolar() + rng.nextBipolar()); }
        else
        {
            soft = how.join == WindStroke::legatoTongue && now > -30.0f;
            waiting = (sounding && started) || now > -40.0f ? (soft ? 0.7f : 1.0f) * how.gap : 0.0f;       // the old note has to be gone before the tongue lets go
            const float loose = how.hard > 0.0f ? 1.0f - 0.4f * how.hard : 1.0f;
            scoop = my.scoopMean + my.scoopSpread * loose * (rng.nextBipolar() + rng.nextBipolar()) * 0.8f;
            vibPhase = rng.nextUnipolar(); vibDeep = 0.5f + 0.9f * rng.nextUnipolar(); vibSpeed = 1.0f + 0.07f * rng.nextBipolar();
            lively = std::exp (0.35f * (rng.nextBipolar() + rng.nextBipolar()));
            pitchSlow.start (rng); breathSlow.start (rng); started = false;
        }
        sounding = true; joined = going; age = going ? age : 0.0f; noteAge = 0.0f; ending = false; leaving = 0.0f; trillPhase = 0.0f; shakePhase = 0.0f;
    }
    void begin (float midi, float level, bool slurred) noexcept { WindStroke s; s.join = slurred ? WindStroke::slurred : WindStroke::tongued; s.gap = 0.030f; begin (midi, level, s); }

    /** The breath stops. tongueStops: it is cut off, not let go. A note that has hardly begun is allowed to speak. */
    void end (bool tongueStops = false) noexcept
    {
        if (! sounding || ending) return;
        ending = true; cut = tongueStops; stopAt = std::max (0.0f, kLeast - (started ? noteAge : 0.0f));
    }
    void rest() noexcept { sounding = started = ending = false; now = -100.0f; waiting = leaving = 0.0f; }
    bool isSilent() const noexcept { return ! sounding && now < -85.0f; }
    bool isSounding() const noexcept { return sounding; }
    float getLevel() const noexcept { return now; }

    Blow next (const WindAsked& ask) noexcept
    {
        Blow b; b.bite = stroke.hard;
        if (sounding && waiting > 0.0f)
        {
            waiting -= dt; now += ((soft ? now - 14.0f : -60.0f) - now) * std::min (1.0f, dt / (soft ? 0.012f : 0.4f * stroke.gap));
            b.midi = playing + ask.bend; b.level = now; b.tongue = 1.0f; b.since = std::max (0.0f, -waiting);
            return b;
        }
        if (sounding)
        {
            if (! started) { started = true; b.fresh = true; age = noteAge = 0.0f; playing = key; now = std::max (now, -34.0f); }
            age += dt; noteAge += dt;
            const float life = lively * ask.life, in = clampf ((age - my.vibFrom) / my.vibGrow, 0.0f, 1.0f);
            float swing = clampf ((age - ask.vibFrom) / ask.vibGrow, 0.0f, 1.0f); swing *= swing * (3.0f - 2.0f * swing);
            vibPhase += dt * vibSpeed * (ask.vibCents + ask.vibDb > 0.0f ? ask.vibRate * (0.92f + 0.08f * swing) : my.vibRate); vibPhase -= std::floor (vibPhase);
            const float turn = std::sin (6.2831853f * vibPhase), vib = turn * in * vibDeep, own = turn * swing * (0.75f + 0.35f * (vibDeep - 0.5f));
            const float held = 1.0f - std::exp (-noteAge / 0.45f);
            const float stir = life * (my.slowDb * breathSlow.next (rng) + my.fastDb * breathFast.next (rng)) + ask.life * my.vibDb * vib + ask.vibDb * own;
            // How a tongued note comes in: a soft tongue lets it grow, a hard one throws it over its level.
            const float h = joined ? 0.0f : stroke.hard, under = h < 0.0f ? my.under + 7.0f * -h : my.under * (1.0f - h) - 3.5f * h, settle = my.settle * (h < 0.0f ? 1.0f - 0.6f * h : 1.0f - 0.2f * h);
            const float rise = my.rise * (h < 0.0f ? 1.0f - 2.5f * h : 1.0f - 0.5f * h) * (stroke.strikes && ! joined ? 0.35f : 1.0f);
            float target = wanted + ask.louder - under * std::exp (-age / settle) + leanDb * my.trendDb * held * 0.7f * ask.life + stir;
            b.stir = stir;
            // From one slurred note to the next.
            float pitch = key, joint = 0.0f;
            if (joined && noteAge < 0.4f)
            {
                const float m = stroke.moveTime, x = clampf ((noteAge - 0.003f) / std::max (m, 0.001f), 0.0f, 1.0f), go = x * x * (3.0f - 2.0f * x); pitch = from + (key - from) * go;
                const float d = (noteAge - 0.003f - 0.5f * m) / (stroke.dipTime + 0.25f * m), dip = std::exp (-0.7f * d * d) * smooth (noteAge / 0.009f);      // (it begins from where the note was: at once, it would be a pop)
                joint = stroke.dip * dipped * dip; b.dark = 2.6f * joint;
            }
            if (std::abs (stroke.trill) > 0.0f && noteAge > 0.03f) { trillPhase += dt * stroke.trillRate * (0.88f + 0.12f * std::min (1.0f, noteAge / 0.5f)); const float x = trillPhase - std::floor (trillPhase); if (x < 0.5f) pitch += stroke.trill; const float e = std::min (std::abs (x - 0.5f), std::min (x, 1.0f - x)) / stroke.trillRate; if (e < 0.008f) { target -= 3.0f * (1.0f - e / 0.008f); b.dark += 6.0f * (1.0f - e / 0.008f); } }
            if (std::abs (stroke.shake) > 0.0f && noteAge > stroke.shakeFrom)
            {
                shakePhase += dt * stroke.shakeRate * (0.85f + 0.15f * std::min (1.0f, (noteAge - stroke.shakeFrom) / 0.4f)); const float x = std::sin (6.2831853f * shakePhase - 1.5707963f), up = 0.5f + 0.5f * std::tanh (2.6f * x) / 0.989f;      // (the lips snap over, and back)
                pitch += stroke.shake * up * std::min (1.0f, (noteAge - stroke.shakeFrom) / 0.15f); target += 1.5f * up;
            }
            if (std::abs (stroke.scoop) > 0.0f && ! joined && noteAge < stroke.scoopFor) { const float x = noteAge / stroke.scoopFor; pitch -= stroke.scoop * (1.0f - x * x * (3.0f - 2.0f * x)); target -= 2.5f * (1.0f - x); }
            playing = pitch;
            const float off = joined ? 0.022f : my.scoopTime;
            b.midi = playing + ask.bend + 0.01f * (scoop * ask.life * std::exp (-noteAge / off) + ask.life * (lean * my.trendCents * 0.7f + my.creep) * (held - 0.3f) + life * (my.slowCents * pitchSlow.next (rng) + my.fastCents * pitchFast.next (rng)) + ask.life * my.vibCents * vib + ask.vibCents * own);
            if (ending || stroke.shortens > 0.0f)
            {
                if (! ending && noteAge >= stroke.shortens) { ending = cut = true; stopAt = 0.0f; }
                if (ending && (stopAt -= dt) <= 0.0f)
                {
                    if (std::abs (stroke.fall) > 0.0f && ! cut)                                      // the note leaves its pitch while the breath goes
                    {
                        leaving += dt; const float x = std::min (1.0f, leaving / stroke.fallFor); float away = stroke.fall * std::pow (x, 1.5f); if (stroke.steps) away = std::trunc (away) + 0.35f * (away - std::trunc (away));
                        b.midi += away; target -= 16.0f * x * x; b.dark += 8.0f * x; if (x >= 1.0f) { sounding = false; playing += away; }
                    }
                    else sounding = false;
                }
            }
            if (stroke.flutter > 0.0f) { flutterPhase += dt * (24.0f + 1.5f * breathSlow.get()); const float x = flutterPhase - std::floor (flutterPhase); b.level = -9.0f * stroke.flutter * (x < 0.35f ? std::sin (3.1415927f * x / 0.35f) : 0.0f); }
            else b.level = 0.0f;
            if (stroke.growl > 0.0f) { growlPhase += dt * 440.0f * std::exp2 ((playing - 69.0f - 19.0f) / 12.0f) * (1.0f + 0.03f * pitchFast.get()); growlPhase -= std::floor (growlPhase); const float x = std::sin (6.2831853f * growlPhase); b.level += stroke.growl * (3.5f * x - 1.5f); b.midi += 0.12f * stroke.growl * x; }
            now += (target - now) * std::min (1.0f, dt / rise); b.level -= joint;
            if (stroke.fills > 0.0f && ! joined && age < stroke.fills) b.level -= 11.0f * std::pow (1.0f - std::max (0.0f, age) / stroke.fills, 1.5f);
        }
        else
        {
            now += (-100.0f - now) * std::min (1.0f, dt * 12.0f / ((cut ? 0.4f : ask.ends) * my.fall * 100.0f));
            b.midi = playing + ask.bend; b.level = 0.0f;
        }
        b.level += now; b.since = joined ? 10.0f : age; b.lively = lively * ask.life;
        return b;
    }

private:
    static float smooth (float x) noexcept { x = clampf (x, 0.0f, 1.0f); return x * x * (3.0f - 2.0f * x); }
    static constexpr float kLeast = 0.055f;
    WindHabits my; Random rng; WindStroke stroke;
    Wander pitchSlow, pitchFast, breathSlow, breathFast;
    float rate = 1500.0f, dt = 1.0f / 1500.0f;
    float key = 60.0f, playing = 60.0f, from = 60.0f, wanted = 0.0f, now = -100.0f, age = 0.0f, noteAge = 0.0f, waiting = 0.0f, stopAt = 0.0f, leaving = 0.0f;
    float dipped = 1.0f, scoop = 0.0f, lean = 0.0f, leanDb = 0.0f, vibPhase = 0.0f, vibDeep = 1.0f, vibSpeed = 1.0f, lively = 1.0f, trillPhase = 0.0f, shakePhase = 0.0f, flutterPhase = 0.0f, growlPhase = 0.0f;
    bool sounding = false, started = false, joined = false, soft = false, ending = false, cut = false;
};

} // namespace vaskikas::dsp
