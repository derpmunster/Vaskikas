/*
  ==============================================================================
    Vaskikas - ToneFilter.h

    The kinds of filter that Type offers, for the synth and for whoever blows.

    ToneCurve is what the synth goes through when Type is not the ladder of
    LadderFilter.h: one control block of a state variable filter (Zavalishin,
    "The Art of VA Filter Design", ch. 4).

    OvertoneFilter is what a note of the players or of the organ goes through.
    They are drawn overtone by overtone (WindDrawn.h, PipeOrgan.h), so it is no
    filter that sound runs through, but a figure for each overtone: how much of
    it such a filter lets by. It remembers nothing and cannot ring or click, and
    every note has its own.

    A player has a breath and a mouthpiece, and no filter: the presets were made,
    and approved, without one, whatever their Cutoff says. So a low-pass rests as
    long as Cutoff stands where the preset has it (its home), and every sample
    stays what it was. From there down it closes, all the way to the left end of
    the knob; from there up the sound gets brighter. The other kinds are always
    there once they are chosen, at the frequency that Cutoff names.
  ==============================================================================
*/
#pragma once

#include "DspUtils.h"
#include "Four.h"

namespace vaskikas::dsp
{

/** New kinds at the end only: projects and presets store the number. */
enum class FilterType { lowpass24 = 0, lowpass12, bandpass, highpass, notch, count };
inline constexpr const char* kFilterTypeNames[(size_t) FilterType::count] = { "Low-pass 24 dB", "Low-pass 12 dB", "Band-pass", "High-pass", "Notch" };
inline constexpr bool isLowpass (int type) noexcept { return type == (int) FilterType::lowpass24 || type == (int) FilterType::lowpass12; }

/** Where a filter stands that is asked for so many Hertz by a note of that pitch. No setting is silent: a low-pass and
    a band-pass never go below the note, and a high-pass and a band-pass never leave it altogether. */
inline float filterStandsAt (int type, float wantedHz, float noteHz, float sr) noexcept
{
    float hz = std::max (10.0f, wantedHz);
    const auto notUnder = [&hz] (float least) { hz = std::sqrt (hz * hz + least * least); };
    const auto notOver  = [&hz] (float most)  { hz = hz * most / std::sqrt (hz * hz + most * most); };
    if (type == (int) FilterType::highpass) notOver (6.0f * noteHz);
    else if (type == (int) FilterType::bandpass) { notOver (std::max (12.0f * noteHz, 3000.0f)); notUnder (0.8f * noteHz); }
    else if (isLowpass (type)) notUnder (0.8f * noteHz);
    return std::min (sr * 0.45f, hz);
}

/** What is left of a sound comes up a little, so that a turn of the knob changes the color more than the loudness. */
inline float filterLift (int type, float standsAt, float noteHz) noexcept
{
    if (type == (int) FilterType::highpass) return dbToGain (2.0f * clampf (std::log2 (standsAt / noteHz), 0.0f, 4.0f));
    if (type == (int) FilterType::bandpass) return dbToGain (4.0f + 1.5f * clampf (std::log2 (standsAt / noteHz), 0.0f, 4.0f));
    return 1.0f;
}

/** How much the two halves of a filter ring: 1 / Q of each. (Resonance goes to 0.2: 0.63 of the way. 24 dB are the two halves of a Butterworth filter, the first of which can ring.) */
inline float filterRing (int type, float resonance01) noexcept
{
    const float r = 1.0f - std::exp (-5.0f * clampf (resonance01, 0.0f, 0.95f));
    return type == (int) FilterType::lowpass24 ? 0.7654f * (1.0f - 0.8f * r) : 1.4142f * (1.0f - 0.85f * r);
}
inline constexpr float kFilterSecond = 1.8478f;

//==============================================================================
class ToneCurve
{
public:
    /** What one stage remembers. */
    struct State { float a = 0.0f, b = 0.0f; };

    void reset() noexcept { primed = false; }

    /** Once per control block. */
    void setBlock (int filterType, float hz, float resonance01, float sr, int n) noexcept
    {
        type = filterType;
        const float to = std::tan (kPi * clampf (hz, 10.0f, sr * 0.45f) / sr);
        if (! primed) { g = to; primed = true; }
        const float step = (to - g) / (float) std::max (1, n);
        k[0] = filterRing (type, resonance01);
        k[1] = kFilterSecond;
        for (int s = 0; s < stages(); ++s)
        {
            float at = g;
            for (int i = 0; i < n; ++i)
            {
                at += step;
                a1[s][i] = 1.0f / (1.0f + at * (at + k[s]));
                a2[s][i] = at * a1[s][i];
                a3[s][i] = at * a2[s][i];
            }
        }
        g = to;
    }

    int stages() const noexcept { return type == (int) FilterType::lowpass24 ? 2 : 1; }

    /** Sample i of this block. state: one for every stage. */
    float process (float x, State* state, int i) const noexcept
    {
        for (int s = 0; s < stages(); ++s)
        {
            auto& z = state[s];
            const float v3 = x - z.b, v1 = a1[s][i] * z.a + a2[s][i] * v3, v2 = z.b + a2[s][i] * z.a + a3[s][i] * v3;
            z.a = 2.0f * v1 - z.a;
            z.b = 2.0f * v2 - z.b;
            x = isLowpass (type) ? v2 : type == (int) FilterType::bandpass ? k[0] * v1 : type == (int) FilterType::highpass ? x - k[0] * v1 - v2 : x - k[0] * v1;
        }
        return x;
    }

private:
    int   type = 0;
    float g = 0.1f, k[2] = { 1.4142f, kFilterSecond };
    float a1[2][kControlBlock] = {}, a2[2][kControlBlock] = {}, a3[2][kControlBlock] = {};
    bool  primed = false;
};

//==============================================================================
/** The filter as the knobs have it, for everybody. */
struct FilterSetting
{
    int   type = 0;
    float cutoffHz = 3500.0f, homeHz = 0.0f;       // Cutoff now, and where the preset has it (0: here)
    float resonance = 0.0f, keyTrack = 0.0f;
    float envelopeOctaves = 0.0f, velocityOctaves = 0.0f;
};

/** What one note adds to that. */
struct FilterOfNote
{
    float octaves = 0.0f;                          // pressure, brightness and matrix
    float envelope = 0.0f, velocity = 1.0f;        // the filter envelope now
    float pitch = 60.0f;
};

class OvertoneFilter
{
public:
    /** A new note where there was silence. */
    void rest() noexcept { now = before = {}; mix = 1.0f; fresh = true; }

    /** Once per control block. False: it rests, and the note is to be drawn as it is. */
    bool set (const FilterSetting& all, const FilterOfNote& note, float sr, float seconds) noexcept
    {
        const float home  = all.homeHz > 0.0f ? all.homeHz : all.cutoffHz;
        const float moved = std::log2 (std::max (10.0f, all.cutoffHz) / std::max (10.0f, home));
        const int   kind  = ! isLowpass (all.type) || std::abs (moved) > kStill ? all.type : kOpen;
        // (in, out, or over to another kind within a hundredth of a second, and one such way after the other)
        if (fresh) { now.kind = kind; mix = 1.0f; fresh = false; }
        else if (mix < 1.0f) mix = std::min (1.0f, mix + seconds / kTakes);
        else if (kind != now.kind) { before = now; now = {}; now.kind = kind; mix = std::min (1.0f, seconds / kTakes); }
        if (now.kind == kOpen) return mix < 1.0f;
        if (now.kind == kind) shape (all, note, home, moved, sr);          // (else it is on its way to what was asked for a moment ago)
        return true;
    }

    /** How much it lets by of an overtone at hz ... */
    float gain (float hz) const noexcept { float x[Four::kSize]; both (Four (hz)).to (x); return x[0]; }
    /** ... and of all of a note: out k is that of hz * (k + 1). Four at a time: out has room for count rounded up. */
    void gains (float hz, int count, float* out) const noexcept
    {
        Four at = Four::of (hz, 2.0f * hz, 3.0f * hz, 4.0f * hz); const Four on (4.0f * hz);
        for (int k = 0; k < count; k += Four::kSize) { both (at).to (out + k); at = at + on; }
    }
    /** What the rest comes up by, for whoever does not measure what is gone. */
    float lift() const noexcept { return before.lift + mix * (now.lift - before.lift); }

private:
    static constexpr int   kOpen = -1;             // no filter at all
    static constexpr float kStill = 0.01f;         // octaves: a knob that a host has rounded has not been moved
    static constexpr float kTakes = 0.012f;        // seconds
    static constexpr float kLeast = 40.0f;         // Hz, the left end of Cutoff
    static constexpr float kTop = 4000.0f;         // Hz, where it closes from
    static constexpr float kDeep = 150.0f;         // Hz: low brass has next to nothing below its second overtone
    static constexpr float kBrighter = 12.0f;      // dB that high overtones get with Cutoff at the right end

    /** One filter, as the square of what it does to a frequency. */
    struct Shape
    {
        int   kind = kOpen;
        float inverse = 1.0e-9f, ring0 = 1.0f, ring1 = 1.0f, from = 0.0f, to = 0.0f, lift = 1.0f;
        Four at (Four hz) const noexcept
        {
            const Four one (1.0f), ff = hz * hz;
            if (kind == kOpen) return one;
            const Four x = ff * Four (inverse), apart = (one - x) * (one - x), under = apart + Four (ring0) * x;
            switch (kind)
            {
                case (int) FilterType::lowpass24: return root ((one + ff * Four (from)) / ((one + ff * Four (to)) * under * (apart + Four (ring1) * x)));
                case (int) FilterType::lowpass12: return root ((one + ff * Four (from)) / ((one + ff * Four (to)) * under));
                case (int) FilterType::bandpass:  return root (Four (ring0) * x / under);
                case (int) FilterType::highpass:  return x * root (one / under);
                default:                          return root (apart / under);
            }
        }
    };

    Four both (Four hz) const noexcept { const Four to = now.at (hz); if (mix >= 1.0f) return to; const Four was = before.at (hz); return was + Four (mix) * (to - was); }

    void shape (const FilterSetting& all, const FilterOfNote& note, float home, float moved, float sr) noexcept
    {
        const float noteHz = midiNoteToHz (note.pitch), octaves = note.octaves + all.keyTrack * (note.pitch - 60.0f) * (1.0f / 12.0f);
        float hz, louder = 1.0f; now.from = now.to = 0.0f;
        if (isLowpass (now.kind))
        {
            // Closing: from wide open at home to 40 Hz at the left end, whatever home is. Most of what a player blows lies below
            // 3 kHz: the filter is soon down there, so that the first turn of the knob is heard.
            const float down = clampf (std::log (std::max (kLeast, all.cutoffHz) / kLeast) / std::max (0.1f, std::log (home / kLeast)), 0.0f, 1.0f);
            const float in   = clampf (-moved, 0.0f, 1.0f);           // (how much of a filter it is by now: all of one an octave down)
            // The envelope and the velocity close it from where the knob has it, where they open the synth's: so Cutoff is
            // heard from the first turn on, however far the envelope would open a filter.
            const float env  = all.envelopeOctaves > 0.0f ? (note.envelope - 1.0f) * all.envelopeOctaves : note.envelope * all.envelopeOctaves;
            const float adds = octaves + env + (note.velocity - 1.0f) * all.velocityOctaves;
            hz = kLeast * std::pow (kTop / kLeast, down) * std::exp2 (in * adds + (1.0f - in) * (1.0f - in) * 2.0f);
            hz = std::sqrt (hz * hz + kDeep * kDeep);
            if (moved > 0.0f)
            {
                // Opening: the overtones come up, from the second on and the higher the more.
                const float most = dbToGain (kBrighter * clampf (moved / std::max (0.3f, std::log2 (18000.0f / home)), 0.0f, 1.0f)), corner = 1.5f * noteHz;
                now.from = 1.0f / (corner * corner); now.to = now.from / (most * most); louder = std::pow (most, -0.3f);
            }
        }
        else hz = all.cutoffHz * std::exp2 (octaves + note.envelope * all.envelopeOctaves + note.velocity * all.velocityOctaves);
        const float at = filterStandsAt (now.kind, hz, noteHz, sr), ring = filterRing (now.kind, all.resonance);
        now.inverse = 1.0f / (at * at); now.ring0 = ring * ring; now.ring1 = kFilterSecond * kFilterSecond;
        now.lift = isLowpass (now.kind) ? louder * dbToGain (1.2f * clampf (std::log2 (1500.0f / at), 0.0f, 5.0f)) : filterLift (now.kind, at, noteHz);
    }

    Shape now, before;
    float mix = 1.0f;
    bool  fresh = true;
};

} // namespace vaskikas::dsp
