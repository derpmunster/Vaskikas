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
};

/** A walk that is pulled back to nothing, with a spread of about 1. */
class Wander
{
public:
    void prepare (float controlRate, float seconds) noexcept { keep = std::exp (-1.0f / (controlRate * seconds)); add = std::sqrt (1.0f - keep * keep) * 1.7320508f; lag = 1.0f - std::exp (-1.0f / (controlRate * std::min (0.02f, 0.35f * seconds))); }
    void start (Random& r) noexcept { a = b = r.nextBipolar(); }
    float next (Random& r) noexcept { a = a * keep + add * r.nextBipolar(); b += (a - b) * lag; return b; }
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
    }
    void habitsOf (const WindHabits& h) noexcept { my = h; }

    /** level: dB against a middle loudness. slurred: no tongue, the breath goes on. */
    void begin (float midi, float level, bool slurred) noexcept
    {
        const bool going = sounding && slurred;
        key = midi; wanted = level;
        lean = rng.nextBipolar() + rng.nextBipolar(); leanDb = rng.nextBipolar() + rng.nextBipolar() - 0.6f;
        if (! going)
        {
            waiting = sounding || now > -40.0f ? kGap : 0.0f;       // the old note has to be gone before the tongue lets go
            scoop = my.scoopMean + my.scoopSpread * (rng.nextBipolar() + rng.nextBipolar()) * 0.8f;
            vibPhase = rng.nextUnipolar(); vibDeep = 0.5f + 0.9f * rng.nextUnipolar(); vibSpeed = 1.0f + 0.07f * rng.nextBipolar();
            lively = std::exp (0.45f * (rng.nextBipolar() + rng.nextBipolar()));
            pitchSlow.start (rng); breathSlow.start (rng); started = false;
        }
        sounding = true; age = going ? age : 0.0f; noteAge = 0.0f; slur = going;
    }
    void end() noexcept { sounding = false; }
    bool isSilent() const noexcept { return ! sounding && now < -85.0f; }
    bool isSounding() const noexcept { return sounding; }

    Blow next() noexcept
    {
        Blow b;
        if (sounding && waiting > 0.0f)
        {
            waiting -= dt; now += (-60.0f - now) * std::min (1.0f, dt / 0.012f);
            b.midi = playing; b.level = now; b.tongue = 1.0f; b.since = -waiting;
            return b;
        }
        if (sounding)
        {
            if (! started) { started = true; b.fresh = true; age = 0.0f; playing = key; now = std::max (now, -34.0f); }
            age += dt; noteAge += dt;
            playing += (key - playing) * std::min (1.0f, dt / 0.006f);
            const float in = clampf ((age - my.vibFrom) / my.vibGrow, 0.0f, 1.0f);
            vibPhase += dt * my.vibRate * vibSpeed; vibPhase -= std::floor (vibPhase);
            const float vib = std::sin (6.2831853f * vibPhase) * in * vibDeep;
            const float held = 1.0f - std::exp (-noteAge / 0.45f);
            const float stir = lively * (my.slowDb * breathSlow.next (rng) + my.fastDb * breathFast.next (rng)) + my.vibDb * vib;
            const float target = wanted - my.under * std::exp (-age / my.settle) + leanDb * my.trendDb * held * 0.7f + stir;
            b.stir = stir;
            now += (target - now) * std::min (1.0f, dt / my.rise);
            b.midi = playing + 0.01f * (scoop * std::exp (-age / my.scoopTime) + (lean * my.trendCents * 0.7f + my.creep) * (held - 0.3f) + lively * (my.slowCents * pitchSlow.next (rng) + my.fastCents * pitchFast.next (rng)) + my.vibCents * vib);
        }
        else
        {
            now += (-100.0f - now) * std::min (1.0f, dt * 12.0f / (my.fall * 100.0f));
            b.midi = playing;
        }
        b.level = now; b.since = age; b.lively = lively;
        return b;
    }

private:
    static constexpr float kGap = 0.030f;
    WindHabits my; Random rng;
    Wander pitchSlow, pitchFast, breathSlow, breathFast;
    float rate = 1500.0f, dt = 1.0f / 1500.0f;
    float key = 60.0f, playing = 60.0f, wanted = 0.0f, now = -100.0f, age = 0.0f, noteAge = 0.0f, waiting = 0.0f;
    float scoop = 0.0f, lean = 0.0f, leanDb = 0.0f, vibPhase = 0.0f, vibDeep = 1.0f, vibSpeed = 1.0f, lively = 1.0f;
    bool sounding = false, started = false, slur = false;
};

} // namespace vaskikas::dsp
