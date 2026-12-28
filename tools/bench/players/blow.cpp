/*  Plays a part with one wind player and writes it as a WAV.
      g++ -std=c++20 -O2 -I. tools/bench/players/blow.cpp -o build/blow
      build/blow <instrument> <method> <out.wav> <seed> < notes          (a line a note: start end key level)
    level is in dB against a middle loudness. method: drawn, or tube (WindTubes.h).
    VASKIKAS_LOAD=1 says what it cost. */
#include "Source/DSP/WindInstruments.h"
#include "Tests/DenormalsOff.h"
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>
using namespace vaskikas::dsp;

int main (int argc, char** argv)
{
    if (argc < 5) return 1;
    const int which = windInstrument (argv[1]); if (which < 0) { std::fprintf (stderr, "no instrument %s\n", argv[1]); return 1; }
    const bool tube = ! std::strcmp (argv[2], "tube"); const double sr = 44100.0; constexpr int kBlock = 32;
    // (and any number of name=value: what fit.py tries out)
    auto& w = windInstruments()[which]; const std::vector<std::pair<const char*, float*>> names {
        { "lowSlow", &w.life.lowSlow }, { "highSlow", &w.life.highSlow }, { "lowFast", &w.life.lowFast }, { "highFast", &w.life.highFast }, { "lateDb", &w.life.lateDb }, { "lateTime", &w.life.lateTime }, { "follow", &w.life.follow }, { "noiseStart", &w.life.noiseStart },
        { "noise0", w.life.noise }, { "noise1", w.life.noise + 1 }, { "noise2", w.life.noise + 2 }, { "noise3", w.life.noise + 3 }, { "noise4", w.life.noise + 4 }, { "noise5", w.life.noise + 5 }, { "noise6", w.life.noise + 6 }, { "noise7", w.life.noise + 7 },
        { "rise", &w.habits.rise }, { "settle", &w.habits.settle }, { "under", &w.habits.under }, { "scoopMean", &w.habits.scoopMean }, { "scoopSpread", &w.habits.scoopSpread }, { "scoopTime", &w.habits.scoopTime }, { "trendCents", &w.habits.trendCents }, { "trendDb", &w.habits.trendDb },
        { "slowCents", &w.habits.slowCents }, { "fastCents", &w.habits.fastCents }, { "slowDb", &w.habits.slowDb }, { "fastDb", &w.habits.fastDb }, { "vibRate", &w.habits.vibRate }, { "vibCents", &w.habits.vibCents }, { "vibDb", &w.habits.vibDb }, { "vibFrom", &w.habits.vibFrom }, { "vibGrow", &w.habits.vibGrow }, { "fall", &w.habits.fall }, { "creep", &w.habits.creep }, { "noiseTop", &w.life.noiseTop }, { "lead", &w.habits.lead }, { "early", &w.habits.early } };
    for (int i = 5; i < argc; ++i)
    {
        const char* eq = std::strchr (argv[i], '='); bool known = false; if (eq == nullptr) return 1;
        for (auto& [name, value] : names) if (std::string (argv[i], (size_t) (eq - argv[i])) == name) { *value = (float) std::atof (eq + 1); known = true; }
        if (! known) { std::fprintf (stderr, "no %s\n", argv[i]); return 1; }
    }
    if (std::getenv ("VASKIKAS_VALUES")) { for (auto& [name, value] : names) std::printf ("%s=%g ", name, *value); std::printf ("\n"); return 0; }
    struct Note { double start, end, key, level; }; std::vector<Note> notes; Note n;
    while (std::scanf ("%lf %lf %lf %lf", &n.start, &n.end, &n.key, &n.level) == 4) notes.push_back (n);
    WindPart part; part.prepare (sr, kBlock, (uint32_t) std::atoi (argv[4]) * 7919u + 17u); part.become (which, tube);
    part.set = [] (WindTube& t) { const auto k = t.kindNow(); if (k == TubeKind::lips) { t.zeta = 1.0f; t.lipGain = 60.0f; t.loss = 0.9f; t.lipAt = 1.03f; t.lipDamp = 0.06f; t.low = 0.15f; t.range = 0.3f; t.steep = 25.0f; }
                                                         else if (k == TubeKind::jet) { t.zeta = 0.385f; t.boreRatio = 1.5f; t.jetRatio = 0.32f; t.bright = 5000.0f; t.low = 0.83f; t.range = 0.10f; t.jetNoise = 0.03f; } };
    const int blocks = (int) ((notes.back().end + 1.0) * sr / kBlock); std::vector<float> out ((size_t) (blocks * kBlock), 0.0f);
    size_t next = 0; double ends = 1e9; const auto t0 = std::chrono::steady_clock::now();
    const vaskikas::DenormalsOff off;
    for (int b = 0; b < blocks; ++b)
    {
        const double now = b * kBlock / sr;
        if (now >= ends) { part.end(); ends = 1e9; }
        if (next < notes.size() && now >= notes[next].start - part.leadTime()) { part.begin ((float) notes[next].key, (float) notes[next].level, false); ends = notes[next].end - part.earlyTime(); ++next; }
        part.render (out.data() + b * kBlock, 1.0f);
    }
    if (std::getenv ("VASKIKAS_LOAD")) std::printf ("%.3f %% of a core\n", 100.0 * std::chrono::duration<double> (std::chrono::steady_clock::now() - t0).count() / (blocks * kBlock / sr));
    FILE* f = std::fopen (argv[3], "wb"); const uint32_t bytes = (uint32_t) (out.size() * 4), rate = (uint32_t) sr, h[] { 0x46464952u, 36 + bytes, 0x45564157u, 0x20746d66u, 16, 0x00010003u, rate, rate * 4, 0x00200004u, 0x61746164u, bytes };
    std::fwrite (h, 4, 11, f); std::fwrite (out.data(), 4, out.size(), f); std::fclose (f);
}
