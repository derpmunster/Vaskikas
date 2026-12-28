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
#include "WindFits.h"

namespace vaskikas::dsp
{

struct WindInstrument { const char* name; const windtone::Tone* tone; WindLife life; WindHabits habits; TubeKind tube; };

inline WindInstrument* windInstruments() noexcept
{
    using namespace windtone; using namespace windfit; using enum TubeKind;
    static WindInstrument all[]
    {
        { "trumpet",      &windtone::trumpet,      trumpetLife,    trumpetHabits,    lips },
        { "horn",         &windtone::horn,         hornLife,       hornHabits,       lips },
        { "trombone",     &windtone::trombone,     tromboneLife,   tromboneHabits,   lips },
        { "tuba",         &windtone::tuba,         tubaLife,       tubaHabits,       lips },
        { "flute",        &windtone::flute,        fluteLife,      fluteHabits,      jet  },
        { "oboe",         &windtone::oboe,         oboeLife,       oboeHabits,       cone },
        { "clarinet",     &windtone::clarinet,     clarinetLife,   clarinetHabits,   reed },
        { "bassoon",      &windtone::bassoon,      bassoonLife,    bassoonHabits,    cone },
        { "altosax",      &windtone::altosax,      altosaxLife,    altosaxHabits,    cone },
        { "barisax",      &windtone::barisax,      barisaxLife,    barisaxHabits,    cone },
        { "flugelhorn",   &windtone::flugelhorn,   flugelhornLife, flugelhornHabits, lips },
        { "baritone",     &windtone::baritone,     baritoneLife,   baritoneHabits,   lips },
        { "englishhorn",  &windtone::englishhorn,  englishhornLife, englishhornHabits, cone },
        { "bassclarinet", &windtone::bassclarinet, bassclarinetLife, bassclarinetHabits, reed },
        // Only single notes of these were at hand: they are played as their nearest relatives are.
        { "basstrombone", &windtone::basstrombone, tromboneLife,   tromboneHabits,   lips },
        { "sopranosax",   &windtone::sopranosax,   altosaxLife,    altosaxHabits,    cone },
        { "altoflute",    &windtone::altoflute,    fluteLife,      fluteHabits,      jet  },
    };
    return all;
}
inline constexpr int kWindInstruments = 17;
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
