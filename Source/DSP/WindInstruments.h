/*
  ==============================================================================
    Vaskikas - WindInstruments.h

    The instruments: for each its tone, its life and the habits of its players,
    and WindPart, one player with their instrument.
  ==============================================================================
*/
#pragma once

#include <cstdio>
#include <cstring>
#include <string>
#include <map>
#include <algorithm>
#include "WindDrawn.h"
#include "WindTubes.h"

namespace vaskikas::dsp
{

struct WindInstrument { const char* name; const windtone::Tone* tone; WindLife life; WindHabits habits; TubeKind tube; };

inline WindInstrument* windInstruments() noexcept
{
    static WindInstrument all[]
    {
        { "clarinet", &windtone::clarinet, { .lowSlow = 0.25f, .highSlow = 1.3f, .lowFast = 0.12f, .highFast = 0.7f },
          { .rise = 0.007f, .settle = 0.05f, .under = 0.0f, .scoopMean = -3.0f, .scoopSpread = 6.0f, .scoopTime = 0.05f, .trendCents = 7.0f, .trendDb = 2.4f, .slowCents = 0.7f, .fastCents = 0.2f, .slowDb = 0.3f, .fastDb = 0.08f, .fall = 0.020f }, TubeKind::reed },
        { "trumpet", &windtone::trumpet, { .lowSlow = 0.4f, .highSlow = 1.8f, .lowFast = 0.3f, .highFast = 1.4f, .lateDb = 5.0f, .lateTime = 0.07f },
          { .rise = 0.008f, .settle = 0.06f, .under = 2.5f, .scoopMean = -26.0f, .scoopSpread = 20.0f, .scoopTime = 0.035f, .trendCents = 9.0f, .trendDb = 4.0f, .slowCents = 1.3f, .fastCents = 0.5f, .slowDb = 0.6f, .fastDb = 0.12f,
            .vibRate = 5.3f, .vibCents = 1.5f, .vibDb = 0.2f, .fall = 0.024f }, TubeKind::lips },
        { "flute", &windtone::flute, { .lowSlow = 0.8f, .highSlow = 1.8f, .lowFast = 0.7f, .highFast = 1.8f, .lateDb = 6.0f, .lateTime = 0.05f },
          { .rise = 0.016f, .settle = 0.05f, .under = 2.0f, .scoopMean = -10.0f, .scoopSpread = 8.0f, .scoopTime = 0.06f, .trendCents = 11.0f, .trendDb = 5.0f, .slowCents = 1.8f, .fastCents = 0.4f, .slowDb = 0.6f, .fastDb = 0.2f,
            .vibRate = 5.2f, .vibCents = 3.5f, .vibDb = 1.0f, .vibFrom = 0.15f, .vibGrow = 0.4f, .fall = 0.030f }, TubeKind::jet },
    };
    return all;
}
inline constexpr int kWindInstruments = 3;
inline int windInstrument (const char* name) noexcept
{
    for (int i = 0; i < kWindInstruments; ++i) if (! std::strcmp (windInstruments()[i].name, name)) return i;
    return -1;
}

/** A tube is not in tune by itself, nor as loud or as bright as the instrument: this listens to one held key and says what to put right
    (cents, gain, and a filter that gives every overtone the strength of the recorded one). For the trial, slow. */
inline TubeSettings settle (TubeKind kind, const windtone::Tone& tone, int key, double sampleRate, void (*set) (WindTube&))
{
    TubeSettings s; const std::string kept = std::string ("/tmp/tube_") + std::to_string ((int) kind) + "_" + std::to_string (key) + ".bin";      // (the trial only)
    if (FILE* f = std::fopen (kept.c_str(), "rb")) { s.shape.resize (511); const bool ok = std::fread (&s.tune, 4, 1, f) == 1 && std::fread (s.shape.data(), 4, 511, f) == 511; std::fclose (f); if (ok) return s; }
    const int block = 32, n = (int) sampleRate / 2; std::vector<float> o ((size_t) n + 4096); const float hz = midiNoteToHz ((float) key);
    for (int round = 0; round < 4; ++round)
    {
        WindTube t; t.prepare (sampleRate, block, 5); t.become (kind); set (t); t.tune = s.tune; std::fill (o.begin(), o.end(), 0.0f);
        for (int b = 0; b * block + block <= n; ++b) { Blow w; w.midi = (float) key; w.level = 0.0f; w.since = (float) (b * block / sampleRate); t.render (w, o.data() + b * block, 1.0f); }
        const float* x = o.data() + n / 2; const int half = n / 2 - 2400; double best = -1e9, at = 0;                      // the pitch: where the overtones are strongest
        for (double c = -80; c <= 80; c += round < 2 ? 4 : 1)
        {
            double e = 0; for (int k = 1; k <= 4; ++k) { double C = 0, D = 0; const double w = 6.283185307 * hz * k * std::exp2 (c / 1200) / sampleRate; for (int i = 0; i < half; i += 1) { const double h = 0.5 - 0.5 * std::cos (6.283185307 * i / half); C += h * x[i] * std::cos (w * i); D += h * x[i] * std::sin (w * i); } e += C * C + D * D; }
            if (e > best) { best = e; at = c; }
        }
        if (round < 3) { s.tune -= (float) at; continue; }
        // How strong each overtone came out, and should be.
        const int row = std::clamp (key - tone.low, 0, tone.keys - 1) * (windtone::kOvertones + windtone::kNoiseBands), most = std::min (windtone::kOvertones, (int) (0.42 * sampleRate / hz));
        std::vector<double> fix ((size_t) most); double strongest = -200;
        for (int k = 0; k < most; ++k)
        {
            double C = 0, D = 0; const double w = 6.283185307 * hz * (k + 1) * std::exp2 (at / 1200) / sampleRate; for (int i = 0; i < half; ++i) { const double h = 0.5 - 0.5 * std::cos (6.283185307 * i / half); C += h * x[i] * std::cos (w * i); D += h * x[i] * std::sin (w * i); }
            const double got = 20 * std::log10 (std::sqrt (C * C + D * D) * 4 / half + 1e-9), want = -20 + tone.base[row + k] / 1.5; fix[(size_t) k] = want - got; strongest = std::max (strongest, fix[(size_t) k] + (tone.base[row + k] / 1.5 > -25 ? 0 : -300));
        }
        for (auto& v : fix) v = std::min (v, strongest);
        constexpr int taps = 511; s.shape.assign (taps, 0.0f);                                                                       // a filter through those points
        for (int i = 0; i < taps; ++i)
        {
            const double m = i - taps / 2; double y = 0; const int grid = 512;
            for (int g = 0; g < grid; ++g)
            {
                const double f = (g + 0.5) * 0.5 / grid, u = f * sampleRate / hz - 1.0; const int a = std::clamp ((int) std::floor (u), 0, most - 1), b = std::min (a + 1, most - 1); const double q = std::clamp (u - a, 0.0, 1.0);
                y += std::pow (10.0, 0.05 * (fix[(size_t) a] * (1 - q) + fix[(size_t) b] * q)) * std::cos (6.283185307 * f * m) / grid;
            }
            s.shape[(size_t) i] = (float) (y * (0.5 + 0.5 * std::cos (3.14159265 * m / (taps / 2 + 1))));
        }
    }
    if (FILE* f = std::fopen (kept.c_str(), "wb")) { std::fwrite (&s.tune, 4, 1, f); std::fwrite (s.shape.data(), 4, 511, f); std::fclose (f); }
    return s;
}

/** One player with an instrument. */
class WindPart
{
public:
    void prepare (double sampleRate, int blockSize, uint32_t seed) noexcept
    {
        block = blockSize; rate = sampleRate; player.prepare (sampleRate, block, seed); drawn.prepare (sampleRate, block, seed ^ 0xA5A5u); tube.prepare (sampleRate, block, seed ^ 0x5A5Au);
    }
    void become (int instrument, bool asTube) noexcept
    {
        const auto& w = windInstruments()[instrument]; player.habitsOf (w.habits); drawn.become (*w.tone, w.life); tube.become (w.tube); useTube = asTube; which = instrument; settings.clear();
    }
    void begin (float key, float level, bool slurred)
    {
        if (useTube) { next = (int) key; if (! settings.count (next)) settings[next] = settle (windInstruments()[which].tube, *windInstruments()[which].tone, next, rate, set); tubeSet = set; }
        player.begin (key, level, slurred);
    }
    void (*set) (WindTube&) = [] (WindTube&) {}; void (*tubeSet) (WindTube&) = nullptr;
    void end() noexcept { player.end(); }
    /** How long before the beat a note has to be asked for, so that it is heard on it; and how much sooner than written it is let go. */
    float leadTime() const noexcept { return windInstruments()[which].habits.lead; }
    float earlyTime() const noexcept { return windInstruments()[which].habits.early; }
    void render (float* out, float gain) noexcept
    {
        const Blow b = player.next();
        if (useTube)
        {
            if (b.fresh || shape == nullptr) { if (settings.empty()) return; shape = &settings[next]; tube.tune = shape->tune; if (tubeSet) tubeSet (tube); }
            std::memmove (dry, dry + block, sizeof (float) * 511); std::fill (dry + 511, dry + 511 + block, 0.0f); tube.render (b, dry + 511, gain); drawn.overtones = false; drawn.render (b, out, gain);
            for (int i = 0; i < block; ++i) { float y = 0; for (int k = 0; k < 511; ++k) y += dry[i + 1 + k] * shape->shape[(size_t) k]; out[i] += y; }
        }
        else drawn.render (b, out, gain);
    }

private:
    WindPlayer player; DrawnWind drawn; WindTube tube; int block = 32, which = 0, next = 0; double rate = 44100; bool useTube = false; std::map<int, TubeSettings> settings; const TubeSettings* shape = nullptr; float dry[1024] {};
};

} // namespace vaskikas::dsp
