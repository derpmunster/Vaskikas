/*
  ==============================================================================
    Vaskikas - Hybrid.h

    Where the players and the synth become one instrument.

      One Breath    every synth voice takes its loudness and the small moves of its pitch from the player who has the same key
      Horn          the synth is blown through a bell: loud waves steepen on their way as they do in brass, and then
                    the instrument's own resonances (the average of its measured overtones) color them
      Start From    the players give the start and the synth the rest, or the other way round
      Machine tones waves of a synth that a player can blow: Second Instrument has them after the real ones

    With the knobs at nothing none of it is in the sound: every part steps out of the way sample for sample.
  ==============================================================================
*/
#pragma once

#include "DspUtils.h"
#include "WindInstruments.h"
#include <array>
#include <vector>

namespace vaskikas::dsp
{

/** What the player of a key does right now. */
struct KeyBreath { bool found = false; float db = -100.0f, semis = 0.0f; };

struct HybridParams
{
    float oneBreath = 0.0f;          // 0 the synth has its own envelope .. 1 it breathes with the players
    float horn      = 0.0f;          // how much of the bell the synth goes through
    int   bell      = 0;             // 0 the instrument that plays, else 1 + an instrument
    float brass     = 0.4f;          // how much loud waves steepen in it
    float start     = 0.0f;          // -1 the synth starts and the players go on .. 1 the players start and the synth goes on
    float startTime = 0.25f;         // seconds
};

/** How much of a note's first part and of the rest each side has. x: seconds since the start, 0..1 of startTime. */
inline float hybridShare (float start, float seconds, float startTime, bool players) noexcept
{
    if (std::abs (start) < 0.001f) return 1.0f;
    const float x = clampf (seconds / std::max (0.01f, startTime), 0.0f, 1.0f), turn = 1.5707963f * x * x * (3.0f - 2.0f * x);
    const bool fades = players == (start > 0.0f); const float to = fades ? std::cos (turn) : std::sin (turn);
    return 1.0f + std::abs (start) * (to - 1.0f);
}

//==============================================================================
// Machine tones: the waves of a synth in the form of a wind instrument's table, so that a player can blow them.
struct MachineTone { const char* id; const char* name; const char* about; };
inline constexpr int kMachineTones = 8;
inline constexpr MachineTone kMachineToneList[kMachineTones]
{
    { "saw",    "Saw Wave",    "Every overtone, as an analog synth has it" },
    { "square", "Square Wave", "Every second overtone: hollow, near to a clarinet" },
    { "pulse",  "Thin Pulse",  "Nasal and narrow" },
    { "soft",   "Soft Sine",   "Hardly any overtones: a tone that only breathes" },
    { "glass",  "Glass",       "A few high overtones over an empty middle" },
    { "ah",     "Voice Ah",    "The two peaks of an open vowel" },
    { "oo",     "Voice Oo",    "The peaks of a round vowel" },
    { "bars",   "Drawbars",    "Eight sine waves of an electric organ" },
};

class MachineTables
{
public:
    static const windtone::Tone& get (int which) noexcept { static const MachineTables all; return all.tones[(size_t) std::min (kMachineTones - 1, std::max (0, which))]; }

private:
    static constexpr int kRow = windtone::kOvertones + windtone::kNoiseBands, kKeys = 97, kLow = 12;
    static float peak (float hz, float at, float wide) noexcept { const float d = (hz - at) / wide; return 1.0f / (1.0f + d * d); }
    static float strength (int which, int h, float hz) noexcept
    {
        const float n = (float) h;
        switch (which)
        {
            case 0:  return 1.0f / n;
            case 1:  return (h & 1) ? 1.0f / n : 0.0f;
            case 2:  return std::abs (std::sin (3.14159265f * 0.12f * n)) / n;
            case 3:  return h == 1 ? 1.0f : h <= 4 ? 0.06f / (n * n) : 0.0f;
            case 4:  return h == 1 ? 1.0f : h == 4 ? 0.22f : h == 9 ? 0.16f : h == 14 ? 0.07f : h == 21 ? 0.03f : 0.0f;
            case 5:  return (peak (hz, 700.0f, 90.0f) + 0.7f * peak (hz, 1150.0f, 110.0f) + 0.25f * peak (hz, 2700.0f, 200.0f) + 0.03f) / std::sqrt (n);
            case 6:  return (peak (hz, 320.0f, 70.0f) + 0.25f * peak (hz, 800.0f, 90.0f) + 0.03f * peak (hz, 2400.0f, 200.0f) + 0.012f) / std::sqrt (n);
            default: return h == 1 ? 1.0f : h == 2 ? 0.8f : h == 3 ? 0.6f : h == 4 ? 0.5f : h == 6 ? 0.3f : h == 8 ? 0.35f : 0.0f;
        }
    }
    MachineTables()
    {
        for (int t = 0; t < kMachineTones; ++t)
        {
            auto& b = base[(size_t) t]; auto& s = slope[(size_t) t]; b.assign ((size_t) (kKeys * kRow), (std::int8_t) -120); s.assign ((size_t) (kKeys * kRow), 0);
            for (int k = 0; k < kKeys; ++k)
            {
                const float hz = midiNoteToHz ((float) (kLow + k)); float power = 0.0f, a[windtone::kOvertones];
                for (int h = 0; h < windtone::kOvertones; ++h) { a[h] = strength (t, h + 1, hz * (float) (h + 1)); power += a[h] * a[h]; }
                for (int h = 0; h < windtone::kOvertones; ++h)
                {
                    const float db = 20.0f * std::log10 (std::max (1.0e-6f, a[h] / std::sqrt (power)));
                    b[(size_t) (k * kRow + h)] = (std::int8_t) std::lround (1.5f * clampf (db, -80.0f, 6.0f));
                    s[(size_t) (k * kRow + h)] = (std::int8_t) std::lround (4.0f * std::min (10.0f, 2.2f * std::log2 ((float) h + 1.0f)));      // (blown harder it opens, as a filter would)
                }
            }
            tones[(size_t) t] = windtone::Tone { kLow, kKeys, -20.0f, 12.0f, b.data(), s.data() };
        }
    }
    std::array<std::vector<std::int8_t>, kMachineTones> base, slope; std::array<windtone::Tone, kMachineTones> tones {};
};

//==============================================================================
/** The synth's way through a bell. Stereo. */
class SynthHorn
{
public:
    static constexpr int kPoints = 12;

    void prepare (float sampleRate) noexcept
    {
        sr = sampleRate; longest = 16.0f * sr / 48000.0f;
        for (int i = 0; i < kPoints; ++i) hz[i] = std::min (0.42f * sr, 120.0f * std::pow (1.5f, (float) i));
        for (int w = 0; w < kWindInstruments; ++w) listen (w);
        // How much a peak at one point also lifts the others (in dB, for a small peak).
        for (int j = 0; j < kPoints; ++j) { Peak p; p.set (hz[j], 6.0f, sr); for (int i = 0; i < kPoints; ++i) leaks[i][j] = p.at (hz[i], sr) / 6.0f; }
        reset();
    }
    void reset() noexcept
    {
        for (auto& c : ring) std::fill (std::begin (c), std::end (c), 0.0f);
        for (auto& p : peaks) p = {};
        for (auto& g : gains) g = 0.0f;
        amount = 0.0f; steep = 0.0f; loudIn = loudOut = 1.0e-8f; level = 1.0f; at = 0; ran = false;
        for (int c = 0; c < 2; ++c) last[c] = low1[c] = low2[c] = low3[c] = 0.0f;
    }
    /** What the bell does to a tone at one frequency, dB (tests, window). */
    float bellAt (int instrument, int point) const noexcept { return bells[instrument][point]; }
    float pointHz (int point) const noexcept { return hz[point]; }

    void process (float* l, float* r, int n, float wanted, float brass, int instrument, const float* mute, float muted) noexcept
    {
        if (wanted < 0.0005f && amount < 0.0005f) { if (ran) reset(); return; }
        ran = true; const float near = 1.0f - std::exp (-(float) n / (0.015f * sr)), before = amount, steepBefore = steep;
        amount += (wanted - amount) * near; steep += (brass - steep) * near;
        const auto& bell = bells[std::min (kWindInstruments - 1, std::max (0, instrument))];
        float target[kPoints], solved[kPoints];
        for (int i = 0; i < kPoints; ++i) { target[i] = clampf (bell[i] + (mute != nullptr ? muted * WindColor::along (mute, hz[i]) : 0.0f), -30.0f, 14.0f); solved[i] = target[i]; }
        for (int turn = 0; turn < 6; ++turn) for (int i = 0; i < kPoints; ++i) { float others = 0.0f; for (int j = 0; j < kPoints; ++j) if (j != i) others += leaks[i][j] * solved[j]; solved[i] = clampf (target[i] - others, -24.0f, 18.0f); }
        for (int i = 0; i < kPoints; ++i) { const float to = amount * solved[i]; if (std::abs (to - gains[i]) > 0.01f) { gains[i] += (to - gains[i]) * near; peaks[i].set (hz[i], gains[i], sr); } }
        // (nothing gets out of a horn above some 7 kHz; and what does not go in cannot fold back)
        const float dull = 1.0f - std::exp (-6.2831853f * (7000.0f + 60000.0f * (1.0f - amount) * (1.0f - amount)) / sr);
        float in = 0.0f, out = 0.0f; const float per = 1.0f / (float) n, levelBefore = level;
        // Loud air is quicker than quiet air: the front of a wave gets steeper on its way through a long tube.
        for (int i = 0; i < n; ++i)
        {
            const float f = (float) (i + 1) * per, a = before + (amount - before) * f, far = longest * std::min (1.0f, 25.0f * a), push = 3.2f * a * (steepBefore + (steep - steepBefore) * f) * longest;
            float* both[2] { l + i, r + i };
            for (int c = 0; c < 2; ++c)
            {
                const float x = *both[c]; in += x * x; low1[c] += (x - low1[c]) * dull; low2[c] += (low1[c] - low2[c]) * dull; ring[c][at & kMask] = low2[c];
                const float d = clampf (far - push * std::tanh (3.0f * last[c]) * 0.35f, 0.0f, 2.0f * longest); float y = read (c, d); last[c] = y;
                for (auto& p : peaks) y = p.run (c, y);
                low3[c] += (y - low3[c]) * dull; y = low3[c];
                out += y * y; *both[c] = y * (levelBefore + (level - levelBefore) * f);
            }
            ++at;
        }
        const float slow = 1.0f - std::exp (-(float) n / (0.08f * sr)); loudIn += (in * per - loudIn) * slow; loudOut += (out * per - loudOut) * slow;
        level = loudIn > 1.0e-9f ? clampf (std::sqrt (loudIn / std::max (loudOut, 1.0e-10f)), 0.25f, 6.0f) : level;
    }

private:
    struct Peak
    {
        float b0 = 1.0f, b1 = 0.0f, b2 = 0.0f, a1 = 0.0f, a2 = 0.0f, z1[2] {}, z2[2] {};
        void set (float f, float db, float rate) noexcept
        {
            const float A = std::pow (10.0f, db / 40.0f), w = 6.2831853f * f / rate, al = std::sin (w) / (2.0f * 1.9f), c = std::cos (w), n = 1.0f / (1.0f + al / A);
            b0 = (1.0f + al * A) * n; b1 = a1 = -2.0f * c * n; b2 = (1.0f - al * A) * n; a2 = (1.0f - al / A) * n;
        }
        float run (int c, float x) noexcept { const float y = b0 * x + z1[c]; z1[c] = b1 * x - a1 * y + z2[c]; z2[c] = b2 * x - a2 * y; return y; }
        float at (float f, float rate) const noexcept
        {
            const float w = 6.2831853f * f / rate, c1 = std::cos (w), s1 = std::sin (w), c2 = std::cos (2.0f * w), s2 = std::sin (2.0f * w);
            const float nr = b0 + b1 * c1 + b2 * c2, ni = b1 * s1 + b2 * s2, dr = 1.0f + a1 * c1 + a2 * c2, di = a1 * s1 + a2 * s2;
            return 10.0f * std::log10 ((nr * nr + ni * ni) / (dr * dr + di * di));
        }
    };
    /** An instrument's resonances: its overtones against those of a saw, over all of its keys. */
    void listen (int w) noexcept
    {
        const auto& t = *windInstruments()[w].tone; float top = -100.0f;
        for (int i = 0; i < kPoints; ++i)
        {
            float sum = 0.0f, many = 0.0f;
            for (int k = 0; k < t.keys; ++k)
            {
                const float f0 = midiNoteToHz ((float) (t.low + k)); const int row = k * (windtone::kOvertones + windtone::kNoiseBands);      // (as it is when it is blown hard)
                for (int h = 0; h < windtone::kOvertones; ++h)
                {
                    const float far = std::abs (std::log2 (f0 * (float) (h + 1) / hz[i])) / 0.4f; if (far >= 1.0f) continue;
                    sum += (1.0f - far) * ((float) t.base[row + h] / 1.5f + 0.25f * 0.9f * (float) t.slope[row + h] + 20.0f * std::log10 ((float) (h + 1))); many += 1.0f - far;
                }
            }
            bells[w][i] = many > 0.0f ? sum / many : -100.0f;
        }
        for (int i = kPoints - 2; i >= 0; --i) if (bells[w][i] < -99.0f) bells[w][i] = bells[w][i + 1] - 5.0f;      // (under its lowest note a bell lets nothing out)
        for (int i = 1; i < kPoints; ++i) if (bells[w][i] < -99.0f) bells[w][i] = bells[w][i - 1] - 6.0f;
        for (int i = 0; i < kPoints; ++i) top = std::max (top, bells[w][i]);
        for (int i = 0; i < kPoints; ++i) bells[w][i] = std::max (-26.0f, bells[w][i] - top + 6.0f);
    }
    float read (int c, float d) const noexcept
    {
        const int i = (int) d; const float f = d - (float) i; const auto s = [&] (int k) { return ring[c][(at - (uint32_t) k) & kMask]; };
        const float a = i > 0 ? s (i - 1) : s (0), b = s (i), e = s (i + 1), g = s (i + 2);
        return b + 0.5f * f * (e - a + f * (2.0f * a - 5.0f * b + 4.0f * e - g + f * (3.0f * (b - e) + g - a)));
    }

    static constexpr uint32_t kMask = 255;
    float sr = 48000.0f, longest = 16.0f, amount = 0.0f, steep = 0.0f, loudIn = 0.0f, loudOut = 0.0f, level = 1.0f, last[2] {}, low1[2] {}, low2[2] {}, low3[2] {};
    float hz[kPoints] {}, gains[kPoints] {}, leaks[kPoints][kPoints] {}, bells[kWindInstruments][kPoints] {}, ring[2][kMask + 1] {};
    std::array<Peak, kPoints> peaks; uint32_t at = 0; bool ran = false;
};

} // namespace vaskikas::dsp
