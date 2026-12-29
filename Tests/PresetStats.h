/*
  ==============================================================================
    Vaskikas - PresetStats.h

    Plays one chord through a preset and measures
    what comes out. The levelling tool (tools/preset_stats.cpp) and the render tests
    share it, so a preset is checked by the same measure it was levelled with.
  ==============================================================================
*/
#pragma once

#include "PresetLoader.h"
#include <memory>

namespace vaskikas::presets
{
constexpr double kStatsRate = 48000.0;

/** What one chord through a preset measures (the columns of tools/preset_stats.cpp). */
struct Stats { double peakDb = -200, loudDb = -200, lowPercent = 0, brightHz = 0, attack = 0, move = 0; bool finite = true; };

inline void renderChord (VaskikasEngine& e, double seconds, std::vector<float>& l, std::vector<float>& r, double& beat)
{
    const int block = 256;
    const int total = (int) (seconds * kStatsRate);
    float bl[block], br[block];
    for (int done = 0; done < total; done += block)
    {
        const int n = std::min (block, total - done);
        e.setTransport (120.0, beat, true);
        e.render (bl, br, n);
        beat += (double) n / kStatsRate * 2.0;
        l.insert (l.end(), bl, bl + n);
        r.insert (r.end(), br, br + n);
    }
}

/** One chord, held for four seconds and let go. key: the first of its four notes. keys and force: a cinematic hit is one key, and a hard one. */
inline Stats measureChord (VaskikasEngine& e, int octave, NoteKey key, double& beat, int keys = 4, float force = 0.7f)
{
    std::vector<float> L, R;
    const int chord[4] = { 48, 51, 55, 60 };
    for (int n = 0; n < keys; ++n) e.noteOn (key + (NoteKey) n, chord[n] + octave, force);
    renderChord (e, 4.0, L, R, beat);
    const size_t held = L.size();
    for (int n = 0; n < keys; ++n) e.noteOff (key + (NoteKey) n);
    renderChord (e, 1.0, L, R, beat);

    Stats s;
    float peak = 0.0f;
    for (size_t i = 0; i < L.size(); ++i)
    {
        s.finite = s.finite && std::isfinite (L[i]) && std::isfinite (R[i]);
        peak = std::max (peak, std::max (std::abs (L[i]), std::abs (R[i])));
    }
    s.peakDb = 20.0 * std::log10 (std::max (1e-9f, peak));

    const size_t win = (size_t) (0.2 * kStatsRate);
    double best = 0.0;
    std::vector<double> brights;
    for (size_t from = 0; from + win <= held; from += win / 2)
    {
        double sum = 0, diff = 0;
        for (size_t i = from; i < from + win; ++i)
        {
            const double m = 0.5 * ((double) L[i] + R[i]);
            const double before = i > 0 ? 0.5 * ((double) L[i - 1] + R[i - 1]) : 0.0;
            sum += 0.5 * ((double) L[i] * L[i] + (double) R[i] * R[i]);
            diff += (m - before) * (m - before);
        }
        best = std::max (best, std::sqrt (sum / (double) win));
        if (sum > 1e-9) brights.push_back (kStatsRate / (2.0 * 3.14159265) * std::sqrt (diff / sum));
    }
    s.loudDb = 20.0 * std::log10 (std::max (1e-9, best));

    // Low share: two one-pole lowpasses at 180 Hz in a row.
    {
        const double k = 1.0 - std::exp (-2.0 * 3.14159265 * 180.0 / kStatsRate);
        double a = 0, b = 0, low = 0, all = 0;
        for (size_t i = 0; i < held; ++i)
        {
            const double m = 0.5 * ((double) L[i] + R[i]);
            a += k * (m - a); b += k * (a - b);
            low += b * b; all += m * m;
        }
        s.lowPercent = 100.0 * low / std::max (1e-12, all);
    }
    if (! brights.empty())
    {
        double mean = 0; for (double b : brights) mean += b; mean /= (double) brights.size();
        double var = 0;  for (double b : brights) var += (b - mean) * (b - mean);
        s.brightHz = mean;
        s.move = std::sqrt (var / (double) brights.size()) / std::max (1.0, mean);
    }
    // Attack: when a 20 ms level first reaches half of its highest.
    {
        const size_t hop = (size_t) (0.02 * kStatsRate);
        std::vector<double> env;
        for (size_t from = 0; from + hop <= held; from += hop)
        {
            double sum = 0;
            for (size_t i = from; i < from + hop; ++i) sum += (double) L[i] * L[i] + (double) R[i] * R[i];
            env.push_back (std::sqrt (sum / (double) hop));
        }
        const double top = *std::max_element (env.begin(), env.end());
        for (size_t i = 0; i < env.size(); ++i)
            if (env[i] >= 0.5 * top) { s.attack = (double) i * 0.02; break; }
    }
    return s;
}

/** strikes: how often a cinematic hit is struck. No two strikes are the same, and the tallest tip counts, before the limiter. */
inline Stats measure (const BankPreset& bp, int strikes = 6)
{
    auto p = parametersFrom (bp.text); p.bowshots.on = 0;      // (a Forge is leveled by its sound, as every other is)
    const bool hit = p.hits.oneShot || p.hits.chord != 0; constexpr float kLower = 12.0f;
    if (hit) p.master.outputGainDb -= kLower;                                      // (so low that the limiter has nothing to do)
    auto engine = std::make_unique<VaskikasEngine>();
    engine->prepare (kStatsRate);
    engine->setParameters (p, true);
    double beat = 0.0;
    // (a soloist is measured where the instrument is at home)
    const auto& w = p.winds; const bool alone = w.on && w.choice >= 0 && w.choice < kWindInstruments;
    const int octave = alone ? 12 * (int) std::lround ((0.5 * (windInstruments()[w.choice].low + windInstruments()[w.choice].high) - 54.0) / 12.0) : 0;
    if (! hit) return measureChord (*engine, octave, 1, beat);
    Stats all = measureChord (*engine, octave, 1, beat, 1, 0.9f);
    for (int i = 1; i < strikes; ++i) { const auto s = measureChord (*engine, octave, 1 + i, beat, 1, 0.9f); all.loudDb += s.loudDb; all.peakDb = std::max (all.peakDb, s.peakDb); all.finite = all.finite && s.finite; }
    all.loudDb = all.loudDb / strikes + kLower; all.peakDb += kLower;
    return all;
}

} // namespace vaskikas::presets
