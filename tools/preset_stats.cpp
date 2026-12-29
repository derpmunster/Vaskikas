/*
  ==============================================================================
    Vaskikas - tools/preset_stats.cpp

    Plays one chord through every preset of a bank (six through one that chants)
    and writes what it measures to a CSV file. tools/make_presets.py reads it to
    level the factory presets (every preset about as loud as the next) and to check
    their balance.

      g++ -std=c++20 -O2 tools/preset_stats.cpp -o /tmp/preset_stats -lpthread
      /tmp/preset_stats Presets/Factory.jbank /tmp/stats.csv
      /tmp/preset_stats <bank> <out.csv> <tempos.txt>      each preset plays its own Forgerun instead

    The tempos are lines of "phrase tempo key". Columns then: name, peak dB before the
    limiter, loudness dB (the loudest 0.2 s).

    Columns: name, peak dB, loudness dB (the loudest 0.2 s of a held C minor
    chord; violins alone an octave higher, basses alone an octave lower), low %
    (the share of the energy below 180 Hz), bright Hz (where the
    weight of the spectrum sits), attack s (to half the level), move (how much
    the brightness changes while the chord is held, 0 = not at all).
  ==============================================================================
*/
#include "../Tests/PresetStats.h"
#include <atomic>
#include <cstdio>
#include <fstream>
#include <map>
#include <thread>

namespace presets = vaskikas::presets;

/** What a preset does with its own phrase from one held key, with the output so low that the limiter has nothing to do. */
static presets::Stats measurePhrase (const presets::BankPreset& preset, const std::map<int, std::pair<double, int>>& tempos)
{
    constexpr double kLower = 24.0; constexpr int kBlock = 256;
    auto p = presets::parametersFrom (preset.text); p.bowshots.on = 1; p.master.outputGainDb -= (float) kLower;
    presets::Stats s; const auto song = tempos.find (p.bowshots.phrase); if (song == tempos.end()) return s;
    const auto [bpm, key] = song->second;
    auto engine = std::make_unique<vaskikas::dsp::VaskikasEngine>(); engine->prepare (presets::kStatsRate); engine->setParameters (p, true);
    engine->setTransport (bpm, 0.0, true); engine->noteOn (1, key, 0.78f);
    const long long total = (long long) (vaskikas::dsp::kBowPhrases[p.bowshots.phrase].bars * 240.0 / bpm * presets::kStatsRate);
    float l[kBlock], r[kBlock], peak = 0.0f; double sum = 0.0, best = 0.0, beat = 0.0; long long counted = 0;
    for (long long done = 0; done < total; done += kBlock)
    {
        engine->setTransport (bpm, beat, true); engine->render (l, r, kBlock); beat += kBlock / presets::kStatsRate * bpm / 60.0;
        for (int i = 0; i < kBlock; ++i)
        {
            s.finite = s.finite && std::isfinite (l[i]) && std::isfinite (r[i]); peak = std::max (peak, std::max (std::abs (l[i]), std::abs (r[i])));
            sum += 0.5 * ((double) l[i] * l[i] + (double) r[i] * r[i]);
            if (++counted == (long long) (0.2 * presets::kStatsRate)) { best = std::max (best, sum / (double) counted); sum = 0.0; counted = 0; }
        }
    }
    s.peakDb = kLower + 20.0 * std::log10 (std::max (1.0e-9f, peak)); s.loudDb = kLower + 10.0 * std::log10 (std::max (1.0e-18, best));
    return s;
}

int main (int argc, char** argv)
{
    if (argc < 3) { std::printf ("usage: preset_stats <bank.jbank> <out.csv>\n"); return 2; }
    const auto bank = presets::readBank (argv[1]);
    if (bank.empty()) { std::printf ("no presets in %s\n", argv[1]); return 1; }

    std::map<int, std::pair<double, int>> tempos;
    if (argc > 3) { std::ifstream in (argv[3]); int phrase, key; double bpm; while (in >> phrase >> bpm >> key) tempos[phrase] = { bpm, key }; }

    std::vector<presets::Stats> stats (bank.size());
    std::atomic<size_t> next { 0 };
    const unsigned threads = std::max (1u, std::thread::hardware_concurrency());
    std::vector<std::thread> pool;
    for (unsigned t = 0; t < threads; ++t)
        pool.emplace_back ([&]
        {
            for (size_t i = next++; i < bank.size(); i = next++)
                stats[i] = argc > 3 ? measurePhrase (bank[i], tempos) : presets::measure (bank[i], 30);
        });
    for (auto& t : pool) t.join();

    FILE* f = std::fopen (argv[2], "w");
    if (f == nullptr) { std::printf ("cannot write %s\n", argv[2]); return 1; }
    std::fprintf (f, "name\tpeakDb\tloudDb\tlowPercent\tbrightHz\tattack\tmove\tfinite\n");
    for (size_t i = 0; i < bank.size(); ++i)
        std::fprintf (f, "%s\t%.2f\t%.2f\t%.2f\t%.0f\t%.2f\t%.3f\t%d\n", bank[i].name.c_str(), stats[i].peakDb, stats[i].loudDb,
                      stats[i].lowPercent, stats[i].brightHz, stats[i].attack, stats[i].move, stats[i].finite ? 1 : 0);
    std::fclose (f);
    std::printf ("%zu presets measured\n", bank.size());
    return 0;
}
