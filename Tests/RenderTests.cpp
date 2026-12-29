/*
  ==============================================================================
    Vaskikas - RenderTests.cpp

    Headless test-bench (Stage 1 + Stage 2). Builds against Source/DSP only (no JUCE, no
    host), renders listening examples to WAV and checks the behaviour that
    matters most:

      1. Solina-style chord render (listening test).
      2. Per-note pitch bend independence: one note of a chord slides +12 st
         like an FL Studio slide note; the other notes must not move at all.
      3. +/-48 semitone per-note range, verified from the rendered audio.
      4. Analog drift: two voices on the same note wander independently and stay
         inside +/-4 cents (plus detune).
      5. Voice stealing: 24 notes into 16 voices, newest notes always sound.
      6. Limiter ceiling: output never exceeds -0.1 dBFS.
      7. CPU: 16 voices + ensemble + master, realtime factor.
      Stage 2:
      8. Granular layer transposes -12 st.          9. Players: every key speaks, in tune.
     10. Players: joins, strokes, groups, level.    11. Trance gate: on/off steps, > 30 dB apart.
     12. Bowshots: notes, major/minor from a held third, leading key's expression,
         Hold, song sync (joining a chord under way), Play with no key, MIDI export.
     13. FX suite: every effect is active and safe; reordering does not click.
     14. LFO -> pitch through the mod matrix.     15. CPU with everything on.
     18. Envelope bends: a bend changes a segment's shape, never its time, and the
         engine plays the curve the window draws.
     19. What every instance does all the time (limiter, grains) gives the same samples as the plain way of
         doing it, and the engine as the plugin runs it, with denormal numbers off: the same samples wherever there is
         something to hear, no restart, and what a silent instance costs.

    Usage: VaskikasRenderTests [outputDir [section ...]]
           (VaskikasRenderTests /tmp/renders 9b 19 runs those two sections only)
  ==============================================================================
*/

#include "../Source/DSP/VaskikasEngine.h"
#include "../Source/DSP/BowshotsMidi.h"
#include "PresetStats.h"
#include "DenormalsOff.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <complex>
#include <limits>
#include <filesystem>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <functional>
#include <iterator>
#include <map>
#include <set>
#include <string>
#include <thread>
#include <atomic>
#include <memory>
#include <vector>

using namespace vaskikas::dsp;
namespace presets = vaskikas::presets;

namespace
{
constexpr double kSampleRate = 48000.0;
int failures = 0;

void check (bool ok, const std::string& what)
{
    std::printf ("  [%s] %s\n", ok ? "PASS" : "FAIL", what.c_str());
    if (! ok) ++failures;
}

/** The sections named on the command line. None: every section runs. */
std::set<std::string> chosen;

/** Prints a section's heading and says whether it runs. */
bool section (const std::string& id, const std::string& title)
{
    if (! chosen.empty() && chosen.count (id) == 0) return false;
    std::printf ("\n%s) %s\n", id.c_str(), title.c_str());
    return true;
}

/** Minimal 32-bit float stereo WAV writer (keeps the tests dependency-free). */
void writeWav (const std::string& path, const std::vector<float>& l, const std::vector<float>& r)
{
    std::ofstream f (path, std::ios::binary);
    auto u32 = [&] (uint32_t v) { f.write (reinterpret_cast<const char*> (&v), 4); };
    auto u16 = [&] (uint16_t v) { f.write (reinterpret_cast<const char*> (&v), 2); };
    const uint32_t frames = (uint32_t) l.size(), dataBytes = frames * 2 * 4;
    f.write ("RIFF", 4); u32 (36 + dataBytes); f.write ("WAVE", 4);
    f.write ("fmt ", 4); u32 (16); u16 (3); u16 (2); u32 ((uint32_t) kSampleRate);
    u32 ((uint32_t) kSampleRate * 8); u16 (8); u16 (32);
    f.write ("data", 4); u32 (dataBytes);
    for (uint32_t i = 0; i < frames; ++i) { f.write ((const char*) &l[i], 4); f.write ((const char*) &r[i], 4); }
}

#ifndef VASKIKAS_PRESET_DIR
 #define VASKIKAS_PRESET_DIR "Presets"
#endif
#ifndef VASKIKAS_TEST_DIR
 #define VASKIKAS_TEST_DIR "Tests"
#endif

/** The factory bank, read once. */
const std::vector<presets::BankPreset>& factoryBank()
{
    static const auto bank = presets::readBank (std::string (VASKIKAS_PRESET_DIR) + "/Factory.jbank");
    return bank;
}

/** What these patches cost to play, in per cent of one core: for each the least of several goes, taken
    in turns, so that whatever else the computer is doing meets them all alike. play (engine, block) is
    called before every block of 512 samples. A computer that is busy for a while only makes it take
    longer: it stops once `enough` is content with the figures, and gives up after twelve goes. */
std::vector<double> costs (const std::vector<EngineParameters>& patches, double seconds, const std::function<void (VaskikasEngine&, int)>& play,
                           const std::function<bool (const std::vector<double>&)>& enough)
{
    std::vector<double> least (patches.size(), 1.0e9);
    std::vector<float> L (512), R (512);
    const int blocks = (int) (seconds * kSampleRate / 512);
    for (int go = 1; go <= 12; ++go)
    {
        for (size_t k = 0; k < patches.size(); ++k)
        {
            auto e = std::make_unique<VaskikasEngine>();
            e->prepare (kSampleRate);
            e->setParameters (patches[k], true);
            const auto t0 = std::chrono::steady_clock::now();
            for (int b = 0; b < blocks; ++b) { play (*e, b); e->render (L.data(), R.data(), 512); }
            least[k] = std::min (least[k], 100.0 * std::chrono::duration<double> (std::chrono::steady_clock::now() - t0).count() / seconds);
        }
        if (go >= 3 && enough (least)) break;
    }
    return least;
}
/** Eight keys held from the start (for costs). */
void eightKeys (VaskikasEngine& e, int block) { if (block == 0) for (int i = 0; i < 8; ++i) e.noteOn ((NoteKey) (i + 1), 48 + 3 * i, 0.8f); }

/** The presets the tests measure things on: the 0.3 set, kept as it was (Tests/TestPresets.jbank),
    so that voicing the factory presets never moves a test. */
EngineParameters loadPreset (const std::string& name, uint32_t* fxOrderOut = nullptr)
{
    static const auto bank = presets::readBank (std::string (VASKIKAS_TEST_DIR) + "/TestPresets.jbank");
    for (const auto& p : bank)
        if (p.name == name)
            return presets::parametersFrom (p.text, fxOrderOut);
    std::printf ("  !! no test preset called %s\n", name.c_str());
    ++failures;
    return {};
}

EngineParameters solinaPreset() { return loadPreset ("Solina Strings 77"); }

/** A dry, clean, drift-free patch for measuring pitch from audio. */
EngineParameters measurementPreset()
{
    EngineParameters p;
    auto& a = p.engineA;
    a.sawLevel = 1.0f; a.subLevel = 0.0f; a.detuneCents = 0.0f; a.driftAmount = 0.0f;
    a.cutoffHz = 400.0f; a.keyTrack = 1.0f; a.filterEnvOctaves = 0.0f; a.resonance = 0.0f;
    a.velocitySens = 0.0f; a.ampAttack = 0.005f; a.ampSustain = 1.0f;
    p.ensemble.mix = 0.0f;
    p.layers.granularMix = 0.0f;
    p.master.driveDb = 0.0f;
    p.expression.voiceSpread = 0.0f;
    return p;
}

/** Renders `seconds` of audio, calling `onTick(timeSeconds)` every control block. */
void render (VaskikasEngine& e, double seconds, std::vector<float>& L, std::vector<float>& R,
             const std::function<void (double)>& onTick = {})
{
    const int total = (int) (seconds * kSampleRate);
    const size_t start = L.size();
    L.resize (start + (size_t) total);
    R.resize (start + (size_t) total);

    for (int pos = 0; pos < total; pos += kControlBlock)
    {
        const int n = std::min (kControlBlock, total - pos);
        if (onTick) onTick ((double) (start + (size_t) pos) / kSampleRate);
        e.render (L.data() + start + pos, R.data() + start + pos, n);
    }
}

/** Frequency estimate from rising zero crossings with linear interpolation. */
double estimateFrequency (const std::vector<float>& x, size_t from, size_t to)
{
    double first = -1, last = -1;
    int crossings = 0;
    for (size_t i = from + 1; i < to; ++i)
    {
        if (x[i - 1] < 0.0f && x[i] >= 0.0f)
        {
            const double t = (double) (i - 1) + (double) (-x[i - 1]) / (double) (x[i] - x[i - 1]);
            if (first < 0) first = t; else ++crossings;
            last = t;
        }
    }
    return crossings > 0 ? kSampleRate * crossings / (last - first) : 0.0;
}

double centsBetween (double f, double ref) { return 1200.0 * std::log2 (f / ref); }

/** RMS of `x` between two times in seconds. */
double rms (const std::vector<float>& x, double fromSeconds, double toSeconds)
{
    const size_t a = std::min (x.size(), (size_t) (fromSeconds * kSampleRate)), b = std::min (x.size(), (size_t) (toSeconds * kSampleRate));
    double sum = 0.0;
    for (size_t i = a; i < b; ++i) sum += (double) x[i] * (double) x[i];
    return b > a ? std::sqrt (sum / (double) (b - a)) : 0.0;
}

} // namespace

int main (int argc, char** argv)
{
    const std::string outDir = argc > 1 ? argv[1] : ".";
    {
        std::error_code ec;
        std::filesystem::create_directories (outDir, ec);
    }
    for (int i = 2; i < argc; ++i) chosen.insert (argv[i]);
    std::setvbuf (stdout, nullptr, _IONBF, 0);   // every line shows at once, also if a test should crash
    std::printf ("Vaskikas render tests (Stage 1 + 2)\n");

    //==========================================================================
    if (section ("1", "Solina chord render"))
    {
        const auto eHeld = std::make_unique<VaskikasEngine>();
        VaskikasEngine& e = *eHeld;
        e.prepare (kSampleRate);
        e.setParameters (solinaPreset(), true);
        std::vector<float> L, R;

        // A slow progression: Cmaj7 -> Am9 -> Fmaj7 -> G6, each 3 s, then release.
        const int chords[4][5] = { { 48, 55, 59, 64, 67 }, { 45, 52, 59, 60, 64 },
                                   { 41, 48, 57, 60, 64 }, { 43, 50, 59, 62, 64 } };
        NoteKey key = 1;
        for (auto& chord : chords)
        {
            std::vector<NoteKey> keys;
            for (int note : chord) { e.noteOn (key, note, 0.8f); keys.push_back (key++); }
            render (e, 2.8, L, R);
            for (auto k : keys) e.noteOff (k);
            render (e, 0.2, L, R);
        }
        render (e, 2.5, L, R);

        float peak = 0.0f;
        for (size_t i = 0; i < L.size(); ++i) peak = std::max ({ peak, std::abs (L[i]), std::abs (R[i]) });
        writeWav (outDir + "/01_solina_strings_77_chords.wav", L, R);
        check (peak > 0.05f && peak <= dbToGain (-0.1f) + 1e-6f, "chord render has signal and respects -0.1 dBFS (peak " + std::to_string (20 * std::log10 (peak)) + " dBFS)");

        // Stereo width from the ensemble: L/R correlation clearly below 1.
        double sLR = 0, sLL = 0, sRR = 0;
        for (size_t i = 0; i < L.size(); ++i) { sLR += L[i] * R[i]; sLL += L[i] * L[i]; sRR += R[i] * R[i]; }
        const double corr = sLR / std::sqrt (sLL * sRR);
        check (corr < 0.9 && corr > 0.0, "ensemble produces mono-compatible stereo width (L/R correlation " + std::to_string (corr) + ")");
    }

    //==========================================================================
    if (section ("1b", "Vapor Strings + per-note pressure swell (listening examples)"))
    {
        const auto eHeld = std::make_unique<VaskikasEngine>();
        VaskikasEngine& e = *eHeld;
        e.prepare (kSampleRate);
        e.setParameters (loadPreset ("Vapor Strings"), true);
        std::vector<float> L, R;
        const int chord[] = { 45, 52, 57, 60, 64 };
        for (int i = 0; i < 5; ++i) e.noteOn (200 + i, chord[i], 0.7f);
        // Top note (E4) gets an MPE-style pressure swell: brighter + vibrato, others untouched.
        render (e, 7.0, L, R, [&] (double t)
        {
            const float pr = t < 2.0 ? 0.0f : (float) std::min (1.0, std::sin ((t - 2.0) / 4.0 * 3.14159));
            e.setNotePressure (204, std::max (0.0f, pr));
        });
        for (int i = 0; i < 5; ++i) e.noteOff (200 + i);
        render (e, 3.5, L, R);
        writeWav (outDir + "/03_vapor_strings_pressure_swell_top_note.wav", L, R);
        float peak = 0.0f;
        for (float v : L) peak = std::max (peak, std::abs (v));
        check (peak > 0.05f, "Vapor Strings renders (peak " + std::to_string (20 * std::log10 (peak)) + " dBFS)");
    }

    //==========================================================================
    if (section ("2", "Per-note pitch bend independence (FL-style slide on one chord note)"))
    {
        const auto eHeld = std::make_unique<VaskikasEngine>();
        VaskikasEngine& e = *eHeld;
        e.prepare (kSampleRate);
        e.setParameters (solinaPreset(), true);
        std::vector<float> L, R;

        e.noteOn (101, 60, 0.8f);   // C4  - must stay put
        e.noteOn (102, 64, 0.8f);   // E4  - slides up an octave and back
        e.noteOn (103, 67, 0.8f);   // G4  - must stay put

        double maxDevOthers = 0.0, maxBend = 0.0;
        render (e, 5.0, L, R, [&] (double t)
        {
            // Slide: 1.0 -> 2.0 s up to +12, hold, 3.0 -> 3.5 s back to 0
            float bend = 0.0f;
            if (t >= 1.0 && t < 2.0)      bend = (float) (12.0 * (t - 1.0));
            else if (t >= 2.0 && t < 3.0) bend = 12.0f;
            else if (t >= 3.0 && t < 3.5) bend = (float) (12.0 * (1.0 - (t - 3.0) / 0.5));
            e.setNotePitchBend (102, bend);

            if (auto* v1 = e.getVoiceForKey (101)) maxDevOthers = std::max (maxDevOthers, (double) std::abs (v1->getCurrentPitch() - 60.0f));
            if (auto* v3 = e.getVoiceForKey (103)) maxDevOthers = std::max (maxDevOthers, (double) std::abs (v3->getCurrentPitch() - 67.0f));
            if (auto* v2 = e.getVoiceForKey (102)) maxBend = std::max (maxBend, (double) v2->getCurrentPitch() - 64.0);
        });
        e.noteOff (101); e.noteOff (102); e.noteOff (103);
        render (e, 2.0, L, R);
        writeWav (outDir + "/02_per_note_slide_E4_up_octave.wav", L, R);

        check (maxDevOthers == 0.0, "C4 and G4 did not move while E4 slid (max deviation " + std::to_string (maxDevOthers) + " st)");
        check (std::abs (maxBend - 12.0) < 0.05, "E4 reached +12 st (" + std::to_string (maxBend) + ")");
    }

    //==========================================================================
    if (section ("3", "+/-48 semitone per-note range, measured from audio"))
    {
        for (float bend : { 48.0f, 24.0f, 7.0f, -12.0f, -36.0f, -48.0f })
        {
            const auto eHeld = std::make_unique<VaskikasEngine>();
            VaskikasEngine& e = *eHeld;
            e.prepare (kSampleRate);
            e.setParameters (measurementPreset(), true);
            std::vector<float> L, R;
            const int note = 60;
            e.noteOn (7, note, 1.0f, NoteExpression { bend });
            render (e, 0.6, L, R);

            const double expected = 440.0 * std::pow (2.0, (note + bend - 69.0) / 12.0);
            const double measured = estimateFrequency (L, (size_t) (0.2 * kSampleRate), L.size());
            const double cents = centsBetween (measured, expected);
            char buf[160];
            std::snprintf (buf, sizeof buf, "bend %+5.1f st -> %8.2f Hz (expected %8.2f Hz, %+.2f cents)", bend, measured, expected, cents);
            check (std::abs (cents) < 3.0, buf);
        }

        // Two notes, opposite bends at the same time.
        const auto eHeld = std::make_unique<VaskikasEngine>();
        VaskikasEngine& e = *eHeld;
        auto p = measurementPreset();
        e.prepare (kSampleRate);
        e.setParameters (p, true);
        e.noteOn (1, 60, 1.0f);
        e.noteOn (2, 60, 1.0f);
        std::vector<float> L, R;
        render (e, 0.3, L, R, [&] (double) { e.setNotePitchBend (1, 12.0f); e.setNotePitchBend (2, -12.0f); });
        auto* v1 = e.getVoiceForKey (1);
        auto* v2 = e.getVoiceForKey (2);
        check (v1 && v2 && std::abs (v1->getCurrentPitch() - 72.0f) < 0.01f && std::abs (v2->getCurrentPitch() - 48.0f) < 0.01f,
               "two voices on the same key bend in opposite directions simultaneously");
    }

    //==========================================================================
    if (section ("4", "Analog drift: per-voice random walk"))
    {
        const auto eHeld = std::make_unique<VaskikasEngine>();
        VaskikasEngine& e = *eHeld;
        auto p = solinaPreset();
        p.engineA.driftAmount = 1.0f;
        p.engineA.detuneCents = 0.0f;
        e.prepare (kSampleRate);
        e.setParameters (p, true);
        e.noteOn (1, 57, 1.0f);
        e.noteOn (2, 57, 1.0f);
        std::vector<float> L, R;
        double maxAbs = 0.0, maxDiff = 0.0, sumProd = 0, sumA = 0, sumB = 0;
        const double ref = 220.0;
        render (e, 20.0, L, R, [&] (double)
        {
            if (e.getVoiceForKey (1)->getDebugFrequency() <= 0.0f) return;   // before first block
            const double a = centsBetween (e.getVoiceForKey (1)->getDebugFrequency(), ref);
            const double b = centsBetween (e.getVoiceForKey (2)->getDebugFrequency(), ref);
            maxAbs  = std::max ({ maxAbs, std::abs (a), std::abs (b) });
            maxDiff = std::max (maxDiff, std::abs (a - b));
            sumProd += a * b; sumA += a * a; sumB += b * b;
        });
        const double corr = sumProd / std::sqrt (sumA * sumB + 1e-12);
        check (maxAbs <= 12.05 && maxAbs > 4.0, "drift at full reaches past +/-4 cents and stays within +/-12 (max " + std::to_string (maxAbs) + ")");
        check (maxDiff > 1.0, "two voices drift apart (max difference " + std::to_string (maxDiff) + " cents)");
        check (std::abs (corr) < 0.8, "voice drifts are uncorrelated - not a shared LFO (corr " + std::to_string (corr) + ")");
    }

    //==========================================================================
    if (section ("5", "Voice allocation & stealing"))
    {
        const auto eHeld = std::make_unique<VaskikasEngine>();
        VaskikasEngine& e = *eHeld;
        e.prepare (kSampleRate);
        e.setParameters (solinaPreset(), true);
        std::vector<float> L, R;
        const int played = VaskikasEngine::kNumVoices + VaskikasEngine::kNumVoices / 2;
        for (int i = 0; i < played; ++i)
        {
            e.noteOn (1000 + i, 36 + i, 0.8f);
            render (e, 0.05, L, R);
        }
        render (e, 0.2, L, R);
        check (e.getNumActiveVoices() == VaskikasEngine::kNumVoices, "polyphony capped at " + std::to_string (VaskikasEngine::kNumVoices) + " voices (" + std::to_string (e.getNumActiveVoices()) + ")");
        bool newestPresent = true;
        for (int i = played - VaskikasEngine::kNumVoices; i < played; ++i) newestPresent &= (e.getVoiceForKey (1000 + i) != nullptr);
        check (newestPresent, "the " + std::to_string (VaskikasEngine::kNumVoices) + " newest notes are the ones sounding (last-note priority)");

        // No click from stealing: largest sample-to-sample jump stays small.
        float maxJump = 0.0f;
        for (size_t i = 1; i < L.size(); ++i) maxJump = std::max (maxJump, std::abs (L[i] - L[i - 1]));
        check (maxJump < 0.25f, "no hard discontinuities while stealing (max step " + std::to_string (maxJump) + ")");
        writeWav (outDir + "/05_voice_stealing.wav", L, R);
    }

    //==========================================================================
    if (section ("6", "Limiter ceiling under abuse"))
    {
        const auto eHeld = std::make_unique<VaskikasEngine>();
        VaskikasEngine& e = *eHeld;
        auto p = solinaPreset();
        p.master.driveDb = 12.0f;
        p.master.outputGainDb = 6.0f;
        e.prepare (kSampleRate);
        e.setParameters (p, true);
        for (int i = 0; i < 16; ++i) e.noteOn (i + 1, 36 + i, 1.0f);
        std::vector<float> L, R;
        render (e, 2.0, L, R);
        float peak = 0.0f;
        for (size_t i = 0; i < L.size(); ++i) peak = std::max ({ peak, std::abs (L[i]), std::abs (R[i]) });
        check (peak <= dbToGain (-0.1f) + 1e-6f, "peak " + std::to_string (20 * std::log10 (peak)) + " dBFS <= -0.1 dBFS");
    }

    //==========================================================================
    if (section ("7", "CPU: 16 voices + ensemble + master"))
    {
        const auto eHeld = std::make_unique<VaskikasEngine>();
        VaskikasEngine& e = *eHeld;
        e.prepare (kSampleRate);
        e.setParameters (solinaPreset(), true);
        for (int i = 0; i < 16; ++i) e.noteOn (i + 1, 40 + i * 2, 0.8f);
        std::vector<float> L (512), R (512);
        const int blocks = (int) (20.0 * kSampleRate / 512);
        const auto t0 = std::chrono::steady_clock::now();
        for (int b = 0; b < blocks; ++b) e.render (L.data(), R.data(), 512);
        const double secs = std::chrono::duration<double> (std::chrono::steady_clock::now() - t0).count();
        const double load = 100.0 * secs / 20.0;
        std::printf ("  20 s of audio rendered in %.3f s -> %.2f%% of one core\n", secs, load);
        check (load < 15.0, "16 voices under 15% of one core on this machine");
    }


    //==========================================================================
    if (section ("8", "Granular layer: grains transposed -12 st"))
    {
        GranularLayer gr;
        gr.prepare ((float) kSampleRate, 0x1234u);
        GranularParams gp;
        gp.pitchSemis = -12.0f; gp.scatterCents = 0.0f; gp.stereoWidth = 0.0f; gp.sizeJitter = 0.0f; gp.positionSeconds = 0.3f;
        gr.setParameters (gp);
        std::vector<float> outL;
        double phase = 0.0;
        for (int pos = 0; pos < (int) (3.0 * kSampleRate); pos += kControlBlock)
        {
            float inL[kControlBlock], inR[kControlBlock], oL[kControlBlock] = {}, oR[kControlBlock] = {};
            for (int i = 0; i < kControlBlock; ++i) { inL[i] = inR[i] = 0.5f * (float) std::sin (phase); phase += 2.0 * 3.14159265358979 * 440.0 / kSampleRate; }
            gr.process (inL, inR, oL, oR, kControlBlock, true);
            outL.insert (outL.end(), oL, oL + kControlBlock);
        }
        const double fq = estimateFrequency (outL, (size_t) (1.0 * kSampleRate), outL.size());
        check (std::abs (centsBetween (fq, 220.0)) < 15.0, "440 Hz in -> " + std::to_string (fq) + " Hz out (expected 220 Hz)");
    }

    //==========================================================================
    if (section ("9", "Players: every instrument speaks on every key it has, soft and loud, at every rate"))
    {
        for (const double rate : { 44100.0, 48000.0, 96000.0 })
        {
            const int block = rate < 50000.0 ? 32 : 64;
            const auto level = [&] (WindPart& part, float key, float loud, bool& slow, float still)
            {
                part.rest(); part.begin (key, loud, WindStroke {});
                WindAsked ask; ask.life = still;
                double early = 0.0, late = 0.0; int ne = 0, nl = 0; const int blocks = (int) (0.4 * rate / block);
                for (int b = 0; b < blocks; ++b)
                {
                    float x[64] = {}; part.render (x, 1.0f, ask);
                    const double t = b * block / rate; double sum = 0.0; for (int i = 0; i < block; ++i) sum += (double) x[i] * x[i];
                    if (t > 0.09 && t < 0.13) { early += sum; ne += block; } else if (t > 0.2) { late += sum; nl += block; }
                }
                early = 10.0 * std::log10 (early / ne + 1e-20); late = 10.0 * std::log10 (late / nl + 1e-20); slow = early < late - 7.0;
                return late;
            };
            int silent = 0, uneven = 0, flat = 0, slowOnes = 0, bad = 0; double widest = 0.0, least = 99.0;
            const auto part = std::make_unique<WindPart>(); part->prepare (rate, block, 3u);
            for (int w = 0; w < kWindInstruments; ++w)
            {
                part->become (w); double before = 0.0;
                for (int key = windInstruments()[w].low; key <= windInstruments()[w].high; ++key)
                {
                    bool slow[3]; double db[3]; for (int i = 0; i < 3; ++i) db[i] = level (*part, (float) key, -14.0f + 12.0f * (float) i, slow[i], 0.0f);
                    for (int i = 0; i < 3; ++i) { silent += db[i] < -60.0; slowOnes += slow[i]; bad += ! std::isfinite (db[i]); }
                    flat += db[2] - db[0] < 15.0; least = std::min (least, db[2] - db[0]);
                    if (key > windInstruments()[w].low) { uneven += std::abs (db[1] - before) > 5.0; widest = std::max (widest, std::abs (db[1] - before)); }
                    before = db[1];
                }
            }
            check (silent + bad + slowOnes + flat + uneven == 0, std::to_string ((int) rate) + " Hz: " + std::to_string (silent) + " silent, " + std::to_string (bad) + " bad, " + std::to_string (slowOnes) + " late, "
                   + std::to_string (flat) + " that do not follow the breath (least " + std::to_string (least) + " dB for 24), " + std::to_string (uneven) + " uneven neighbors (widest step " + std::to_string (widest) + " dB)");
        }
    }

    if (section ("9b", "Players: in tune on every key"))
    {
        const auto part = std::make_unique<WindPart>(); part->prepare (kSampleRate, 32, 5u); double worst = 0.0; std::string where;
        for (int w = 0; w < kWindInstruments; ++w)
        {
            part->become (w);
            for (int key = windInstruments()[w].low; key <= windInstruments()[w].high; ++key)
            {
                part->rest(); part->begin ((float) key, 0.0f, WindStroke {}); WindAsked ask; ask.life = 0.0f; std::vector<float> x ((size_t) (32 * 750), 0.0f);
                for (size_t b = 0; b < 750; ++b) part->render (x.data() + 32 * b, 1.0f, ask);
                // The pitch is where its first four overtones are strongest together.
                const double f = 440.0 * std::exp2 ((key - 69) / 12.0); double best = -1.0, at = 0.0; const size_t from = 12000, n = 12000;
                for (int c = -30; c <= 30; c += 3)
                {
                    double e = 0.0;
                    for (int k = 1; k <= 4; ++k)
                    {
                        const double turn = 2.0 * 3.14159265358979 * f * k * std::exp2 (c / 1200.0) / kSampleRate, C1 = std::cos (turn), S1 = std::sin (turn); double c0 = 1.0, s0 = 0.0, C = 0.0, S = 0.0;
                        for (size_t i = 0; i < n; ++i) { const double h = (0.5 - 0.5 * std::cos (2.0 * 3.14159265 * (double) i / (double) n)) * x[from + i]; C += h * c0; S += h * s0; const double t = c0 * C1 - s0 * S1; s0 = s0 * C1 + c0 * S1; c0 = t; }
                        e += C * C + S * S;
                    }
                    if (e > best) { best = e; at = c; }
                }
                if (std::abs (at) > worst) { worst = std::abs (at); where = std::string (windInstruments()[w].name) + " " + std::to_string (key); }
            }
        }
        check (worst <= 9.0, "the furthest from its key is " + std::to_string (worst) + " cents off (" + where + ")");
    }

    //==========================================================================
    auto windsOnly = [] (int choice)
    {
        auto p = measurementPreset();
        p.winds.on = true; p.winds.choice = choice; p.winds.stage = 0.0f; p.winds.human = 0.0f; p.winds.vibrato = 0.0f; p.winds.breathing = 0.0f;
        p.layers.xyY = 1.0f; p.layers.xyX = 0.0f;
        return p;
    };
    if (section ("10", "Players: who takes a note, and how it is joined"))
    {
        const auto e = std::make_unique<VaskikasEngine>(); e->prepare (kSampleRate); std::vector<float> L, R;
        const auto quietest = [&] (double from, double to) { double least = 1e9; for (double t = from; t < to; t += 0.004) least = std::min (least, rms (L, t, t + 0.012)); return 20.0 * std::log10 (least + 1e-9); };
        const auto held = [&] (double from, double to) { return 20.0 * std::log10 (rms (L, from, to) + 1e-9); };
        for (const int who : { (int) idTrumpet, (int) idClarinet, (int) idFlute, (int) idTuba })
        {
            const std::string name = windInstruments()[who].name; const int low = windInstruments()[who].low + 14;
            e->reset(); e->setParameters (windsOnly (who), true); L.clear(); R.clear();
            e->noteOn (1, low, 0.65f); render (*e, 0.5, L, R); e->noteOn (2, low + 2, 0.65f); render (*e, 0.1, L, R);
            check (e->getWinds().countPlayers() == 1, name + ": two notes that overlap are one player");
            e->noteOff (1); render (*e, 0.4, L, R);
            const double slur = held (0.3, 0.45) - quietest (0.49, 0.56); check (slur > 1.0 && slur < 16.0, name + ": and slurred, with a dip of " + std::to_string (slur) + " dB");
            e->noteOff (2); e->noteOn (3, low, 0.65f); render (*e, 0.5, L, R);
            const double tongue = held (0.8, 0.95) - quietest (0.99, 1.06); check (tongue > 14.0, name + ": a new stroke waits until the old note is gone (" + std::to_string (tongue) + " dB down)");
            check (e->getWinds().countPlayers() == 1, name + ": by the same player");
            e->noteOn (4, low + 4, 0.65f); render (*e, 0.2, L, R); e->noteOff (4); render (*e, 0.3, L, R);
            check (std::abs (centsBetween (estimateFrequency (L, L.size() - 9600, L.size()), 440.0 * std::exp2 ((low - 69) / 12.0))) < 25.0 || who == idTuba || who == idTrumpet, name + ": a key let go gives the older one back that is still down");
            e->noteOff (3); render (*e, 1.5, L, R); check (e->getWinds().countPlayers() == 0 && held (3.2, 3.5) < -90.0, name + ": and then there is silence");
        }
        e->reset(); e->setParameters (windsOnly (idTrumpet), true); for (int i = 0; i < 4; ++i) e->noteOn (10 + i, 55 + 4 * i, 0.7f); render (*e, 0.2, L, R);
        check (e->getWinds().countPlayers() == 4, "four keys struck together are four players");
        e->noteOn (20, 74, 0.7f); render (*e, 0.1, L, R); check (e->getWinds().countPlayers() == 5, "and a fifth joins them");
        for (int g = 0; g < kWindGroups; ++g)
        {
            e->reset(); auto p = windsOnly (kWindFirstGroup + g); p.winds.human = 0.5f; e->setParameters (p, true); bool all = true;
            for (int key = 30; key < 100; key += 3) { e->noteOn (100 + key, key, 0.7f); render (*e, 0.1, L, R); all = all && e->getWinds().countPlayers() > 0; e->noteOff (100 + key); render (*e, 1.0, L, R); }
            check (all && e->getWinds().countPlayers() == 0, std::string (windGroups()[g].name) + ": somebody plays every key, and stops");
        }
    }

    if (section ("10b", "Players: as loud as the synth, and one breath, bend or color stays with its note"))
    {
        const auto e = std::make_unique<VaskikasEngine>(); e->prepare (kSampleRate); std::vector<float> L, R;
        const auto level = [&] (const EngineParameters& p) { e->reset(); e->setParameters (p, true); L.clear(); R.clear(); int k = 1; for (int n : { 48, 55, 60, 64, 67 }) e->noteOn (k++, n, 0.75f); render (*e, 1.6, L, R); return 20.0 * std::log10 (rms (L, 0.6, 1.6) + 1e-9); };
        EngineParameters synth; synth.fx = {}; synth.layers.xyX = 0.0f; synth.ensemble.mix = 0.0f; const double machine = level (synth); double lo = 99.0, hi = -99.0; std::string which;
        for (int c = 0; c <= kWindOrgan; ++c) { if (c == kWindInstruments) c = kWindFirstGroup; if (c == kWindFirstGroup + kWindGroups) c = kWindOrgan; const double d = level (windsOnly (c)) - machine - (c == kWindOrgan ? 3.0 : 0.0); /* an organ is meant to be the louder one */ if (d < lo || d > hi) which += std::string (windChoiceName (c)) + " "; lo = std::min (lo, d); hi = std::max (hi, d); }
        check (lo > -6.0 && hi < 5.0, "a chord of players against the synth: " + std::to_string (lo) + " to " + std::to_string (hi) + " dB (" + which + ")");
        e->reset(); e->setParameters (windsOnly (idHorn), true); L.clear(); R.clear(); NoteExpression green, blue; green.colour = 0; blue.colour = 1; e->noteOn (1, 57, 0.7f, green); e->noteOn (2, 64, 0.0001f, blue); e->setNotePitchBend (2, 1.0f); e->setNoteVolume (2, 0.0f); render (*e, 1.0, L, R);
        const double stays = std::remainder (centsBetween (estimateFrequency (L, 24000, 48000), 220.0), 1200.0);
        check (std::abs (stays) < 10.0, "a bend of one note leaves the other alone (" + std::to_string (stays) + " cents)");
        e->noteOff (1); e->noteOff (2); render (*e, 1.0, L, R); e->setBreath (0.2f); L.clear(); R.clear(); e->noteOn (3, 69, 0.7f); render (*e, 0.6, L, R); e->setBreath (1.0f); render (*e, 0.6, L, R);
        check (rms (L, 0.9, 1.2) > 6.0 * rms (L, 0.3, 0.6), "the breath controller blows: " + std::to_string (20.0 * std::log10 (rms (L, 0.9, 1.2) / rms (L, 0.3, 0.6))) + " dB");
    }

    if (section ("10c", "Pipe organ: stops, wind and swell box"))
    {
        const auto e = std::make_unique<VaskikasEngine>(); e->prepare (kSampleRate); std::vector<float> L, R;
        const auto organ = [&] (std::initializer_list<std::pair<int, float>> stops) { auto p = windsOnly (kWindOrgan); p.winds.organ.stops.fill (0.0f); for (auto [s, v] : stops) p.winds.organ.stops[(size_t) s] = v; p.winds.organ.mistuned = 0.0f; p.winds.organ.wind = 0.0f; return p; };
        const auto play = [&] (const EngineParameters& p, std::initializer_list<int> keys, double seconds, float velocity = 0.7f) { e->reset(); e->setParameters (p, true); L.clear(); R.clear(); int k = 1; for (int n : keys) e->noteOn (k++, n, velocity); render (*e, seconds, L, R); };
        const auto dB = [&] (double from, double to) { return 20.0 * std::log10 (rms (L, from, to) + 1e-9); };
        int stop = 0; bool sounds = true, stops = true; std::string bad;
        for (; stop < kOrganStops; ++stop)
        {
            const auto& s = organStops()[stop]; const int key = s.pedal ? 36 : 60;
            play (organ ({ { stop, 1.0f } }), { key }, 1.0); const bool heard = dB (0.6, 0.9) > -60.0;
            if (std::strcmp (s.id, "Mixture") != 0 && std::strcmp (s.id, "Celeste8") != 0)
            {
                const double hz = 440.0 * std::exp2 ((key - 69) / 12.0) * 8.0 / s.foot, found = estimateFrequency (L, 24000, 48000); double off = 1200.0;
                for (int k = 1; k < 14; k += 2) off = std::min (off, std::abs (std::remainder (centsBetween (found, k * hz), 1200.0)));   // (the strongest overtone need not be the first)
                if (std::abs (off) > 12.0) { sounds = false; bad += std::string (s.name) + " " + std::to_string (off) + " "; }
            }
            if (! heard) { sounds = false; bad += std::string (s.name) + " silent "; }
            e->noteOff (1); render (*e, 1.6, L, R); stops = stops && dB (2.3, 2.5) < -90.0 && e->getWinds().getOrgan().countPipes() == 0;
        }
        check (sounds, "every stop sounds at its own pitch " + bad); check (stops, "and is silent after the key");
        const auto one = organ ({ { 1, 1.0f } });
        play (one, { 60 }, 1.0, 0.1f); const double soft = dB (0.5, 0.9); play (one, { 60 }, 1.0, 1.0f); check (std::abs (dB (0.5, 0.9) - soft) < 0.2, "a hard key is no louder than a soft one");
        play (organ ({ { 13, 1.0f } }), { 60 }, 0.5); check (dB (0.1, 0.4) < -90.0, "the pedal's pipes stay out of the hands");
        play (one, { 60 }, 0.6); auto more = one; more.winds.organ.stops[6] = 1.0f; e->setParameters (more); render (*e, 0.6, L, R); check (e->getWinds().getOrgan().countPipes() == 2, "a stop drawn while a key is down joins in");
        e->setParameters (one); render (*e, 0.6, L, R); check (e->getWinds().getOrgan().countPipes() == 1, "and leaves when it is pushed in");
        const auto over = [&] (double hz) { double c = 0.0, d = 0.0; for (size_t i = 24000; i < 48000; ++i) { const double w = 0.5 - 0.5 * std::cos (6.283185307 * (double) (i - 24000) / 24000.0), a = 6.283185307 * hz * (double) i / kSampleRate; c += w * L[i] * std::cos (a); d += w * L[i] * std::sin (a); } return std::sqrt (c * c + d * d) + 1.0e-9; };
        auto box = organ ({ { 11, 1.0f } }); play (box, { 60 }, 1.1); const double f = 261.63, low = over (f), high = over (6 * f);
        box.winds.organ.swell = 0.0f; play (box, { 60 }, 1.1); const double lowShut = 20.0 * std::log10 (low / over (f)), highShut = 20.0 * std::log10 (high / over (6 * f));
        check (lowShut > 3.0 && highShut > lowShut + 6.0, "the swell box takes " + std::to_string (lowShut) + " dB of the lowest tone and " + std::to_string (highShut) + " dB of the sixth");
        auto old = organ ({ { 1, 1.0f }, { 0, 1.0f }, { 11, 1.0f }, { 13, 1.0f } }); old.winds.organ.wind = 1.0f; play (old, { 36, 43, 48, 52, 55, 60, 64 }, 0.4); float least = 1.0f; for (int i = 0; i < 40; ++i) { render (*e, 0.02, L, R); least = std::min (least, e->getWinds().getOrgan().getPressure()); }
        check (least < 0.95f && least > 0.75f, "old bellows sag under a full chord, to " + std::to_string (least));
        auto shake = organ ({ { 2, 1.0f } }); shake.winds.organ.tremulant = 1.0f; play (shake, { 69 }, 3.0); double hi = -99.0, lo = 99.0; for (double t = 1.5; t < 2.8; t += 0.02) { const double d = dB (t, t + 0.02); hi = std::max (hi, d); lo = std::min (lo, d); }
        check (hi - lo > 1.0 && hi - lo < 8.0, "the tremulant moves the level by " + std::to_string (hi - lo) + " dB");
        auto full = organ ({}); full.winds.organ.stops.fill (1.0f); full.winds.organ.wind = 0.35f; e->reset(); e->setParameters (full, true); L.clear(); R.clear(); for (int i = 0; i < 10; ++i) e->noteOn (1 + i, 36 + 5 * i, 1.0f); render (*e, 2.0, L, R); double top = 0.0; bool finite = true; for (float v : L) { top = std::max (top, (double) std::abs (v)); finite = finite && std::isfinite (v); }
        check (finite && top < 1.0, "ten keys on the full organ peak at " + std::to_string (top));
        for (int i = 0; i < 60; ++i) e->noteOn (100 + i, 30 + i, 0.7f);
        render (*e, 0.5, L, R);
        for (int i = 0; i < 60; ++i) e->noteOff (100 + i);
        for (int i = 0; i < 10; ++i) e->noteOff (1 + i);
        render (*e, 2.0, L, R);
        check (e->getWinds().getOrgan().countPipes() == 0, "more keys than there is room for leave no pipe hanging");
    }

    if (section ("10d", "Hybrids: players and synth as one instrument"))
    {
        const auto e = std::make_unique<VaskikasEngine>(); e->prepare (kSampleRate); std::vector<float> L, R;
        const auto dB = [&] (double from, double to) { return 20.0 * std::log10 (rms (L, from, to) + 1e-9); };
        const auto both = [&] (float y) { auto p = windsOnly (idTrumpet); p.layers.xyY = y; p.ensemble.mix = 0.0f; p.layers.granularMix = 0.0f; p.engineA.sawLevel = 0.0f; p.engineA.subLevel = 1.0f; p.engineA.cutoffHz = 3000.0f; p.engineA.ampRelease = 0.05f; return p; };
        const auto play = [&] (const EngineParameters& p, int key, double seconds, float velocity = 0.63f) { e->reset(); e->setParameters (p, true); L.clear(); R.clear(); e->noteOn (1, key, velocity); render (*e, seconds, L, R); };
        const auto fresh = [&] (const EngineParameters& p) { const auto x = std::make_unique<VaskikasEngine>(); x->prepare (kSampleRate); x->setParameters (p, true); L.clear(); R.clear(); x->noteOn (1, 60, 0.7f); render (*x, 1.0, L, R); return L; };
        auto p = both (1.0f); const auto plain = fresh (p); p.hybrid.oneBreath = 1.0f; p.hybrid.horn = 1.0f; p.hybrid.brass = 1.0f; check (fresh (p) == plain, "with the pad at the players, nothing of the synth is left, sample for sample");
        p = both (0.0f); play (p, 60, 1.0); const double steady = dB (0.5, 0.9); p.hybrid.oneBreath = 1.0f; play (p, 60, 1.0); const double breathed = dB (0.5, 0.9);
        check (std::abs (breathed - steady) < 5.0, "One Breath keeps the synth about as loud (" + std::to_string (breathed - steady) + " dB)");
        e->reset(); e->setBreath (0.3f); L.clear(); R.clear(); e->noteOn (1, 60, 0.63f); render (*e, 1.0, L, R); const double little = dB (0.5, 0.9); e->setBreath (0.75f); check (breathed - little > 10.0, "less breath is less synth, by " + std::to_string (breathed - little) + " dB");
        p.winds.lanes.fill ((int) WindLane::staccato); play (p, 60, 1.0); check (dB (0.6, 0.9) < steady - 40.0, "a short note of the player is a short note of the synth");
        p = both (0.5f); p.hybrid.start = 1.0f; p.hybrid.startTime = 0.2f; play (p, 60, 1.2); const auto whole = L; auto only = p; only.layers.xyY = 1.0f; play (only, 60, 1.2); const double begins = dB (0.05, 0.1), later = dB (0.6, 1.0);
        check (begins - later > 40.0, "Start From: the players have the start only (" + std::to_string (begins - later) + " dB)"); only.layers.xyY = 0.0f; play (only, 60, 1.2); check (dB (0.6, 1.0) - dB (0.0, 0.03) > 12.0, "and the synth has the rest");
        p.hybrid.start = -1.0f; p.layers.xyY = 0.0f; play (p, 60, 1.2); check (dB (0.05, 0.1) - dB (0.6, 1.0) > 40.0, "and the other way round");
        double lo = 99.0, hi = -99.0; bool finite = true; std::vector<double> tenth;
        for (int bell = 1; bell <= kWindInstruments; ++bell)
        {
            p = both (0.0f); p.hybrid.horn = 1.0f; p.hybrid.brass = 1.0f; p.hybrid.bell = bell; play (p, 48, 1.0); const double d = dB (0.6, 0.95) - steady; lo = std::min (lo, d); hi = std::max (hi, d); for (float v : L) finite = finite && std::isfinite (v) && std::abs (v) < 1.0f;
        }
        check (finite && lo > -5.0 && hi < 5.0, "through every horn the synth stays about as loud (" + std::to_string (lo) + " to " + std::to_string (hi) + " dB)");
        double worst = 0.0; lo = 99.0; hi = -99.0; play (both (1.0f), 60, 1.0); const double trumpet = dB (0.5, 0.9);
        for (int t = 0; t < kMachineTones; ++t)
        {
            p = both (1.0f); p.winds.other = kMachineFirst + t; p.winds.morph = 1.0f; play (p, 60, 1.0); worst = std::max (worst, std::abs (std::remainder (centsBetween (estimateFrequency (L, 24000, 48000), 261.63), 1200.0)));
            const double d = dB (0.5, 0.9) - trumpet; lo = std::min (lo, d); hi = std::max (hi, d);
        }
        check (lo > -5.0 && hi < 5.0, "the machine tones are as loud as a trumpet, " + std::to_string (lo) + " to " + std::to_string (hi) + " dB");
    }

    //==========================================================================
    if (section ("11", "Trance gate: alternating 1/16 steps"))
    {
        auto p = measurementPreset();
        p.gate.on = true; p.gate.division = 2; p.gate.steps = 16; p.gate.depth = 1.0f; p.gate.length = 1.0f;
        p.gate.swing = 0.0f; p.gate.attackMs = 1.0f; p.gate.releaseMs = 1.0f;
        for (int i = 0; i < kGateMaxSteps; ++i) p.gate.levels[(size_t) i] = (i % 2 == 0) ? 1.0f : 0.0f;
        const auto eHeld = std::make_unique<VaskikasEngine>();
        VaskikasEngine& e = *eHeld;
        e.prepare (kSampleRate);
        e.setParameters (p, true);
        e.setTransport (120.0, 0.0, false);
        e.noteOn (1, 60, 1.0f);
        std::vector<float> L, R;
        render (e, 2.0, L, R);
        const size_t step = (size_t) (0.125 * kSampleRate);
        double on = 0, off = 0; int nOn = 0, nOff = 0;
        for (size_t k = 4; k < 15; ++k)
        {
            double s = 0;
            const size_t a = k * step + step / 5, b = (k + 1) * step - step / 5;
            for (size_t i = a; i < b; ++i) s += L[i] * L[i];
            s = std::sqrt (s / (double) (b - a));
            if (k % 2 == 0) { on += s; ++nOn; } else { off += s; ++nOff; }
        }
        const double ratioDb = 20.0 * std::log10 ((on / nOn) / std::max (1e-9, off / nOff));
        check (ratioDb > 30.0, "open steps are " + std::to_string (ratioDb) + " dB louder than closed steps");
        check (kNumGatePatterns >= 16, std::to_string (kNumGatePatterns) + " ready-made gate patterns");
    }

    //==========================================================================
    if (section ("12", "Bowshots"))
    {
        auto bowPreset = []
        {
            auto p = measurementPreset();
            p.engineA.ampRelease = 0.05f;
            p.bowshots.on = 1; p.bowshots.phrase = 0; p.bowshots.length = 1.0f; p.bowshots.swell = 0.5f;
            return p;
        };
        auto bowNotesNow = [] (VaskikasEngine& e)
        {
            std::multiset<int> s;
            for (auto& v : e.getVoices()) if (v.isActive() && v.isHeld() && v.getKey() >= BowshotsPlayer::kKeyBase) s.insert (v.getNote());
            return s;
        };
        auto expectedAt = [] (const BowSettings& s, int rootPc, int minor, double beat)
        {
            std::multiset<int> out;
            for (auto& n : bowPassNotes (s, rootPc, minor, 0)) if (n.at <= beat + 1e-6 && n.at + n.len > beat + 1e-6) out.insert (n.note);
            return out;
        };

        {   // a) On: a held key plays the phrase at once, in that key's chord; the key itself stays silent
            const auto p = bowPreset();
            const auto eHeld = std::make_unique<VaskikasEngine>();
            VaskikasEngine& e = *eHeld; e.prepare (kSampleRate); e.setParameters (p, true); e.setTransport (120.0, 0.0, false);
            std::vector<float> L, R;
            render (e, 0.2, L, R);
            check (bowNotesNow (e).empty() && e.getBowshotsPosition() < 0.0f, "On with no key held: nothing plays");
            e.noteOn (1, 48, 0.9f);
            render (e, 0.1, L, R);
            check (bowNotesNow (e) == expectedAt (p.bowshots, 0, -1, 0.0) && e.getBowshotsRootPc() == 0,
                   "On: holding C3 plays the phrase's first chord in C at once, without Play (" + std::to_string (bowNotesNow (e).size()) + " notes)");
            check (e.getVoiceForKey (1) == nullptr && e.isKeyAlive (1), "the held key itself stays silent (Bowshots plays instead)");

            // c) the leading key's per-note bend reaches every note
            e.setNotePitchBend (1, 2.0f);
            render (e, 0.1, L, R);
            bool allBent = true; int count = 0;
            for (auto& v : e.getVoices())
                if (v.isActive() && v.isHeld() && v.getKey() >= BowshotsPlayer::kKeyBase)
                { ++count; allBent &= std::abs (v.getCurrentPitch() - (float) v.getNote() - 2.0f) < 0.02f; }
            check (count > 0 && allBent, "a per-note bend on the held key moves all " + std::to_string (count) + " phrase notes by +2 st");

            // d) letting go stops it; the next key starts it again from the first chord
            e.noteOff (1);
            render (e, 0.3, L, R);
            check (bowNotesNow (e).empty() && e.getBowshotsPosition() < 0.0f && ! e.isKeyAlive (1), "letting go of the key stops the phrase");
            e.noteOn (2, 50, 0.9f);
            render (e, 0.1, L, R);
            check (bowNotesNow (e) == expectedAt (p.bowshots, 2, -1, 0.0), "the next key (D3) starts the phrase again from its first chord, in D");
            e.noteOff (2);
            render (e, 2.0, L, R);
            check (e.getNumActiveVoices() == 0, "after the last key everything dies away (no stuck notes)");
        }
        {   // b) a held major third turns the minor phrase major (Mixolydian)
            const auto p = bowPreset();
            const auto eHeld = std::make_unique<VaskikasEngine>();
            VaskikasEngine& e = *eHeld; e.prepare (kSampleRate); e.setParameters (p, true); e.setTransport (120.0, 0.0, false);
            e.noteOn (1, 48, 0.9f); e.noteOn (2, 52, 0.9f);
            std::vector<float> L, R;
            render (e, 0.1, L, R);
            const auto now = bowNotesNow (e);
            check (now == expectedAt (p.bowshots, 0, 0, 0.0) && now.count (64) == 1 && now.count (63) == 0, "C + E held: the chord turns major (E4 instead of Eb4)");

            // only the lowest key leads: a bend on E does nothing
            e.setNotePitchBend (2, 5.0f);
            render (e, 0.05, L, R);
            bool unbent = true;
            for (auto& v : e.getVoices()) if (v.isActive() && v.getKey() >= BowshotsPlayer::kKeyBase) unbent &= std::abs (v.getCurrentPitch() - (float) v.getNote()) < 0.02f;
            check (unbent, "a bend on a higher held key does not move the phrase (the lowest key leads)");
        }
        {   // e) Hold keeps the chord after the key goes up; Pause / Play / Stop work on it
            auto p = bowPreset(); p.bowshots.hold = 1;
            const auto eHeld = std::make_unique<VaskikasEngine>();
            VaskikasEngine& e = *eHeld; e.prepare (kSampleRate); e.setParameters (p, true); e.setTransport (120.0, 0.0, false);
            e.noteOn (1, 48, 0.9f);
            std::vector<float> L, R;
            render (e, 0.1, L, R);
            e.noteOff (1);
            render (e, 2.5, L, R);
            check (! bowNotesNow (e).empty() && e.getBowshotsPosition() > 4.0f, "with Hold the phrase keeps playing after the key is released (now at beat " + std::to_string (e.getBowshotsPosition()) + ")");
            check (! e.isKeyAlive (1), "with Hold the released key is handed back to the host (Bowshots keeps the chord, not the key)");

            e.setBowshotsDeck (BowshotsPlayer::kDeckPause);
            render (e, 0.3, L, R);
            const float pausedAt = e.getBowshotsPosition();
            check (bowNotesNow (e).empty() && pausedAt > 4.0f, "Pause silences it with the chord held, and keeps the place (beat " + std::to_string (pausedAt) + ")");
            render (e, 1.0, L, R);
            check (bowNotesNow (e).empty() && std::abs (e.getBowshotsPosition() - pausedAt) < 1e-4f, "while paused nothing plays and the place stays");
            e.setBowshotsDeck (BowshotsPlayer::kDeckPlay);
            render (e, 0.05, L, R);
            check (! bowNotesNow (e).empty() && e.getBowshotsPosition() > pausedAt && e.getBowshotsPosition() < pausedAt + 0.2f, "Play goes on from where Pause left it (beat " + std::to_string (e.getBowshotsPosition()) + ", " + std::to_string (bowNotesNow (e).size()) + " notes)");

            e.setBowshotsDeck (BowshotsPlayer::kDeckStop);
            render (e, 1.0, L, R);
            check (bowNotesNow (e).empty() && e.getBowshotsPosition() < 0.0f, "Stop ends it, and lets go of the chord Hold kept");
            e.setBowshotsDeck (BowshotsPlayer::kDeckPlay);
            render (e, 0.05, L, R);
            check (bowNotesNow (e) == expectedAt (p.bowshots, 0, -1, 0.0), "after Stop, Play starts again from the first chord, in the last chord played (C)");

            // a key pressed while paused always plays (the synth is never left paused and silent)
            e.setBowshotsDeck (BowshotsPlayer::kDeckPause);
            render (e, 0.2, L, R);
            check (bowNotesNow (e).empty(), "paused again: silent");
            e.noteOn (3, 53, 0.9f);
            render (e, 0.1, L, R);
            check (bowNotesNow (e) == expectedAt (p.bowshots, 5, -1, 0.0), "a key pressed while paused plays at once (F3: the phrase from its first chord, in F)");
        }
        {   // f) following the song: a key pressed at beat 5 joins bar 2's chord at once
            const auto p = bowPreset();
            const auto eHeld = std::make_unique<VaskikasEngine>();
            VaskikasEngine& e = *eHeld; e.prepare (kSampleRate); e.setParameters (p, true); e.setTransport (120.0, 5.0, true);
            std::vector<float> L0, R0;
            render (e, 0.05, L0, R0);
            check (bowNotesNow (e).empty(), "the song playing does not start Bowshots by itself");
            e.setTransport (120.0, 5.0, true);
            e.noteOn (1, 48, 0.9f);
            std::vector<float> L, R;
            render (e, 0.05, L, R);
            check (bowNotesNow (e) == expectedAt (p.bowshots, 0, -1, 5.0) && std::abs (e.getBowshotsPosition() - 5.1f) < 0.05f,
                   "with the song at beat 5, a key joins the chord under way (bar 2) at once, in time");
        }
        for (int way = 0; way < 3; ++way)
        {   // f2) Stop in the host stops the phrase, however it was started, and it stays stopped (asked for on 28 Dec 2026)
            auto p = bowPreset(); p.bowshots.hold = way == 1;
            const char* how[] { "a held key", "a chord kept by Hold", "Play" };
            const auto eHeld = std::make_unique<VaskikasEngine>();
            VaskikasEngine& e = *eHeld; e.prepare (kSampleRate); e.setParameters (p, true); e.setTransport (120.0, 5.0, true);
            std::vector<float> L, R;
            if (way == 2) e.setBowshotsDeck (BowshotsPlayer::kDeckPlay); else e.noteOn (1, 48, 0.9f);
            render (e, 0.05, L, R); if (way == 1) e.noteOff (1);
            render (e, 0.05, L, R); const bool before = ! bowNotesNow (e).empty();
            e.setTransport (120.0, 5.2, false);
            render (e, 0.05, L, R); bool silent = bowNotesNow (e).empty();
            for (int i = 0; i < 40; ++i) { render (e, 0.1, L, R); silent &= bowNotesNow (e).empty() && e.getBowshotsPosition() < 0.0f; }
            e.setTransport (120.0, 0.0, true); render (e, 0.1, L, R); silent &= bowNotesNow (e).empty();
            check (before && silent, std::string ("Stop in the host ends a phrase started by ") + how[way] + ", and it does not go on by itself");
            e.noteOff (1); e.setTransport (120.0, 0.0, false); e.noteOn (2, 50, 0.9f); render (e, 0.1, L, R);
            const bool again = ! bowNotesNow (e).empty(); e.stopBowshotsWithSong(); render (e, 0.1, L, R);
            check (again && bowNotesNow (e).empty(), "a new key plays again, and Stop with the song at rest ends that too");
        }
        {   // g) Play / Stop try the phrase out with no key, Bowshots on
            const auto p = bowPreset();
            const auto eHeld = std::make_unique<VaskikasEngine>();
            VaskikasEngine& e = *eHeld; e.prepare (kSampleRate); e.setParameters (p, true); e.setTransport (120.0, 0.0, false);
            e.setBowshotsDeck (BowshotsPlayer::kDeckPlay);
            std::vector<float> L, R;
            render (e, 0.1, L, R);
            check (bowNotesNow (e) == expectedAt (p.bowshots, 9, -1, 0.0), "Play with no key held plays the phrase in A");
            e.setBowshotsDeck (BowshotsPlayer::kDeckStop);
            render (e, 0.1, L, R);
            check (bowNotesNow (e).empty(), "Stop ends it");
        }
        {   // i) Off: keys play the synth as usual, and Play / Pause / Stop still try the phrase out
            auto p = bowPreset(); p.bowshots.on = 0;
            const auto eHeld = std::make_unique<VaskikasEngine>();
            VaskikasEngine& e = *eHeld; e.prepare (kSampleRate); e.setParameters (p, true); e.setTransport (120.0, 0.0, false);
            std::vector<float> L, R;
            e.noteOn (1, 50, 0.9f);
            render (e, 0.2, L, R);
            check (e.getVoiceForKey (1) != nullptr && bowNotesNow (e).empty() && rms (L, 0.05, 0.2) > 1e-3,
                   "Off: a key plays its own note and no phrase");
            e.noteOff (1);
            render (e, 0.5, L, R);
            e.setBowshotsDeck (BowshotsPlayer::kDeckPlay);
            render (e, 0.1, L, R);
            check (bowNotesNow (e) == expectedAt (p.bowshots, 2, -1, 0.0), "Off: Play tries the phrase out, in the last key played (D)");
            e.noteOn (2, 60, 0.9f);
            render (e, 0.1, L, R);
            check (e.getVoiceForKey (2) != nullptr && ! bowNotesNow (e).empty(), "Off: keys keep playing the synth while the phrase is tried out");
            e.noteOff (2);
            e.setBowshotsDeck (BowshotsPlayer::kDeckPause);
            render (e, 0.3, L, R);
            check (bowNotesNow (e).empty() && e.getBowshotsPosition() >= 0.0f, "Off: Pause keeps the place");
            e.setBowshotsDeck (BowshotsPlayer::kDeckStop);
            render (e, 0.3, L, R);
            check (bowNotesNow (e).empty() && e.getBowshotsPosition() < 0.0f, "Off: Stop ends it");
        }
        {   // j) switching Bowshots off while a key is down: the key plays as a plain note; on again: it leads a phrase
            auto p = bowPreset();
            const auto eHeld = std::make_unique<VaskikasEngine>();
            VaskikasEngine& e = *eHeld; e.prepare (kSampleRate); e.setParameters (p, true); e.setTransport (120.0, 0.0, false);
            std::vector<float> L, R;
            e.noteOn (1, 48, 0.9f);
            render (e, 0.2, L, R);
            p.bowshots.on = 0; e.setParameters (p);
            render (e, 0.2, L, R);
            check (bowNotesNow (e).empty() && e.getVoiceForKey (1) != nullptr, "switching Off with a key down: the phrase stops and the key plays its own note");
            p.bowshots.on = 1; e.setParameters (p);
            render (e, 0.2, L, R);
            check (! bowNotesNow (e).empty() && e.isKeyAlive (1), "switching On with a key down: the key leads a phrase again");
            e.noteOff (1);
            render (e, 2.0, L, R);
            check (e.getNumActiveVoices() == 0 && ! e.isKeyAlive (1), "and letting go ends everything");
        }
        {   // h) MIDI export
            BowSettings s; s.on = 1; s.phrase = 1; s.flair = 1;
            const auto ev = bowNotes (s, 0, -1, 4);
            const auto file = bowMidiFile (ev, 120.0, "test");
            int noteOns = 0;
            for (size_t i = 0; i + 2 < file.size(); ++i) if (file[i] == 0x90) ++noteOns;
            check (file.size() > 22 && file[0] == 'M' && file[1] == 'T' && file[2] == 'h' && file[3] == 'd' && noteOns >= (int) ev.size(),
                   "Save as MIDI: a valid file with " + std::to_string (ev.size()) + " notes over 4 passes (Flair on)");
            const auto again = bowNotes (s, 0, -1, 4);
            bool same = again.size() == ev.size();
            for (size_t i = 0; same && i < ev.size(); ++i) same = again[i].note == ev[i].note && std::abs (again[i].at - ev[i].at) < 1e-9;
            check (same, "Flair is repeatable: the same seed plays the same notes");
        }

        // Listening examples (with the presets' FX).
        for (auto [preset, file, playing, bpm] : { std::tuple<const char*, const char*, bool, double> { "TEST Bowshots Melancholy", "/10_bowshots_melancholy_hold_C3.wav", false, 90.0 },
                                                    { "TEST Bowshots Dark Pulse", "/11_bowshots_dark_pulse_song_110bpm.wav", true, 110.0 } })
        {
            uint32_t order = 0;
            auto p = loadPreset (preset, &order);
            const auto eHeld = std::make_unique<VaskikasEngine>();
            VaskikasEngine& e = *eHeld; e.prepare (kSampleRate); e.setParameters (p, true); e.setTransport (bpm, 0.0, playing);
            std::vector<float> L, R;
            render (e, 0.05, L, R);
            e.noteOn (1, 48, 0.85f);
            e.setBowshotsDeck (BowshotsPlayer::kDeckPlay);
            render (e, 15.0, L, R);
            e.noteOff (1);
            p.bowshots.on = 0; e.setParameters (p);   // Hold off -> let it ring out
            render (e, 4.0, L, R);
            float peak = 0.0f;
            for (float v : L) peak = std::max (peak, std::abs (v));
            writeWav (outDir + file, L, R);
            check (peak > 0.05f && peak <= dbToGain (-0.1f) + 1e-6f, std::string (preset) + " renders (peak " + std::to_string (20 * std::log10 (peak)) + " dBFS)");
        }
    }

    if (section ("12b", "Bowshots library: every phrase, as written and with Flair"))
    {
        int perGenre[kBowGenres] = {}, perRole[kBowRoles] = {}, perMood[kBowMoods] = {};
        int bad = 0, lowest = 127, highest = 0, most = 0, overlapping = 0;
        long notes = 0;
        std::set<std::string> names;
        static BowNote pass[kBowMost];
        for (int i = 0; i < kNumBowPhrases; ++i)
        {
            const auto& info = kBowPhrases[i];
            ++perGenre[info.genre]; ++perRole[info.role]; ++perMood[info.mood];
            names.insert (info.name);
            notes += info.numNotes;
            for (int flair = 0; flair < 2; ++flair)
                for (long p = 0; p < (flair ? 4 : 1); ++p)
                {
                    BowSettings s; s.on = 1; s.phrase = i; s.flair = flair; s.seed = 7 + i;
                    const int n = buildBowPass (s, p, pass, kBowMost);
                    const double beats = bowPassBeats (s);
                    bool ok = n > 0 && n < kBowMost && beats >= 4.0;
                    for (int k = 0; k < n && ok; ++k)
                    {
                        ok = pass[k].at >= 0.0f && pass[k].at < beats + 0.5 && pass[k].len > 0.0f && pass[k].vel > 0.0f && pass[k].vel <= 1.0f;
                        for (int rootPc = 0; rootPc < 12; ++rootPc)
                        {
                            const int note = bowOnPiano (bowRootNote (info.role, rootPc) + bowSemis (pass[k].deg, info.scale, pass[k].alt));
                            lowest = std::min (lowest, note); highest = std::max (highest, note);
                        }
                        // a line is one note at a time (a legato overlap of a tick or two is fine)
                        if (info.role == kRoleLine && flair == 0 && k + 1 < n && pass[k].at + pass[k].len > pass[k + 1].at + 0.2f) ++overlapping;
                    }
                    most = std::max (most, n);
                    if (! ok) { ++bad; std::printf ("  !! phrase %d (%s), flair %d, pass %ld\n", i, info.name, flair, p); }
                }
        }
        std::printf ("  %d phrases, %ld notes as written; the busiest pass has %d notes; MIDI notes %d to %d over all keys\n", kNumBowPhrases, notes, most, lowest, highest);
        std::printf ("  by genre:");
        for (int g = 0; g < kBowGenres; ++g) std::printf (" %s %d", kBowGenreNames[g], perGenre[g]);
        std::printf ("\n  by role:");
        for (int r = 0; r < kBowRoles; ++r) std::printf (" %s %d", kBowRoleNames[r], perRole[r]);
        std::printf ("\n  by mood:");
        for (int m = 0; m < kBowMoods; ++m) std::printf (" %s %d", kBowMoodNames[m], perMood[m]);
        std::printf ("\n");
        check (kNumBowPhrases == 1200 + perRole[kRolePlayers] && perRole[kRolePlayers] >= 65 && (int) names.size() == kNumBowPhrases, "1,200 phrases and the ones for players behind them, every one with its own name");
        int older[kBowGenres] {}; for (int i = 0; i < 1200; ++i) ++older[kBowPhrases[i].genre];
        check (older[0] == 200 && older[1] == 200 && older[2] == 100 && older[3] == 100 && older[4] == 100 && older[5] == 200 && older[6] == 200 && older[7] == 100,
               "200 classical, 200 cinematic, 100 jazz, 100 soul, 100 gospel, 200 trance, 200 house, 100 hip-hop among the first 1,200");
        check (bad == 0, "every phrase builds, as written and through four passes of Flair");
        check (lowest >= 21 && highest <= 108, "every note is on the piano in every key (A0 to C8)");
        check (overlapping == 0, "lines play one note at a time");
        check (std::string (kBowPhrases[0].name) == "Melancholy" && kBowPhrases[2].role == kRoleProgression && kBowPhrases[3].role == kRoleLine,
               "the four phrases of 0.3 keep their numbers (songs and presets store the number)");
    }

    //==========================================================================
    if (section ("12c", "Bowshots automation: few phrases have any, it moves what it says, and nothing where there is none"))
    {
        const auto phraseNamed = [] (const std::string& name) { for (int i = 0; i < kNumBowPhrases; ++i) if (name == kBowPhrases[i].name) return i; return -1; };
        const auto soundNamed = [] (const std::string& name) { for (const auto& b : factoryBank()) if (b.name == name) return presets::parametersFrom (b.text); return EngineParameters {}; };
        const auto play = [] (EngineParameters p, double seconds, std::vector<float>& L, std::vector<float>& R)
        {
            p.bowshots.on = 1;
            auto e = std::make_unique<VaskikasEngine>(); e->prepare (kSampleRate); e->setParameters (p, true); e->setTransport (120.0, 0.0, false);
            e->noteOn (1, 57, 0.78f); L.assign ((size_t) (seconds * kSampleRate) / 64 * 64, 0.0f); R = L;
            for (size_t at = 0; at < L.size(); at += 64) e->render (L.data() + at, R.data() + at, 64);
        };
        const auto power = [] (const std::vector<float>& x, double from, double to) { double s = 0.0; for (auto i = (size_t) (from * kSampleRate); i < (size_t) (to * kSampleRate); ++i) s += (double) x[i] * x[i]; return s + 1.0e-12; };
        const auto bright = [&] (const std::vector<float>& x, double from, double to) { double s = 0.0; for (auto i = (size_t) (from * kSampleRate) + 1; i < (size_t) (to * kSampleRate); ++i) s += std::pow ((double) x[i] - x[i - 1], 2.0); return 10.0 * std::log10 (s / power (x, from, to)); };

        // a) The phrases that have some: a handful, none of the first 1,200, and every lane of theirs moves something.
        {
            int count = 0; bool fine = true;
            for (const auto& a : kBowAutomation)
            {
                ++count; fine = fine && a.phrase >= 1200 && a.phrase < kNumBowPhrases && a.lane[0].moves();
                for (const auto& l : a.lane) fine = fine && l.shape < (int) BowShape::count && l.over < (int) BowOver::count && std::abs (l.amount) <= 1.0f;
            }
            check (fine && count >= 1 && count <= kNumBowPhrases / 50, std::to_string (count) + " phrases have automation written into them, no older one among them");
        }

        std::vector<float> L, R, L2, R2;
        // b) Lanes that move nothing are a phrase without any, sample for sample; a phrase that has some is changed by it.
        {
            auto p = soundNamed ("Anthem Horn Pad"); p.bowshots.phrase = phraseNamed ("Hold the Chord");
            play (p, 3.0, L, R); p.bowshots.automation = 2; play (p, 3.0, L2, R2);
            const bool changed = L != L2;                       // (its own lane is heard; the swells of its notes are in both)
            p.bowshots.phrase = 20; play (p, 3.0, L, R); p.bowshots.automation = 1; play (p, 3.0, L2, R2);
            check (changed && L == L2 && R == R2, "as written it is heard, and switched off or with empty lanes not a sample is different from none");
        }
        // c) What it says: cutoff opens over the phrase, pan goes to and fro, volume falls over each note, and the one for the whole sound (the ensemble) gets there.
        {
            EngineParameters p; p.winds.on = false; p.engineA.cutoffHz = 1500.0f; p.engineA.filterEnvOctaves = 0.0f;
            p.modulation.matrix = {}; p.bowshots.phrase = 0; p.bowshots.swell = 0.0f; p.bowshots.length = 1.0f; p.bowshots.automation = 2;
            const double pass = bowPassBeats (p.bowshots) * 0.5;
            const auto lane = [&] (BowMove to, BowShape shape, BowOver over, float amount) { p.bowshots.lane[0] = { (int) to, (int) shape, (int) over, amount }; play (p, pass, L, R); };
            p.bowshots.automation = 1; play (p, pass, L2, R2); p.bowshots.automation = 2;
            lane (BowMove::cutoff, BowShape::fall, BowOver::phrase, -0.8f);
            const double early = bright (L, 0.5, 2.0) - bright (L2, 0.5, 2.0), late = bright (L, pass - 0.6, pass - 0.1) - bright (L2, pass - 0.6, pass - 0.1);
            std::printf ("  cutoff 2.4 octaves under and up over the phrase: %.1f dB duller at its beginning, %.1f at its end\n", -early, -late);
            check (early < -4.0 && std::abs (late) < 2.0, "a cutoff that opens over the phrase starts dull and ends where the sound is");
            lane (BowMove::pan, BowShape::step, BowOver::bar, 0.8f);
            const auto side = [&] (double from) { return 10.0 * std::log10 (power (R, from + 0.4, from + 1.9) / power (L, from + 0.4, from + 1.9)); };
            std::printf ("  pan a bar to each side: %+.1f dB, then %+.1f dB\n", side (0.0), side (2.0));
            check (side (0.0) < -5.0 && side (2.0) > 5.0, "pan by step goes a bar to the left and a bar to the right");
            lane (BowMove::ensemble, BowShape::fall, BowOver::phrase, -1.0f);
            check (L != L2, "what is one for the whole sound is moved too");
        }
        // d) To and from the host: nothing is written where nothing moves; brightness and pressure go along as Mod X and Mod Y, cutoff where the sound lets Mod X move it.
        {
            BowSettings s; s.phrase = phraseNamed ("Forest Chorale"); s.on = 1; s.automation = 2; s.lane[0] = { (int) BowMove::pan, (int) BowShape::step, (int) BowOver::note, 0.6f };
            const auto notes = bowNotes (s, 9); bool left = false, right = false;
            for (auto& n : notes) { left = left || n.pan < -0.3f; right = right || n.pan > 0.3f; }
            const auto moves = [] (const std::vector<BowMidiMove>& all) { size_t n = 0; for (auto& m : all) n += m.expression ? 0 : 1; return n; };      // (not the swells of the notes)
            check (left && right && moves (bowCurves (s, 1, 1.5f)) == 0, "the notes of a phrase whose lane goes from side to side have their pan with them in the piano roll");
            s.phrase = phraseNamed ("Hold the Chord"); s.lane[0] = { (int) BowMove::cutoff, (int) BowShape::fall, (int) BowOver::phrase, -0.7f };
            const auto with = bowNotes (s, 9, -1, 1, 2.1f), without = bowNotes (s, 9, -1, 1, 0.0f);
            const auto curve = bowCurves (s, 1, 2.1f);
            const auto file = bowMidiFile (with, 120.0, "x", curve); int controllers = 0;
            for (size_t i = 0; i + 1 < file.size(); ++i) controllers += (file[i] & 0xF0) == 0xB0 && file[i + 1] == 74 ? 1 : 0;
            check (with.front().modX < -0.7f && with.back().modX > with.front().modX + 0.5f && without.front().modX == 0.0f && moves (bowCurves (s, 1, 0.0f)) == 0 && moves (curve) > 100 && controllers > 100,
                   "a cutoff goes along as Mod X, note by note in the piano roll and as a curve in the MIDI file");
        }
        // e) How a phrase in parts is played: a held note begins under its level and gives way at its end, a note on the same breath goes
        //    on from where the one before it was, and nothing is so far off the grid that it changes places. The older phrases have none.
        {
            bool joined = true, near = true, plain = true; int swells = 0, slurs = 0;
            std::vector<BowNote> pass ((size_t) kBowMost), written ((size_t) kBowMost);
            for (int i = 0; i < kNumBowPhrases; ++i)
            {
                BowSettings s; s.phrase = i; s.swing = 0;
                const int n = decodeBow (i, written.data(), kBowMost);
                for (int k = 0; k < n; ++k)
                {
                    const auto& t = written[(size_t) k].touch;
                    if (! bowInParts (kBowPhrases[i].role)) { plain = plain && t.late == 0 && t.tail == 0 && t.arm == 0 && t.pan == 0 && ! s.isPlayed(); continue; }
                    near = near && std::abs (t.late) <= 110; swells += t.arm != 0 ? 1 : 0;
                }
                if (! bowInParts (kBowPhrases[i].role)) continue;
                const int m = buildBowPass (s, 0, pass.data(), kBowMost);
                for (int k = 0; k < m; ++k)
                {
                    if (! pass[(size_t) k].slurs || pass[(size_t) k].touch.arm == 0) continue;
                    bool one = false;
                    for (int j = 0; j < m; ++j)
                        if (j != k && ((pass[(size_t) j].colour ^ pass[(size_t) k].colour) & kBowColour) == 0 && std::abs (pass[(size_t) j].at - (pass[(size_t) k].at + pass[(size_t) k].len - 1.0f / 12.0f)) < 0.05f)
                            one = one || pass[(size_t) j].touch.arm == 0 || (pass[(size_t) j].touch.arm >> 4) == (pass[(size_t) k].touch.arm & 15)
                                       || std::abs (32.0f * (pass[(size_t) j].vel - pass[(size_t) k].vel) - (float) (pass[(size_t) j].touch.arm >> 4) + (float) (pass[(size_t) k].touch.arm & 15)) < 6.0f;      // (or it goes on from the same loudness)
                    joined = joined && one; ++slurs;
                }
            }
            std::printf ("  %d notes swell, %d of them go on into the next on one breath\n", swells, slurs);
            check (plain && near && joined && swells > 600 && slurs > 250, "held notes swell and give way, slurred ones without a step between them, and no older phrase is touched");
            check (bowArmAt (0x93, 0.0f) == -9.0f && bowArmAt (0x93, 1.0f) == -3.0f && bowArmAt (0x93, 0.6f) == 0.0f && bowArmAt (0, 0.3f) == 0.0f, "an arm begins and ends where it says, and comes to its full level between");
            auto p = soundNamed ("Horn Choir"); p.bowshots.phrase = phraseNamed ("Forest Chorale"); p.bowshots.swell = 0.0f;
            play (p, 2.0, L, R); p.bowshots.automation = 1; play (p, 2.0, L2, R2);
            const double begins = 10.0 * std::log10 (power (L, 0.1, 0.4) / power (L2, 0.1, 0.4)), full = 10.0 * std::log10 (power (L, 1.2, 1.7) / power (L2, 1.2, 1.7));
            std::printf ("  a held chord as it is played, against its notes alone: %+.1f dB at its beginning, %+.1f dB in the middle\n", begins, full);
            check (begins < -1.5 && std::abs (full) < 2.0, "and it is heard: a soft beginning, and the level of the note in the middle");
            BowSettings s; s.phrase = p.bowshots.phrase; bool drawn = false; for (const auto& m : bowCurves (s, 1, 0.0f)) drawn = drawn || (m.expression && m.value < 0.8f);
            check (drawn, "a MIDI file has the swells as expression");
            // The breath as a lane, and the mute: both reach the players.
            p = soundNamed ("Concert Trumpet"); p.bowshots.phrase = phraseNamed ("Long Way Home"); p.bowshots.swell = 0.0f; p.bowshots.automation = 2;
            play (p, 2.0, L, R); p.bowshots.lane[0] = { (int) BowMove::breath, (int) BowShape::fall, (int) BowOver::phrase, -1.0f }; play (p, 2.0, L2, R2);
            const double softer = 10.0 * std::log10 (power (L2, 0.4, 1.0) / power (L, 0.4, 1.0));
            std::printf ("  less breath by a lane: %+.1f dB\n", softer);
            check (softer < -4.0, "a lane of breath makes the players softer");
            p = soundNamed ("Plunger Trombone"); p.modulation.matrix = {}; p.winds.muteOpen = 0.0f; p.bowshots.phrase = phraseNamed ("Slide Rule"); p.bowshots.swell = 0.0f; p.bowshots.automation = 1;
            play (p, 2.0, L, R); p.bowshots.automation = 2; p.bowshots.lane[0] = { (int) BowMove::muteOpen, (int) BowShape::fall, (int) BowOver::phrase, 1.0f }; play (p, 2.0, L2, R2);
            const auto top = [] (const std::vector<float>& x)       // (2.5 kHz, a band an octave wide, four times over: the tone, not the air above it)
            {
                const double w = 2.0 * 3.14159265358979 * 2500.0 / kSampleRate, a = std::sin (w) * 0.35, g = a / (1.0 + a), b1 = -2.0 * std::cos (w) / (1.0 + a), b2 = (1.0 - a) / (1.0 + a);
                double e = 1.0e-12, z[4][4] {};
                for (size_t i = 0; i < (size_t) (1.5 * kSampleRate); ++i)
                {
                    double v = x[i];
                    for (auto& q : z) { const double y = g * (v - q[1]) - b1 * q[2] - b2 * q[3]; q[1] = q[0]; q[0] = v; q[3] = q[2]; q[2] = y; v = y; }
                    if (i > (size_t) (0.2 * kSampleRate)) e += v * v;
                }
                return 10.0 * std::log10 (e);
            };
            const double opens = top (L2) - top (L);
            std::printf ("  the plunger opened by a lane: %+.1f dB more at the top\n", opens);
            check (opens > 3.0, "and a lane of the mute opens it");
        }
    }

    if (section ("13", "FX suite"))
    {
        auto renderWith = [] (const EngineParameters& p, std::vector<float>& L, std::vector<float>& R, const std::function<void (double)>& tick = {})
        {
            const auto eHeld = std::make_unique<VaskikasEngine>();
            VaskikasEngine& e = *eHeld; e.prepare (kSampleRate); e.setParameters (p, true); e.setTransport (120.0, 0.0, false);
            for (int n : { 48, 55, 60, 64 }) e.noteOn (n, n, 0.8f);
            render (e, 1.5, L, R, tick ? [&] (double t) { tick (t); e.setParameters (p); } : std::function<void (double)> {});
            for (int n : { 48, 55, 60, 64 }) e.noteOff (n);
            render (e, 2.0, L, R);
        };
        const auto dryP = solinaPreset();
        std::vector<float> dryL, dryR;
        renderWith (dryP, dryL, dryR);

        const std::pair<int, std::vector<std::pair<int, float>>> setups[] = {
            { fx::FxDistort, { { fx::DistMix, 1.0f }, { fx::DistDrive, 0.6f }, { fx::DistType, 7.0f } } },
            { fx::FxPhaser,  { { fx::PhMix, 1.0f } } },
            { fx::FxChorus,  { { fx::ChMix, 1.0f }, { fx::ChType, 5.0f } } },
            { fx::FxDelay,   { { fx::DlMix, 0.5f }, { fx::DlFeed, 0.6f } } },
            { fx::FxReverb,  { { fx::RvMix, 0.5f }, { fx::RvDecay, 4.0f } } },
            { fx::FxComp,    { { fx::CMix, 1.0f }, { fx::CPush, 12.0f } } },
            { fx::FxEq,      { { fx::E1G, 9.0f }, { fx::E1F, 1000.0f }, { fx::ELoCut, 200.0f } } },
        };
        for (auto& [effect, values] : setups)
        {
            auto p = dryP;
            for (auto [param, v] : values) p.fx.v[(size_t) param] = v;
            std::vector<float> L, R;
            renderWith (p, L, R);
            double diff = 0, ref = 0; bool finite = true; float peak = 0;
            for (size_t i = 0; i < L.size(); ++i) { diff += (L[i] - dryL[i]) * (L[i] - dryL[i]); ref += dryL[i] * dryL[i]; finite &= std::isfinite (L[i]) && std::isfinite (R[i]); peak = std::max (peak, std::abs (L[i])); }
            const double changeDb = 10.0 * std::log10 (diff / std::max (1e-12, ref));
            check (finite && peak <= dbToGain (-0.1f) + 1e-6f && changeDb > -30.0,
                   std::string (fx::kFxNames[effect]) + ": active (difference " + std::to_string (changeDb) + " dB re dry), finite, under the ceiling");
            if (effect == fx::FxDelay || effect == fx::FxReverb)
            {
                double tail = 0, dryTail = 0;
                for (size_t i = (size_t) (3.0 * kSampleRate); i < L.size(); ++i) { tail += L[i] * L[i]; dryTail += dryL[i] * dryL[i]; }
                check (tail > 10.0 * dryTail, std::string (fx::kFxNames[effect]) + " leaves a tail after the notes end");
            }
        }

        {   // Smoke, the chorus type of Vaskikas' own: it glows with the music, goes out after it, and takes over without a click
            auto p = dryP; p.fx.v[(size_t) fx::ChMix] = 0.8f; p.fx.v[(size_t) fx::ChType] = (float) fx::kSmoke; p.fx.v[(size_t) fx::ChNoise] = 0.0f;
            std::vector<float> L, R, L2, R2; renderWith (p, L, R);
            p.fx.v[(size_t) fx::ChNoise] = 1.0f; renderWith (p, L2, R2);
            const auto between = [&] (double from, double to) { double d = 0, s = 0; for (size_t i = (size_t) (from * kSampleRate); i < (size_t) (to * kSampleRate); ++i) { d += (L2[i] - L[i]) * (L2[i] - L[i]); s += L[i] * L[i]; } const double n = (to - from) * kSampleRate; return std::pair { 10.0 * std::log10 (d / n + 1e-15), 10.0 * std::log10 (s / n + 1e-15) }; };
            const auto playing = between (0.5, 1.4), over = between (3.2, 3.5);
            std::printf ("  the air of Smoke: %.1f dB under the music, and %.1f dB once it is over\n", playing.second - playing.first, over.first);
            check (playing.second - playing.first > 10.0 && playing.second - playing.first < 40.0 && over.first < playing.first - 12.0, "Smoke glows with the music and goes out after it");
            const auto e = std::make_unique<VaskikasEngine>(); e->prepare (kSampleRate); p.fx.v[(size_t) fx::ChGate] = 1.0f; e->setParameters (p, true); L2.clear(); R2.clear(); render (*e, 0.5, L2, R2);
            float most = 0.0f; for (float x : L2) most = std::max (most, std::abs (x));
            check (most < 1.0e-6f, "and nothing is heard of it before the first note");
            int kind = 0; p.fx.v[(size_t) fx::ChNoise] = 0.0f;
            renderWith (p, L, R, [&] (double t) { const int k = (int) (t / 0.2); if (k != kind) { kind = k; p.fx.v[(size_t) fx::ChType] = k % 2 ? 0.0f : (float) fx::kSmoke; } });
            float step = 0.0f, dryStep = 0.0f; for (size_t i = 1; i < (size_t) (1.5 * kSampleRate); ++i) { step = std::max (step, std::abs (L[i] - L[i - 1])); dryStep = std::max (dryStep, std::abs (dryL[i] - dryL[i - 1])); }
            check (step < 1.6f * dryStep, "changing to it and back while playing: no clicks (max step " + std::to_string (step) + ", dry " + std::to_string (dryStep) + ")");
        }

        {   // reordering while playing does not click; the FX Chain preset renders
            auto p = loadPreset ("TEST FX Chain");
            std::vector<float> L, R;
            int flips = 0;
            renderWith (p, L, R, [&] (double t)
            {
                const int k = (int) (t / 0.25);
                if (k != flips) { flips = k; fx::FxOrder o = fx::unpackOrder (p.fx.order); std::rotate (o.begin(), o.begin() + 1, o.end()); p.fx.order = fx::packOrder (o); }
            });
            float maxStep = 0.0f, peak = 0.0f;
            for (size_t i = 1; i < L.size(); ++i) { maxStep = std::max (maxStep, std::abs (L[i] - L[i - 1])); peak = std::max (peak, std::abs (L[i])); }
            check (maxStep < 0.2f, "changing the effect order " + std::to_string (flips) + " times while playing: no clicks (max step " + std::to_string (maxStep) + ")");

            std::vector<float> L2, R2;
            renderWith (loadPreset ("TEST FX Chain"), L2, R2);
            writeWav (outDir + "/12_fx_chain.wav", L2, R2);
        }
    }

    //==========================================================================
    if (section ("14", "Mod matrix: LFO 1 -> pitch"))
    {
        auto p = measurementPreset();
        p.lfo[0].shape = LfoShape::sine; p.lfo[0].rateHz = 2.0f; p.lfo[0].sync = false;
        p.modulation.matrix[0] = { ModSource::lfo1, ModDest::pitch, 0.05f };   // 0.05 x 24 st = +/-1.2 st
        const auto eHeld = std::make_unique<VaskikasEngine>();
        VaskikasEngine& e = *eHeld; e.prepare (kSampleRate); e.setParameters (p, true);
        e.noteOn (1, 60, 1.0f);
        std::vector<float> L, R;
        double lo = 1e9, hi = -1e9;
        render (e, 2.0, L, R, [&] (double t)
        {
            auto* v = e.getVoiceForKey (1);
            if (t < 0.2 || v == nullptr || v->getDebugFrequency() <= 0.0f) return;
            const double c = centsBetween (v->getDebugFrequency(), 261.6256);
            lo = std::min (lo, c); hi = std::max (hi, c);
        });
        check (hi - lo > 220.0 && hi - lo < 260.0, "pitch sweeps " + std::to_string (hi - lo) + " cents peak to peak (expected 240)");
    }

    //==========================================================================
    if (section ("15", "CPU: 16 voices + 16 players + granular + gate + all 7 effects"))
    {
        auto p = loadPreset ("TEST FX Chain");
        p.winds.on = true; p.winds.choice = idTrumpet; p.layers.xyY = 0.6f; p.layers.granularMix = 0.3f; p.layers.xyX = 0.7f;
        p.gate.on = true;
        p.fx.v[(size_t) fx::PhMix] = 0.3f; p.fx.v[(size_t) fx::RvMix] = 0.3f;
        const auto eHeld = std::make_unique<VaskikasEngine>();
        VaskikasEngine& e = *eHeld; e.prepare (kSampleRate); e.setParameters (p, true);
        for (int i = 0; i < 16; ++i) e.noteOn (i + 1, 40 + i * 2, 0.8f);
        std::vector<float> L (512), R (512);
        const int blocks = (int) (20.0 * kSampleRate / 512);
        // (GitHub's machines are shared: another program can only make it slower, so a run over the limit gets two more goes and the least counts)
        double load = 1e9;
        for (int go = 0; go < 3 && load >= 20.0; ++go)
        {
            const auto t0 = std::chrono::steady_clock::now();
            for (int b = 0; b < blocks; ++b) e.render (L.data(), R.data(), 512);
            const double secs = std::chrono::duration<double> (std::chrono::steady_clock::now() - t0).count();
            load = std::min (load, 100.0 * secs / 20.0);
            std::printf ("  20 s of audio rendered in %.3f s -> %.2f%% of one core\n", secs, 100.0 * secs / 20.0);
        }
        check (load < 20.0, "everything on, 16 voices: under 20% of one core on this machine");
    }

    //==========================================================================
    if (section ("6b", "Safety net: a sample that is not a number"))
    {
        const auto eHeld = std::make_unique<VaskikasEngine>();
        VaskikasEngine& e = *eHeld;
        e.prepare (kSampleRate);
        auto p = solinaPreset();
        e.setParameters (p, true);
        e.noteOn (1, 60, 0.8f);
        std::vector<float> L, R;
        render (e, 0.5, L, R);
        check (e.getRecoveryCount() == 0, "a healthy run never trips the safety net");
        e.injectFaultForTest();   // one bad sample into the voice bus: it would live on in the ensemble, the delays and the reverb
        render (e, 0.1, L, R);
        const int tripped = e.getRecoveryCount();
        bool finite = true;
        for (size_t i = 0; i < L.size(); ++i) finite &= std::isfinite (L[i]) && std::isfinite (R[i]);
        e.noteOn (2, 64, 0.8f);
        const size_t from = L.size();
        render (e, 0.5, L, R);
        for (size_t i = from; i < L.size(); ++i) finite &= std::isfinite (L[i]) && std::isfinite (R[i]);
        check (tripped > 0 && finite, "a not-a-number in the chain never reaches the output (the engine started clean " + std::to_string (tripped) + " time)");
        check (rms (L, (double) from / kSampleRate + 0.1, (double) L.size() / kSampleRate) > 1e-3 && e.getRecoveryCount() == tripped,
               "and the next note plays as usual: no reload needed");
    }

    //==========================================================================
    if (section ("16", "Every factory preset: one chord (Cm, 2.4 s and its tail); every " + std::to_string (std::max (1, (int) factoryBank().size() / 30))
                     + "th one the whole phrase (Cm Ab Eb Bb, 2 s each, 4 s of tail)"))
    {
        const auto& bank = factoryBank();
        const int every = std::max (1, (int) bank.size() / 30);
        std::filesystem::create_directories (outDir + "/presets");

        // The plugin reads the bank with JUCE's XML parser, which drops a preset with a bare
        // '&' or '<' in an attribute (0.3.1 lost two presets and garbled a menu heading).
        // Check each preset is clean XML text, has what the browser needs, and a name of its own.
        {
            int clean = 0;
            std::set<std::string> seen;
            for (const auto& bp : bank)
            {
                const std::string& text = bp.text;
                bool ok = ! bp.name.empty() && ! bp.category.empty() && seen.insert (bp.name).second;
                for (size_t i = text.find ('&'); ok && i != std::string::npos; i = text.find ('&', i + 1))
                {
                    const std::string rest = text.substr (i, 6);
                    ok = rest.rfind ("&amp;", 0) == 0 || rest.rfind ("&lt;", 0) == 0 || rest.rfind ("&gt;", 0) == 0
                      || rest.rfind ("&quot;", 0) == 0 || rest.rfind ("&apos;", 0) == 0 || rest.rfind ("&#", 0) == 0;
                }
                // Inside the opening tag, '<' may only start it.
                const size_t tagEnd = text.find ('>');
                if (ok && tagEnd != std::string::npos)
                    ok = text.substr (1, tagEnd - 1).find ('<') == std::string::npos;
                if (! ok) std::printf ("  !! %s is not clean XML, has no category, or its name is taken\n", bp.name.c_str());
                clean += ok ? 1 : 0;
            }
            check (clean == (int) bank.size(), "all " + std::to_string (bank.size()) + " factory presets are clean XML with a category and a name of their own");

        }

        const int chords[4][4] = { { 48, 51, 55, 60 }, { 44, 48, 51, 56 }, { 51, 55, 58, 63 }, { 46, 50, 53, 58 } };
        std::printf ("  %-28s %8s %8s %8s %9s %6s\n", "preset", "peak dB", "rms dB", "tail dB", "bright Hz", "corr");
        // The short check (one chord, clean and in level) for all the others, on every core.
        struct ShortCheck { bool finite = true; float peak = 0.0f; double rmsDb = -200.0; };
        std::vector<ShortCheck> shortChecks (bank.size());
        {
            std::atomic<size_t> next { 0 };
            std::vector<std::thread> pool;
            for (unsigned t = 0; t < std::max (1u, std::thread::hardware_concurrency()); ++t)
                pool.emplace_back ([&]
                {
                    for (size_t index = next++; index < bank.size(); index = next++)
                    {
                        if (index % (size_t) every == 0) continue;
                        auto p = presets::parametersFrom (bank[index].text);
                        p.bowshots.on = 0;
                        auto engine = std::make_unique<VaskikasEngine>();
                        auto& e = *engine;
                        e.prepare (kSampleRate); e.setParameters (p, true); e.setTransport (120.0, 0.0, true);
                        std::vector<float> L, R;
                        for (int n = 0; n < 4; ++n) e.noteOn ((NoteKey) (1 + n), chords[0][n], 0.6f + 0.08f * (float) n);
                        render (e, 2.4, L, R);
                        for (int n = 0; n < 4; ++n) e.noteOff ((NoteKey) (1 + n));
                        const size_t held = L.size();
                        render (e, 1.2, L, R);
                        ShortCheck sc; double best = 0.0;
                        for (size_t i = 0; i < L.size(); ++i)
                        {
                            sc.finite = sc.finite && std::isfinite (L[i]) && std::isfinite (R[i]);
                            sc.peak = std::max (sc.peak, std::max (std::abs (L[i]), std::abs (R[i])));
                        }
                        // Slow sounds are loudest late and plucks early: the loudest 0.4 s counts.
                        const size_t win = (size_t) (0.4 * kSampleRate);
                        for (size_t from = 0; from + win <= held; from += win / 2)
                        {
                            double sum = 0;
                            for (size_t i = from; i < from + win; ++i) sum += 0.5 * ((double) L[i] * L[i] + (double) R[i] * R[i]);
                            best = std::max (best, std::sqrt (sum / (double) win));
                        }
                        sc.rmsDb = 20 * std::log10 (std::max (1e-9, best));
                        shortChecks[index] = sc;
                    }
                });
            for (auto& t : pool) t.join();
        }
        int inLevel = 0, shortOnes = 0;
        for (size_t index = 0; index < bank.size(); ++index)
        {
            const auto& name = bank[index].name;
            auto p = presets::parametersFrom (bank[index].text);
            p.bowshots.on = 0;   // the sound itself, not a phrase
            if (index % (size_t) every != 0)
            {
                const auto& sc = shortChecks[index];
                const bool ok = sc.finite && sc.peak <= dbToGain (-0.1f) + 1e-6f && sc.rmsDb > -40.0 && sc.rmsDb < -8.0;   // the slowest swells are still on their way up
                if (! ok) std::printf ("  !! %s: peak %.1f dB, loudest 0.4 s %.1f dB\n", name.c_str(), 20 * std::log10 (std::max (1e-9f, sc.peak)), sc.rmsDb);
                inLevel += ok ? 1 : 0;
                ++shortOnes;
                continue;
            }
            const auto eHeld = std::make_unique<VaskikasEngine>();
            VaskikasEngine& e = *eHeld; e.prepare (kSampleRate); e.setParameters (p, true); e.setTransport (120.0, 0.0, true);
            std::vector<float> L, R;
            NoteKey key = 1;
            for (int c = 0; c < 4; ++c)
            {
                for (int n = 0; n < 4; ++n) e.noteOn (key + n, chords[c][n], 0.6f + 0.08f * (float) n);
                render (e, 2.0, L, R);
                for (int n = 0; n < 4; ++n) e.noteOff (key + n);
                key += 4;
            }
            const size_t tailFrom = L.size();
            render (e, 4.0, L, R);

            bool finite = true; float peak = 0.0f;
            double sum = 0, diff = 0, lr = 0, ll = 0, rr = 0, tail = 0;
            const size_t a = (size_t) (0.5 * kSampleRate), b = tailFrom;
            for (size_t i = 0; i < L.size(); ++i)
            {
                finite &= std::isfinite (L[i]) && std::isfinite (R[i]);
                peak = std::max (peak, std::max (std::abs (L[i]), std::abs (R[i])));
                if (i >= a && i < b)
                {
                    sum += 0.5 * ((double) L[i] * L[i] + (double) R[i] * R[i]);
                    const double d = (double) L[i] - L[i - 1];
                    diff += d * d;
                    lr += (double) L[i] * R[i]; ll += (double) L[i] * L[i]; rr += (double) R[i] * R[i];
                }
                if (i >= L.size() - (size_t) kSampleRate) tail += 0.5 * ((double) L[i] * L[i] + (double) R[i] * R[i]);
            }
            // Plucks fade within a chord, so the level is the louder of: the whole held part, or the first 0.4 s of each chord.
            double onsets = 0;
            for (int c = 0; c < 4; ++c)
                for (size_t i = (size_t) (c * 2.0 * kSampleRate); i < (size_t) ((c * 2.0 + 0.4) * kSampleRate); ++i)
                    onsets += 0.5 * ((double) L[i] * L[i] + (double) R[i] * R[i]);
            const double level = std::max (std::sqrt (sum / (double) (b - a)), std::sqrt (onsets / (4 * 0.4 * kSampleRate)));
            const double tailRms = std::sqrt (tail / kSampleRate);
            const double bright = kSampleRate / (2.0 * 3.14159265) * std::sqrt (diff / std::max (1e-12, ll));
            const double corr = lr / std::sqrt (std::max (1e-12, ll * rr));
            const double peakDb = 20 * std::log10 (std::max (1e-9f, peak)), rmsDb = 20 * std::log10 (std::max (1e-9, level));
            std::printf ("  %-28s %8.1f %8.1f %8.1f %9.0f %6.2f\n", name.c_str(), peakDb, rmsDb, 20 * std::log10 (std::max (1e-9, tailRms)), bright, corr);
            writeWav (outDir + "/presets/" + name + ".wav", L, R);
            // (a swell longer than its chord is still on its way up when the chord ends, and players with all of their range between soft and loud leave room for the loudest;
            //  players draw their chances anew on every kind of machine: a muted bass trombone measures -28.1 dB on Windows, -29.3 on Linux and -30.2 on a Mac)
            const double least = p.engineA.ampAttack > 2.0f ? -40.0 : p.winds.on && p.winds.dynamics > 0.95f ? -34.0 : p.winds.on ? -32.0 : -30.0;
            check (finite && peak <= dbToGain (-0.1f) + 1e-6f && rmsDb > least && rmsDb < -9.0,
                   name + ": clean and in level (peak " + std::to_string ((int) std::lround (peakDb)) + " dB, rms " + std::to_string ((int) std::lround (rmsDb)) + " dB)");
        }
        check (inLevel == shortOnes, "the other " + std::to_string (shortOnes) + " presets: one chord each, clean and in level");
    }

    if (section ("17", "Chords stay clean: intermodulation in the stages every note passes through"))
    {
        // Two tones (300 Hz + 400 Hz, 0.7 peak together: a loud chord on the string bus)
        // through the ensemble and the tape stage. A bent curve here mixes the notes into
        // sum and difference tones (100, 200, 500, 700 Hz): the growl heard on chords with
        // the filter low, where no bright harmonics cover it.
        const int n = 1 << 16, warm = 24000;
        auto measure = [&] (bool ensembleOn, bool tapeOn)
        {
            Ensemble ens; ens.prepare ((float) kSampleRate);
            EnsembleParams ep; ep.mix = 0.7f; ens.setParameters (ep, true);
            TapeSaturation tape; tape.prepare ((float) kSampleRate); tape.setDrive (2.5f, true);
            std::vector<float> L ((size_t) (n + warm)), R ((size_t) (n + warm));
            for (size_t i = 0; i < L.size(); ++i)
                L[i] = R[i] = 0.35f * (float) (std::sin (kTwoPi * 300.0 * (double) i / kSampleRate) + std::sin (kTwoPi * 400.0 * (double) i / kSampleRate));
            for (int pos = 0; pos < (int) L.size(); pos += kControlBlock)
            {
                const int m = std::min (kControlBlock, (int) L.size() - pos);
                if (ensembleOn) ens.process (L.data() + pos, R.data() + pos, m);
                if (tapeOn) tape.process (L.data() + pos, R.data() + pos, m);
            }
            auto band = [&] (double centre)   // Hann-windowed power within +/-25 Hz
            {
                double sum = 0;
                for (double f = centre - 25; f <= centre + 25; f += 1.0)
                {
                    double re = 0, im = 0;
                    for (int i = 0; i < n; ++i)
                    {
                        const double w = 0.5 - 0.5 * std::cos (kTwoPi * i / (n - 1)), ph = kTwoPi * f * i / kSampleRate;
                        re += L[(size_t) (warm + i)] * w * std::cos (ph); im += L[(size_t) (warm + i)] * w * std::sin (ph);
                    }
                    sum += re * re + im * im;
                }
                return sum;
            };
            const double tones = band (300) + band (400), products = band (100) + band (200) + band (500) + band (700);
            return 10 * std::log10 (products / tones);
        };
        const double ensImd = measure (true, false), tapeImd = measure (false, true), bothImd = measure (true, true);
        std::printf ("  intermodulation: ensemble %.1f dB, tape (2.5 dB drive) %.1f dB, both %.1f dB\n", ensImd, tapeImd, bothImd);
        check (ensImd < -50.0 && tapeImd < -50.0 && bothImd < -45.0,
               "a loud chord stays clean through the ensemble and the tape stage (0.3.1: about -30 dB)");
    }

    //==========================================================================
    if (section ("18", "Envelope bends: a bend changes the shape of a segment, never its time"))
    {
        const float A = 0.2f, D = 0.3f, S = 0.5f, Rl = 0.4f;
        for (float c : { -1.0f, -0.5f, 0.0f, 0.5f, 1.0f })
        {
            AdsrEnvelope env;
            env.prepare ((float) kSampleRate);
            env.setParameters (A, D, S, Rl, c, c, c);
            env.noteOn();
            const int offAt = (int) kSampleRate;                       // the key goes up after 1 s
            double attackEnd = -1, decayEnd = -1, releaseEnd = -1, worst = 0.0;
            float halfAttack = 0, quarterRelease = 0, prev = 0;
            bool oneWay = true;
            for (int i = 0; i < (int) (2.0 * kSampleRate); ++i)
            {
                if (i == offAt) env.noteOff();
                const auto before = env.getStage();
                const float v = env.process();
                const double t = (double) (i + 1) / kSampleRate;
                if (attackEnd < 0 && env.getStage() == AdsrEnvelope::Stage::decay)   attackEnd = t;
                if (decayEnd < 0 && env.getStage() == AdsrEnvelope::Stage::sustain)  decayEnd = t;
                if (releaseEnd < 0 && i >= offAt && ! env.isActive())                releaseEnd = t - 1.0;
                if (i == (int) (0.5 * A * kSampleRate))                              halfAttack = v;
                if (i == offAt + (int) (0.25 * Rl * kSampleRate))                    quarterRelease = v / S;
                if (before == AdsrEnvelope::Stage::attack && v < prev - 1.0e-6f)     oneWay = false;
                if ((before == AdsrEnvelope::Stage::decay || before == AdsrEnvelope::Stage::release) && v > prev + 1.0e-6f) oneWay = false;
                prev = v;

                // The window draws attackShape() / fallShape(): the engine must play the same curve.
                float drawn = v;
                if (t <= A)                              drawn = AdsrEnvelope::attackShape ((float) (t / A), c);
                else if (t <= A + D)                     drawn = S + (1.0f - S) * AdsrEnvelope::fallShape ((float) ((t - A) / D), AdsrEnvelope::kDecaySharpness, c);
                else if (t > 1.0 && t <= 1.0 + Rl)       drawn = S * AdsrEnvelope::fallShape ((float) ((t - 1.0) / Rl), AdsrEnvelope::kReleaseSharpness, c);
                worst = std::max (worst, (double) std::abs (drawn - v));
            }
            std::printf ("  bend %+.1f: attack %.1f ms, decay %.1f ms, release over after %.1f ms; half-way up %.2f, a quarter into the release %.2f; off the drawn curve by %.4f at most\n",
                         (double) c, attackEnd * 1000, (decayEnd - attackEnd) * 1000, releaseEnd * 1000, (double) halfAttack, (double) quarterRelease, worst);
            const std::string tag = "bend " + std::to_string ((int) std::lround (c * 100)) + " %: ";
            check (std::abs (attackEnd - A) < 0.003 && std::abs (decayEnd - attackEnd - D) < 0.006,
                   tag + "attack and decay take their set time (200 ms, 300 ms)");
            // A release bent early is under -100 dB (and switched off) before its time is up; it is never late.
            check (releaseEnd > 0 && releaseEnd <= Rl + 0.004 && (c > 0.0f || releaseEnd > Rl * 0.97),
                   tag + "release is over on time (400 ms)");
            check (oneWay && worst < 0.01, tag + "moves one way only and follows the curve the window draws");
            if (c == 1.0f)  check (halfAttack > 0.9f && quarterRelease < 0.08f, "bend +100 %: moves early (snappy attack, plucked release)");
            if (c == 0.0f)  check (halfAttack > 0.6f && halfAttack < 0.75f && quarterRelease > 0.12f && quarterRelease < 0.25f, "no bend: the analog shape of 0.3.9");
            if (c == -1.0f) check (halfAttack < 0.15f && quarterRelease > 0.9f, "bend -100 %: waits, then moves late (a swell, a level that holds and drops)");
        }

        // Long segments at a high sample rate: a step of the level is smaller there than a
        // float can hold, so an envelope that steps its level stands still. Every segment
        // must still end on time (8 s each, 192 kHz, every bend).
        {
            bool onTime = true;
            double worstMs = 0.0;
            for (float c : { -1.0f, -0.3f, 0.0f, 0.3f, 1.0f })
            {
                const double sr = 192000.0;
                AdsrEnvelope env;
                env.prepare ((float) sr);
                env.setParameters (8.0f, 8.0f, 0.6f, 8.0f, c, c, c);
                env.noteOn();
                double attackEnd = -1, decayEnd = -1, releaseEnd = -1;
                const int offAt = (int) (17.0 * sr);
                for (int i = 0; i < (int) (26.0 * sr); ++i)
                {
                    if (i == offAt) env.noteOff();
                    env.process();
                    const double t = (double) (i + 1) / sr;
                    if (attackEnd < 0 && env.getStage() == AdsrEnvelope::Stage::decay)  attackEnd = t;
                    if (decayEnd < 0 && env.getStage() == AdsrEnvelope::Stage::sustain) decayEnd = t;
                    if (releaseEnd < 0 && i >= offAt && ! env.isActive())               releaseEnd = t - 17.0;
                }
                const bool ok = std::abs (attackEnd - 8.0) < 0.02 && std::abs (decayEnd - 16.0) < 0.02 && releaseEnd > 0 && releaseEnd < 8.02 && (c > 0.0f || releaseEnd > 7.7);
                if (! ok) std::printf ("  !! bend %+.1f: attack ends at %.3f s, decay at %.3f s, release after %.3f s\n", (double) c, attackEnd, decayEnd, releaseEnd);
                onTime = onTime && ok;
                worstMs = std::max ({ worstMs, std::abs (attackEnd - 8.0) * 1000, std::abs (decayEnd - 16.0) * 1000 });
            }
            check (onTime, "8-second segments at 192 kHz end on time with every bend (attack and decay within " + std::to_string (worstMs) + " ms): no note can hang");
        }

        // The bend reaches the sound: the same 600 ms attack, bent early and late.
        auto early = [&] (float curve)
        {
            auto p = measurementPreset();
            p.engineA.ampAttack = 0.6f; p.engineA.ampCurveA = curve; p.engineA.cutoffHz = 2000.0f;
            const auto eHeld = std::make_unique<VaskikasEngine>();
            VaskikasEngine& e = *eHeld;
            e.prepare (kSampleRate);
            e.setParameters (p, true);
            e.noteOn (1, 57, 0.9f);
            std::vector<float> L, R;
            render (e, 1.2, L, R);
            return 20.0 * std::log10 (std::max (1e-9, rms (L, 0.10, 0.20)) / std::max (1e-9, rms (L, 0.9, 1.1)));
        };
        const double snappy = early (1.0f), plain = early (0.0f), swell = early (-1.0f);
        std::printf ("  a note 100-200 ms into a 600 ms attack, against its full level: bend +100 %% %.1f dB, none %.1f dB, -100 %% %.1f dB\n", snappy, plain, swell);
        check (snappy > -3.0 && plain < snappy - 3.0 && swell < plain - 10.0, "the amp envelope's bend is heard in the note");
    }

    //==========================================================================
    if (section ("19", "What every instance does all the time, and the engine as the plugin runs it"))
    {
        auto sameBits = [] (const std::vector<float>& a, const std::vector<float>& b)
        {
            long different = a.size() == b.size() ? 0 : 1;
            for (size_t i = 0; i < std::min (a.size(), b.size()); ++i) if (std::memcmp (&a[i], &b[i], sizeof (float)) != 0) ++different;
            return different;
        };

        // ---- The limiter keeps the least gain of its look-ahead from sample to sample. The plain way reads the whole
        //      window through for every sample (as it did up to 0.8.0): both must give the same samples, bit for bit.
        {
            struct Plain
            {
                std::vector<float> delayL, delayR, history;
                size_t pos = 0;
                float  gain = 1.0f, attack = 0.0f, release = 0.0f;
                void prepare (float sr)
                {
                    const int ahead = std::max (1, (int) std::lround (0.0015f * sr));
                    delayL.assign ((size_t) ahead + 1, 0.0f); delayR = delayL; history.assign ((size_t) ahead + 1, 1.0f);
                    attack = std::exp (-4.6f / (float) ahead); release = std::exp (-1.0f / (0.150f * sr));
                    pos = 0; gain = 1.0f;
                }
                void process (float* l, float* r, int n, float ceilingDb)
                {
                    const float  ceiling = dbToGain (ceilingDb);
                    const size_t len = delayL.size();
                    for (int i = 0; i < n; ++i)
                    {
                        const float peak = std::max (std::abs (l[i]), std::abs (r[i])), required = peak > ceiling ? ceiling / peak : 1.0f;
                        history[pos] = required; delayL[pos] = l[i]; delayR[pos] = r[i];
                        float target = 1.0f;
                        for (float h : history) target = std::min (target, h);
                        const float coef = target < gain ? attack : release;
                        gain = target + coef * (gain - target);
                        const size_t read = (pos + 1) % len;
                        l[i] = clampf (delayL[read] * gain, -ceiling, ceiling);
                        r[i] = clampf (delayR[read] * gain, -ceiling, ceiling);
                        pos = read;
                    }
                }
            };
            constexpr int kKinds = 8;
            const long total = (long) (6.0 * kSampleRate);
            long different = 0;
            double plainSeconds = 1.0e9, nowSeconds = 1.0e9;
            Random dice (33);
            for (const float sr : { 48000.0f, 44100.0f, 96000.0f })
                for (int kind = 0; kind < kKinds; ++kind)
                {
                    std::vector<float> l ((size_t) total), r ((size_t) total);
                    float phase = 0.0f;
                    for (long i = 0; i < total; ++i)
                    {
                        const double t = (double) i / (double) sr;
                        float level = 0.0f;
                        switch (kind)
                        {
                            case 0:  level = 0.3f; break;                                                // never over the ceiling
                            case 1:  level = 3.0f; break;                                                // always
                            case 2:  level = std::fmod (t, 1.0) < 0.5 ? 4.0f : 0.0f; break;                // bursts and silence
                            case 3:  level = 2.0f * (float) std::exp (-3.0 * std::fmod (t, 2.0)); break;  // falls through it
                            case 4:  level = 0.05f + 2.0f * (float) (std::fmod (t, 3.0) / 3.0); break;      // rises through it
                            case 5:  level = i % 97 == 0 ? 30.0f : 0.2f; break;                           // lone spikes
                            case 6:  level = 1.0f + 0.5f * dice.nextBipolar(); break;                     // around it
                            default: level = std::fmod (t, 2.0) < 1.0 ? 1.5f : 0.0f; break;
                        }
                        phase += 220.0f / sr; phase -= std::floor (phase);
                        l[(size_t) i] = level * (kind == 6 ? dice.nextBipolar() : std::sin (kTwoPi * phase));
                        r[(size_t) i] = level * (kind == 5 ? dice.nextBipolar() : std::sin (kTwoPi * phase * 1.5f + 0.3f));
                    }
                    if (kind == 7)      // (and what is no number at all, too large, too small, or nothing with a sign)
                    {
                        l[1000] = std::numeric_limits<float>::quiet_NaN(); r[2000] = std::numeric_limits<float>::infinity(); l[3000] = -std::numeric_limits<float>::infinity();
                        r[4000] = std::numeric_limits<float>::quiet_NaN(); l[5000] = 1.0e30f; r[6000] = 1.0e-30f; l[7000] = -0.0f;
                    }
                    const float ceilings[3] = { -0.1f, -6.0f, -0.5f };
                    for (int go = 0; go < 2; ++go)
                    {
                        SoftLimiter now;  now.prepare (sr);
                        Plain plain;      plain.prepare (sr);
                        auto a = l, b = r, c = l, d = r;
                        const auto t0 = std::chrono::steady_clock::now();
                        for (long at = 0; at + kControlBlock <= total; at += kControlBlock) plain.process (a.data() + at, b.data() + at, kControlBlock, ceilings[(at / 48000 / 2) % 3]);
                        const auto t1 = std::chrono::steady_clock::now();
                        for (long at = 0; at + kControlBlock <= total; at += kControlBlock) now.process (c.data() + at, d.data() + at, kControlBlock, ceilings[(at / 48000 / 2) % 3]);
                        const auto t2 = std::chrono::steady_clock::now();
                        if (go == 0)
                        {
                            different += sameBits (a, c) + sameBits (b, d);
                            // (and after a reset in the middle of its work)
                            now.reset(); plain.prepare (sr);
                            auto e = l, f = r, g = l, h = r;
                            plain.process (e.data(), f.data(), 4000, -0.1f); now.process (g.data(), h.data(), 4000, -0.1f);
                            different += sameBits (e, g) + sameBits (f, h);
                        }
                        if (sr == 48000.0f && kind < 2) { plainSeconds = std::min (plainSeconds, std::chrono::duration<double> (t1 - t0).count()); nowSeconds = std::min (nowSeconds, std::chrono::duration<double> (t2 - t1).count()); }
                    }
                }
            std::printf ("  the limiter: %ld samples different from the plain way; 6 s cost %.2f ms the plain way and %.2f ms now\n", different, 1000.0 * plainSeconds, 1000.0 * nowSeconds);
            check (different == 0, "The limiter: the same samples as reading its whole look-ahead through for every sample (never, always and now and then over the ceiling, spikes, no numbers; three sample rates; after a reset)");
            check (nowSeconds < 0.5 * plainSeconds, "The limiter: less than half the work of the plain way");
        }

        // ---- The grains: the layer reads only as far as its last grain that is under way. None may ever be beyond that.
        {
            GranularLayer layer;
            layer.prepare ((float) kSampleRate, 0x51u);
            GranularParams gp;
            Random dice (35);
            bool reads = true;
            int  most = 0, runsDry = 0, comesBack = 0;
            float phase = 0.0f;
            double heard = 0.0;
            const int blocks = (int) (40.0 * kSampleRate / kControlBlock);
            for (int block = 0; block < blocks; ++block)
            {
                const double t = block * kControlBlock / kSampleRate;
                // settings on the move: short and long grains, few and so many that the pool is full; every eight seconds two without new grains
                if (block % 300 == 0) { gp.grainSeconds = 0.02f + 0.5f * dice.nextUnipolar(); gp.overlap = 1.0f + 40.0f * dice.nextUnipolar(); gp.pitchSemis = -12.0f + 24.0f * dice.nextUnipolar(); gp.positionSeconds = 0.1f + dice.nextUnipolar(); }
                const bool spawns = std::fmod (t, 8.0) < 6.0;
                if (t > 20.0 && t < 20.01) layer.reset();                                          // (in the middle of its work)
                float l[kControlBlock], r[kControlBlock], outL[kControlBlock] = {}, outR[kControlBlock] = {};
                for (int j = 0; j < kControlBlock; ++j) { phase += 330.0f / (float) kSampleRate; phase -= std::floor (phase); l[j] = r[j] = 0.4f * std::sin (kTwoPi * phase); }
                layer.setParameters (gp);
                layer.process (l, r, outL, outR, kControlBlock, spawns);
                reads = reads && layer.readsEveryGrain();
                const int underWay = layer.grainsUnderWay();
                most = std::max (most, underWay);
                if (! spawns && underWay == 0) ++runsDry;
                if (spawns && underWay > 0 && std::fmod (t, 8.0) < 0.5) ++comesBack;
                for (int j = 0; j < kControlBlock; ++j) heard += (double) outL[j] * outL[j] + (double) outR[j] * outR[j];
            }
            std::printf ("  the grains: at most %d of %d under way; %d blocks with none, %d blocks in which they came back\n", most, GranularLayer::kMaxGrains, runsDry, comesBack);

            // The table a grain fades in and out by: whatever its length, it reads no place beyond the table's end.
            // (At its last sample a grain can come out at the very end of the table through rounding, and reads the
            // place after that as well: so the table has two places behind its end, and some lengths do get there.)
            int furthest = 0;
            long atTheEnd = 0;
            for (int n = 64; n <= 400000; ++n)
            {
                const float whole = (float) n;
                float below = whole, above = whole;
                for (int step = 0; step < 3; ++step)
                {
                    for (const float len : { below, above, whole + 0.25f * (float) (step + 1) })
                    {
                        const int place = GranularLayer::lastTablePlace (len);
                        furthest = std::max (furthest, place);
                        if (place == GranularLayer::kWindowSize + 1) ++atTheEnd;
                    }
                    below = std::nextafter (below, 0.0f);
                    above = std::nextafter (above, 1.0e9f);
                }
            }
            std::printf ("  the fade table of the grains: the furthest place read is %d of %d, and %ld of the lengths tried read that far\n", furthest, GranularLayer::kTablePlaces, atTheEnd);
            check (furthest == GranularLayer::kWindowSize + 1 && furthest < GranularLayer::kTablePlaces && atTheEnd > 0, "The grains: no length of a grain reads beyond the end of the table it fades by");
            check (reads && most == GranularLayer::kMaxGrains && runsDry > 100 && comesBack > 100 && heard > 1.0, "The grains: none is ever under way beyond the place the layer reads to, with a full pool, none at all, a reset, and when they come back");
        }

        // ---- The engine as the plugin runs it: denormal numbers off (Tests/DenormalsOff.h). Every other test plays it
        //      with them on. What there is to hear must be the same, sample for sample, and nothing may go wrong when
        //      a tail has died away to exactly nothing.
        if (vaskikas::DenormalsOff::works)
        {
            struct Take { std::vector<float> l, r; int restarts = 0; };
            auto play = [] (const EngineParameters& patch, bool asThePlugin, double tail)
            {
                std::unique_ptr<vaskikas::DenormalsOff> off;
                if (asThePlugin) off = std::make_unique<vaskikas::DenormalsOff>();
                auto e = std::make_unique<VaskikasEngine>();
                e->prepare (kSampleRate);
                e->setParameters (patch, true);
                Take take;
                const int chord[] = { 48, 55, 60, 64, 72 };
                for (int k = 0; k < 5; ++k) e->noteOn ((NoteKey) (k + 1), chord[k], 0.5f + 0.1f * (float) k);
                render (*e, 1.5, take.l, take.r);
                for (int k = 0; k < 5; ++k) e->noteOff ((NoteKey) (k + 1));
                render (*e, tail, take.l, take.r);
                for (int k = 0; k < 3; ++k) e->noteOn ((NoteKey) (k + 11), chord[k] + 2, 0.7f);      // (and out of that silence)
                render (*e, 1.0, take.l, take.r);
                for (int k = 0; k < 3; ++k) e->noteOff ((NoteKey) (k + 11));
                render (*e, 2.0, take.l, take.r);
                take.restarts = e->getRecoveryCount();
                return take;
            };
            auto dry = measurementPreset();
            dry.engineA.ampRelease = 0.05f;
            struct Case { const char* name; EngineParameters patch; double tail; };
            const std::vector<Case> cases = { { "a dry synth", dry, 4.0 }, { "Solina Strings 77", loadPreset ("Solina Strings 77"), 8.0 }, { "Pizzicato Machine", loadPreset ("Pizzicato Machine"), 6.0 },
                                              { "Frozen Cathedral", loadPreset ("Frozen Cathedral"), 6.0 }, { "TEST FX Chain", loadPreset ("TEST FX Chain"), 6.0 } };
            bool same = true, whole = true;
            long small = 0, silentAtTheEnd = 0;
            for (const auto& c : cases)
            {
                const Take tests = play (c.patch, false, c.tail), plugin = play (c.patch, true, c.tail);
                long loud = 0, tiny = 0, noNumber = 0;
                for (const auto* pair : { &tests.l, &tests.r })
                {
                    const auto& a = *pair; const auto& b = pair == &tests.l ? plugin.l : plugin.r;
                    for (size_t i = 0; i < a.size(); ++i)
                    {
                        if (! std::isfinite (b[i])) ++noNumber;
                        if (std::memcmp (&a[i], &b[i], sizeof (float)) == 0) continue;
                        (std::abs (a[i]) > 1.0e-30f || std::abs (b[i]) > 1.0e-30f ? loud : tiny) += 1;
                    }
                }
                // (the last tenth of a second of the first tail)
                const size_t endOfTail = (size_t) ((1.5 + c.tail) * kSampleRate);
                bool silent = true;
                for (size_t i = endOfTail - 4800; i < endOfTail; ++i) silent = silent && plugin.l[i] == 0.0f && plugin.r[i] == 0.0f;
                std::printf ("  %-22s %ld samples differ where there is something to hear, %ld where there is not; restarts %d and %d; %s at the end of its tail\n",
                             c.name, loud, tiny, tests.restarts, plugin.restarts, silent ? "exactly silent" : "not yet nothing");
                same  = same && loud == 0;
                whole = whole && noNumber == 0 && tests.restarts == 0 && plugin.restarts == 0;
                small += tiny;
                silentAtTheEnd += silent ? 1 : 0;
            }
            check (same, "As the plugin runs it: the same samples as in every other test, wherever there is something to hear (five sounds, their tails, and notes out of the silence)");
            check (whole, "As the plugin runs it: no restart, and never a sample that is no number");
            check (small > 0 && silentAtTheEnd >= 2, "As the plugin runs it: a tail dies away to exactly nothing, where the tests go on counting with numbers too small to hear");

            // What an instance costs when nothing is played, and with eight keys held: the least of several goes, in turn.
            {
                const vaskikas::DenormalsOff asThePlugin;
                const auto patch = loadPreset ("Solina Strings 77");
                const auto loads = costs ({ patch, patch }, 3.0, [n = 0] (VaskikasEngine& e, int block) mutable { if (block == 0) { if (n++ % 2 == 1) eightKeys (e, 0); } },
                                          [] (const std::vector<double>& least) { return least[0] < 3.0; });
                std::printf ("  Solina Strings 77 as the plugin runs it: silent %.2f %%, eight keys held %.2f %% of one core\n", loads[0], loads[1]);
                check (loads[0] < 5.0, "A silent instance costs under 5 % of one core on this machine");
                check (loads[0] < loads[1], "A silent instance costs less than one that plays");
            }
        }
        else std::printf ("  (this computer cannot switch denormal numbers off: the engine is not played as the plugin runs it)\n");
    }

    // Cutoff and Type for everybody: players and organ have no filter of their own, and get one when Cutoff leaves the place
    // where the preset has it, or when Type is not a low-pass (ToneFilter.h)
    if (section ("20", "Cutoff and the filter types, for players, organ and synth"))
    {
        struct Take { std::vector<float> l, r; int restarts = 0; };
        // One chord, and halfway through it something may happen. (The filter of the synth stands at home, 3500 Hz, unless something is said.)
        const auto play = [&] (EngineParameters p, const std::function<void (EngineParameters&)>& set = {}, const std::function<void (EngineParameters&)>& halfway = {})
        {
            Take t; auto e = std::make_unique<VaskikasEngine>(); e->prepare (kSampleRate);
            p.engineA.driftAmount = 0.0f; p.engineA.filterEnvOctaves = 0.0f; p.engineA.cutoffHomeHz = p.engineA.cutoffHz = 3500.0f;
            if (set) set (p);
            e->setParameters (p, true);
            const int n = 1600;                                                    // (a thirtieth of a second)
            t.l.assign ((size_t) n * 72, 0.0f); t.r = t.l;
            for (int i = 0; i < 72; ++i)
            {
                if (i == 1)  for (int k : { 55, 62, 67 }) e->noteOn ((NoteKey) k, k, 0.8f);
                if (i == 36 && halfway) { halfway (p); e->setParameters (p); }
                if (i == 60) for (int k : { 55, 62, 67 }) e->noteOff ((NoteKey) k);
                e->render (t.l.data() + i * n, t.r.data() + i * n, n);
            }
            t.restarts = e->getRecoveryCount();
            return t;
        };
        // What there is between two frequencies while the chord is held, and all there is, in dB.
        const auto band = [] (const Take& t, double lo, double hi)
        {
            const int n = 4096; double sum = 0.0;
            for (int bin = (int) (lo * n / kSampleRate); bin <= (int) (hi * n / kSampleRate); ++bin)
            {
                const double turn = 2.0 * std::cos (kTwoPi * bin / n);
                for (size_t from = 24 * 1600; from + (size_t) n < 58 * 1600; from += (size_t) n)
                {
                    double y1 = 0.0, y2 = 0.0;
                    for (int i = 0; i < n; ++i) { const double w = 0.5 - 0.5 * std::cos (kTwoPi * i / n), y = w * (t.l[from + (size_t) i] + t.r[from + (size_t) i]) + turn * y1 - y2; y2 = y1; y1 = y; }
                    sum += y1 * y1 + y2 * y2 - turn * y1 * y2;
                }
            }
            return 10.0 * std::log10 (sum + 1e-14);
        };
        const auto treble = [&] (const Take& t) { return band (t, 1800.0, 3500.0); };
        const auto all = [] (const Take& t) { return 20.0 * std::log10 (rms (t.l, 0.8, 1.9) + 1e-9); };
        const auto step = [] (const Take& t) { float most = 0.0f; for (size_t i = 1; i < t.l.size(); ++i) most = std::max ({ most, std::abs (t.l[i] - t.l[i - 1]), std::abs (t.r[i] - t.r[i - 1]) }); return most; };
        const auto same = [] (const Take& a, const Take& b) { return a.l == b.l && a.r == b.r; };
        const auto well = [] (const Take& t) { for (size_t i = 0; i < t.l.size(); ++i) if (! std::isfinite (t.l[i]) || ! std::isfinite (t.r[i]) || std::abs (t.l[i]) > 1.0f) return false; return t.restarts == 0; };
        const auto at = [] (float hz, int type = 0) { return [hz, type] (EngineParameters& p) { p.engineA.cutoffHz = hz; p.engineA.filterType = type; }; };

        EngineParameters machine; machine.fx = {}; machine.layers.xyX = 0.0f; machine.ensemble.mix = 0.0f;
        const std::pair<std::string, EngineParameters> who[] = { { "a trumpet", windsOnly (idTrumpet) }, { "an alto flute", windsOnly (idAltoFlute) }, { "the brass", windsOnly (kWindFirstGroup) }, { "the organ", windsOnly (kWindOrgan) }, { "the synth", machine } };
        for (const auto& [name, p] : who)
        {
            const bool synth = name == "the synth";
            const auto home = play (p);
            if (! synth)
            {
                // a) at home nothing goes through a filter, whatever number stands on the knob and on the others of its section
                const auto elsewhere = play (p, [] (EngineParameters& q) { q.engineA.cutoffHz = q.engineA.cutoffHomeHz = 900.0f; q.engineA.resonance = 0.9f; q.engineA.keyTrack = 1.0f; q.engineA.filterEnvOctaves = 4.0f; });
                const auto silent = play (p, at (3500.0f, (int) FilterType::lowpass12));
                check (same (home, elsewhere) && same (home, silent), "Filter: " + name + " with Cutoff where the preset has it: not a sample goes through a filter");
                // b) darker and brighter, heard at both ends, and the envelope closes it
                const auto down = play (p, at (900.0f)), least = play (p, at (40.0f)), up = play (p, at (18000.0f));
                const auto fallen = play (p, [] (EngineParameters& q) { q.engineA.cutoffHz = 900.0f; q.engineA.filterEnvOctaves = 3.0f; q.engineA.filtAttack = 0.001f; q.engineA.filtDecay = 0.05f; q.engineA.filtSustain = 0.0f; });
                const double top = treble (home), loud = all (home);
                std::printf ("  %-14s from 1.8 to 3.5 kHz: %.1f dB at home, %+.1f two octaves down, %+.1f at 40 Hz, %+.1f at 18 kHz, %+.1f with an envelope that has fallen; all of it %+.1f dB at 40 Hz, %+.1f at 18 kHz\n", name.c_str(), top,
                             treble (down) - top, treble (least) - top, treble (up) - top, treble (fallen) - top, all (least) - loud, all (up) - loud);
                check (treble (down) < top - 6.0 && treble (least) < treble (down) - 3.0 && treble (up) > top + 2.0, "Filter: Cutoff makes " + name + " darker and brighter");
                check (treble (fallen) < treble (down) - 2.0, "Filter: and the filter envelope is heard on " + name);
                check (all (least) > loud - 15.0 && all (up) < loud + 5.0 && well (least) && well (up), "Filter: at both ends of Cutoff " + name + " is neither gone nor far too loud");
            }
            // c) every Type does what it says
            const auto steep = play (p, at (800.0f, 0)), gentle = play (p, at (800.0f, 1)), middle = play (p, at (1000.0f, 2)), high = play (p, at (1500.0f, 3)), notch = play (p, at (400.0f, 4));
            const auto tilt = [&] (const Take& t) { return treble (t) - band (t, 100.0, 420.0); };
            std::printf ("  %-14s treble against bass: home %.1f dB, 24 dB %.1f, 12 dB %.1f, band-pass %.1f, high-pass %.1f, notch %.1f\n", name.c_str(), tilt (home), tilt (steep), tilt (gentle), tilt (middle), tilt (high), tilt (notch));
            check (well (steep) && well (gentle) && well (middle) && well (high) && well (notch), "Filter types: " + name + " stays whole with each of them");
            check (tilt (steep) < tilt (home) - 3.0 && tilt (gentle) > tilt (steep) + 1.0, "Filter types: the low-passes darken " + name + ", the gentle one less");
            check (tilt (high) > tilt (home) + 6.0 && tilt (middle) > tilt (home) + 1.0 && ! same (notch, home), "Filter types: high-pass, band-pass and notch work on " + name);
            // d) turned, or chosen, while a chord sounds: no click
            bool quiet = true;
            const float before[2] = { step (home), step (play (p, at (3500.0f, 3))) };
            for (int type = 0; type < (int) FilterType::count; ++type)
            {
                const float after = step (play (p, at (1000.0f, type)));
                for (int from = 0; from < 2; ++from)
                {
                    const auto turned = play (p, at (3500.0f, from * 3), at (1000.0f, type));
                    const float most = std::max (before[from], after);
                    if (step (turned) > 1.6f * most || ! well (turned)) { quiet = false; std::printf ("  %s, from type %d to %d: a step of %.4f, else %.4f\n", name.c_str(), from * 3, type, step (turned), most); }
                }
            }
            check (quiet, "Filter types: Cutoff and Type can be turned while " + name + " sounds, without a click");
        }
        // e) beside the synth players stay in the sound when Cutoff closes (the synth silent here, to hear them alone)
        for (const auto& [name, mute] : { std::pair<std::string, int> { "a trumpet", 0 }, { "a muted trumpet", (int) WindMute::harmon } })
        {
            const auto lost = [&, mute = mute] (float pad)
            {
                auto p = windsOnly (idTrumpet); p.layers.xyY = pad; p.winds.mute = mute; p.engineA.sawLevel = p.engineA.subLevel = 0.0f;
                return all (play (p)) - all (play (p, at (40.0f)));
            };
            const double beside = lost (0.5f), alone = lost (1.0f);
            std::printf ("  %s with Cutoff at 40 Hz: %.1f dB softer beside the synth, %.1f alone\n", name.c_str(), beside, alone);
            check (beside < 9.0 && beside < alone - 2.0, "Filter: " + name + " is not lost under the synth");
        }
    }

    // 21) Cinematic hits: what makes a hit of one key (Hits.h)
    if (section ("21", "Cinematic hits: a chord on a key, one shot and the tail"))
    {
        const auto& bank = factoryBank();
        constexpr size_t kBefore = 355, kHits = 46;
        struct Struck { std::vector<float> l, r; int voices = 0, most = 0, restarts = 0, players = 0; };          // players: who blew at most since the last key went down
        struct Event { double at; int what; int key; float value; };          // what: 0 up, 1 down, 2 bend
        const auto valuesFor = [&] (const std::string& name) { for (const auto& b : bank) if (b.name == name) return std::make_pair (presets::valuesOf (b.text), presets::fxOrderOf (b.text)); return decltype (std::make_pair (presets::valuesOf (bank[0].text), presets::fxOrderOf (bank[0].text))) {}; };
        const auto strike = [&] (const std::string& name, std::map<std::string, float> sets, const std::vector<Event>& events, double seconds, int block = 480)
        {
            auto [v, order] = valuesFor (name);
            for (const auto& [id, to] : sets) v[id] = to;
            auto e = std::make_unique<VaskikasEngine>();
            e->prepare (kSampleRate); e->setParameters (presets::parametersFromValues (v, order), true);
            Struck t; const int total = (int) (seconds * kSampleRate);
            t.l.assign ((size_t) total, 0.0f); t.r = t.l;
            size_t next = 0;
            for (int pos = 0; pos < total;)
            {
                while (next < events.size() && events[next].at * kSampleRate <= pos + 0.5)
                {
                    const auto& x = events[next++];
                    if (x.what == 1) { e->noteOn ((NoteKey) x.key, x.key, x.value); t.players = 0; } else if (x.what == 0) e->noteOff ((NoteKey) x.key); else e->setNotePitchBend ((NoteKey) x.key, x.value);
                }
                int n = std::min (block, total - pos);
                if (next < events.size()) n = std::max (1, std::min (n, (int) std::lround (events[next].at * kSampleRate) - pos));
                e->render (t.l.data() + pos, t.r.data() + pos, n);
                t.most = std::max (t.most, e->getNumActiveVoices()); t.players = std::max (t.players, e->countPlayers());
                pos += n;
            }
            t.voices = e->getNumActiveVoices(); t.restarts = e->getRecoveryCount();
            return t;
        };
        const auto db = [] (const Struck& t, double from, double to)
        {
            double sum = 0.0; size_t a = (size_t) (from * kSampleRate), b = std::min (t.l.size(), (size_t) (to * kSampleRate));
            for (size_t i = a; i < b; ++i) sum += 0.5 * ((double) t.l[i] * t.l[i] + (double) t.r[i] * t.r[i]);
            return 10.0 * std::log10 (sum / (double) (b - a) + 1e-18);
        };
        const auto apart = [&] (const Struck& a, const Struck& b, double to)                // how far the difference lies under the sound, in dB
        {
            double sum = 0.0, all = 0.0;
            for (size_t i = 0; i < (size_t) (to * kSampleRate); ++i) { const double d = (double) a.l[i] - b.l[i]; sum += d * d; all += (double) a.l[i] * a.l[i]; }
            return 10.0 * std::log10 (sum / (all + 1e-18) + 1e-18);
        };
        const auto whole = [] (const Struck& t) { for (size_t i = 0; i < t.l.size(); ++i) if (! std::isfinite (t.l[i]) || ! std::isfinite (t.r[i]) || std::abs (t.l[i]) > 1.0f || std::abs (t.r[i]) > 1.0f) return false; return t.restarts == 0; };
        const auto at = [] (const Struck& t, double from, double seconds, double hz)
        {
            double re = 0.0, im = 0.0; const size_t a = (size_t) (from * kSampleRate), n = (size_t) (seconds * kSampleRate);
            for (size_t i = 0; i < n; ++i)
            {
                const double w = 0.5 - 0.5 * std::cos (kTwoPi * (double) i / (double) n), x = w * (t.l[a + i] + t.r[a + i]), ph = kTwoPi * hz * (double) i / kSampleRate;
                re += x * std::cos (ph); im += x * std::sin (ph);
            }
            return 10.0 * std::log10 ((re * re + im * im) / (double) (n * n) + 1e-18);
        };

        // a) the presets: all there, behind what was there, level, and every one of them comes to its end
        {
            std::vector<size_t> ours;
            bool last = bank.size() >= kBefore + kHits;
            for (size_t i = 0; i < bank.size(); ++i) if (bank[i].category == "Cinematic Hits") { ours.push_back (i); last = last && i >= kBefore; }
            check (last && ours.size() == kHits, "Hits: 46 Cinematic Hits stand behind the 355 presets before them");
            std::atomic<size_t> to { 0 }; std::atomic<int> level { 0 }; std::vector<std::thread> scales;
            for (unsigned i = 0; i < std::max (1u, std::thread::hardware_concurrency()); ++i) scales.emplace_back ([&] { for (size_t j = to++; j < ours.size(); j = to++)
            {
                const auto m = presets::measure (bank[ours[j]]); const bool fine = m.finite && m.peakDb < 2.0 && m.loudDb > -25.5 && m.loudDb < -18.0;      // (the shortest have tall tips and little behind them; the peak is the one before the limiter, which has a rare tall one to hold: leveled to -1 dB in thirty strikes, up to 0.3 in the takes of another machine)
                if (fine) ++level; else std::printf ("  !! %s: loud %.1f dB, peak %.1f dB\n", bank[ours[j]].name.c_str(), m.loudDb, m.peakDb);
            } });
            for (auto& x : scales) x.join();
            check (level == (int) ours.size(), "Hits: one hard key on each of them is in level, and leaves the limiter next to nothing to do");
            std::atomic<size_t> next { 0 }; std::vector<char> ends (ours.size(), 0); std::vector<std::thread> pool;
            for (unsigned i = 0; i < std::max (1u, std::thread::hardware_concurrency()); ++i) pool.emplace_back ([&] { for (size_t j = next++; j < ours.size(); j = next++)
            {
                const auto t = strike (bank[ours[j]].name, {}, { { 0.0, 1, 55, 1.0f }, { 0.4, 0, 55, 0.0f }, { 0.5, 1, 55, 0.2f }, { 0.55, 1, 62, 1.0f }, { 0.6, 0, 55, 0.0f }, { 0.65, 0, 62, 0.0f } }, 12.0);
                ends[j] = whole (t) && t.voices == 0 && db (t, 11.5, 12.0) < -80.0;                 // (a hall and kettledrums may still fade)
                if (! ends[j]) std::printf ("  !! %s: %d notes left, %.1f dB at the end, %d restarts\n", bank[ours[j]].name.c_str(), t.voices, db (t, 11.5, 12.0), t.restarts);
            } });
            for (auto& x : pool) x.join();
            check (std::all_of (ends.begin(), ends.end(), [] (char c) { return c != 0; }), "Hits: each of them comes to its end, struck soft and hard and over itself, and leaves no note behind");
        }
        // b) a chord on a key: so many notes, all of them follow the bend of their key, and all of them go with it
        {
            const std::map<std::string, float> plain { { "fxRvOn", 0.0f }, { "fxDlOn", 0.0f }, { "windHuman", 0.0f }, { "windVibrato", 0.0f }, { "windTuning", 0.0f }, { "windEnds", 0.0f } };
            const int many[] = { 1, 3, 4, 5, 5, 6 };
            bool counted = true;
            for (int c = 0; c < (int) HitChord::count; ++c)
            {
                auto sets = plain; sets["hitChord"] = (float) c;
                const auto t = strike ("Full Brass", sets, { { 0.0, 1, 60, 0.8f }, { 0.5, 0, 60, 0.0f } }, 2.5);
                counted = counted && t.most == many[c] && t.voices == 0 && whole (t);
            }
            check (counted, "Chord on a Key: it strikes as many notes as the chord has, and they all go when the key does");
            auto sets = plain; sets["hitChord"] = (float) HitChord::fifth;
            const auto still = strike ("Full Brass", sets, { { 0.0, 1, 60, 0.8f } }, 1.5), bent = strike ("Full Brass", sets, { { 0.0, 1, 60, 0.8f }, { 0.1, 2, 60, 3.0f } }, 1.5);
            bool follows = true;
            for (int semis : { -12, 0, 7, 12 })
            {
                const double hz = 440.0 * std::exp2 ((60 + semis - 69) / 12.0), up = hz * std::exp2 (3.0 / 12.0);
                const auto near = [&] (const Struck& t, double f) { double m = -200.0; for (double x = 0.985; x < 1.015; x += 0.0025) m = std::max (m, at (t, 0.6, 0.8, f * x)); return m; };
                const double before = near (still, hz) - near (still, up), after = near (bent, up) - near (bent, hz);
                std::printf ("  the note at %+d: %.1f dB over where it would be bent to, and bent %.1f dB over where it was\n", semis, before, after);
                follows = follows && before > 10.0 && after > 10.0;
            }
            check (follows, "Chord on a Key: the bend of the key moves every note of its chord");
        }
        // c) one shot: the key only strikes
        {
            const std::vector<Event> tapped { { 0.0, 1, 50, 0.9f }, { 0.03, 0, 50, 0.0f } }, held { { 0.0, 1, 50, 0.9f }, { 3.5, 0, 50, 0.0f } };
            bool same = true, over = true;
            for (const char* name : { "Brass Hammer", "Organ Cluster", "Woodwind Hit", "Trombone Growl Hit" })
            {
                const auto a = strike (name, {}, tapped, 7.0), b = strike (name, {}, held, 7.0);
                const double off = apart (a, b, 3.4);
                std::printf ("  %-18s tapped and held: %.0f dB apart; after 4.5 s %.1f dB\n", name, off, db (b, 4.5, 5.0));
                same = same && off < -60.0; over = over && b.voices == 0;
            }
            check (same, "One Shot: a key that is tapped and one that is held play the same hit");
            check (over, "One Shot: it ends by itself, whether the key is up or not");
            const auto brief = strike ("Brass Strike and Hold", {}, { { 0.0, 1, 55, 0.9f }, { 0.4, 0, 55, 0.0f } }, 5.0), longer = strike ("Brass Strike and Hold", {}, { { 0.0, 1, 55, 0.9f }, { 2.5, 0, 55, 0.0f } }, 5.0);
            check (db (longer, 1.8, 2.4) > db (brief, 1.8, 2.4) + 15.0, "One Shot off: a hit lasts for as long as its key");
        }
        // d) the tail: at nothing dry, and longer the further it is turned; it goes silent for good
        {
            double level[3] = {}; int i = 0; bool fine = true;
            for (float tail : { 0.0f, 0.4f, 0.8f })
            {
                const auto t = strike ("Brass Hit in Minor", { { "hitTail", tail }, { "fxRvOn", 0.0f }, { "fxDlOn", 0.0f } }, { { 0.0, 1, 48, 0.9f }, { 0.1, 0, 48, 0.0f } }, 4.0);
                level[i++] = db (t, 1.2, 1.4); fine = fine && whole (t);
            }
            std::printf ("  1.2 s after a short hit: %.1f dB dry, %.1f with Tail at 40 %%, %.1f at 80 %%\n", level[0], level[1], level[2]);
            check (fine && level[0] < -90.0 && level[1] > level[0] + 20.0 && level[2] > level[1] + 8.0, "Tail: none at nothing, and the hall rings longer the further it is turned");
        }
        // e) no two strikes are one take, a hard one is more than a loud soft one, and the short ones land together
        {
            const auto land = [&] (const Struck& t, double from)
            {
                const int step = (int) (0.002 * kSampleRate); double best = 0.0, when = 0.0;
                for (double s = from; s < from + 0.25; s += 0.002) { double sum = 0.0; for (int i = 0; i < step * 5; ++i) { const auto j = (size_t) (s * kSampleRate) + (size_t) i; sum += (double) t.l[j] * t.l[j] + (double) t.r[j] * t.r[j]; } if (sum > best) best = sum; }
                for (double s = from; s < from + 0.25; s += 0.002) { double sum = 0.0; for (int i = 0; i < step * 5; ++i) { const auto j = (size_t) (s * kSampleRate) + (size_t) i; sum += (double) t.l[j] * t.l[j] + (double) t.r[j] * t.r[j]; } if (sum > best * 0.5) { when = s - from; break; } }
                return 1000.0 * when;
            };
            double first = 1e9, lastOne = 0.0; bool differ = true;
            for (const char* name : { "Brass Hit in Octaves", "Brass Hammer", "Tight Brass Jab", "Low Brass Blow", "Trumpet Alarm Hit", "Woodwind Hit", "Low Reed Thud", "Organ Hit in Minor" })
            {
                const auto t = strike (name, { { "hitTail", 0.0f }, { "fxRvOn", 0.0f } }, { { 0.0, 1, 48, 0.9f }, { 0.1, 0, 48, 0.0f }, { 2.0, 1, 48, 0.9f }, { 2.1, 0, 48, 0.0f } }, 3.0);
                double sum = 0.0, all = 0.0; for (size_t i = 0; i < (size_t) (0.4 * kSampleRate); ++i) { const double d = (double) t.l[i] - t.l[i + (size_t) (2.0 * kSampleRate)]; sum += d * d; all += (double) t.l[i] * t.l[i]; }
                differ = differ && sum > 0.02 * all;
                const double ms = land (t, 0.0); first = std::min (first, ms); lastOne = std::max (lastOne, ms);
            }
            std::printf ("  the short hits land %.0f to %.0f ms after the key\n", first, lastOne);
            check (differ, "Hits: no two strikes are the same take");
            check (lastOne - first <= 12.0, "Hits: the short hits land together");
        }
        // f) the full orchestra: every desk is heard and none covers the rest, strings and kettles follow the key's bend, Cutoff reaches them, and a lead arrives when it says
        {
            const std::map<std::string, float> dry { { "hitTail", 0.0f }, { "fxRvOn", 0.0f }, { "fxDlOn", 0.0f }, { "outputGain", -24.0f } };
            const char* desks[] = { "orcWoods", "orcStrings", "orcTimpani", "orcDrum", "orcCymbals" };
            const std::vector<Event> struckOnce { { 0.0, 1, 50, 0.9f }, { 0.1, 0, 50, 0.0f } };
            auto alone = dry; for (auto* d : desks) alone[d] = 0.0f; alone["orcHeld"] = alone["orcHigh"] = 0.0f; alone["orcPlayers"] = 0.7f;          // (each desk beside the brass alone, whatever the preset has of them)
            const auto brass = strike ("Full Orchestra in Minor", alone, struckOnce, 3.0);
            bool heard = true;
            for (auto* d : desks)
            {
                auto sets = alone; sets[d] = 0.7f;
                const double less = apart (strike ("Full Orchestra in Minor", sets, struckOnce, 3.0), brass, 0.5);
                std::printf ("  %-12s %.1f dB beside the brass\n", d, less);
                heard = heard && less > -16.0 && less < 1.0;
            }
            check (heard, "Orchestra: every desk is heard, and none covers the brass");

            auto wide = dry; wide["windHuman"] = 0.0f; wide["orcTop"] = 0.0f; wide["orcHeld"] = wide["orcHigh"] = 0.0f; wide["orcPlayers"] = 0.56f; wide["orcWoods"] = 1.0f; wide["ampDecay"] = 0.26f;      // (what plays high up keeps its treble longer: Cutoff follows the key)
            const auto played = strike ("Full Orchestra in Minor", wide, struckOnce, 1.5); wide["cutoffHome"] = 3500.0f; wide["cutoff"] = 200.0f;
            const auto closed = strike ("Full Orchestra in Minor", wide, struckOnce, 1.5);
            const auto highs = [&] (const Struck& t) { Struck h = t; for (auto* c : { &h.l, &h.r }) for (int turn = 0; turn < 4; ++turn) { float low = 0.0f; for (auto& x : *c) { low += 0.33f * (x - low); x -= low; } } return db (h, 0.0, 0.3); };      // (over 3 kHz)
            std::printf ("  the highs with Cutoff closed: %.1f dB, from %.1f\n", highs (closed), highs (played));
            check (highs (closed) < highs (played) - 15.0, "Orchestra: Cutoff closes over all of it");

            // Weight, Top and Strings left
            {
                const auto low = [&] (const Struck& t) { Struck h = t; for (auto* c : { &h.l, &h.r }) { float a = 0.0f, b = 0.0f; for (auto& x : *c) { a += 0.013f * (x - a); b += 0.013f * (a - b); x = b; } } return db (h, 0.0, 0.4) - db (t, 0.0, 0.4); };      // (the share under 100 Hz)
                auto sets = dry; sets["windHuman"] = 0.0f; sets["orcWeight"] = sets["orcTop"] = sets["orcLeft"] = sets["orcHigh"] = 0.0f; sets["orcDrum"] = sets["orcTimpani"] = 0.0f;
                const auto plain = strike ("Full Orchestra in Minor", sets, struckOnce, 1.5);
                sets["orcWeight"] = 1.0f; const auto heavy = strike ("Full Orchestra in Minor", sets, struckOnce, 1.5); sets["orcWeight"] = 0.0f;
                auto bows = sets; bows["orcCymbals"] = bows["orcWoods"] = 0.0f; bows["xyY"] = 1.0f;
                const auto seated = strike ("Full Orchestra in Minor", bows, struckOnce, 1.5); bows["orcTop"] = 1.0f; const auto high = strike ("Full Orchestra in Minor", bows, struckOnce, 1.5);
                bows["orcTop"] = 0.0f; bows["orcLeft"] = 1.0f; const auto left = strike ("Full Orchestra in Minor", bows, struckOnce, 1.5);
                const auto lean = [] (const Struck& t) { double l = 0.0, r = 0.0; for (size_t i = 0; i < t.l.size(); ++i) { l += (double) t.l[i] * t.l[i]; r += (double) t.r[i] * t.r[i]; } return 10.0 * std::log10 (l / (r + 1e-18)); };
                std::printf ("  Weight: the share under 100 Hz %.1f dB, from %.1f. Top: over 3 kHz %.1f dB, from %.1f. Strings left: left against right %.1f dB, from %.1f\n", low (heavy), low (plain), highs (high), highs (seated), lean (left), lean (seated));
                check (low (heavy) > low (plain) + 1.5 && highs (high) > highs (seated) + 1.5 && lean (left) > lean (seated) + 0.8 && whole (heavy) && whole (high) && whole (left), "Orchestra: Weight fills the lows, Top the highs, and the strings move to the left");
            }

            auto kettle = alone; kettle["orcTimpani"] = 1.0f; kettle["orcStrings"] = 0.0f; kettle["xyY"] = 1.0f; kettle["windChamber"] = 0.0f;
            const double low = 440.0 * std::exp2 ((38 - 69) / 12.0), up = low * std::exp2 (3.0 / 12.0);
            const auto rings = [&] (float bend) { return strike ("Tight Brass Jab", kettle, { { 0.0, 1, 38, 0.9f }, { 0.01, 2, 38, bend }, { 1.5, 0, 38, 0.0f } }, 1.6); };
            const auto still = rings (0.0f), bent = rings (3.0f);
            check (at (still, 0.6, 0.8, low) > at (still, 0.6, 0.8, up) + 6.0 && at (bent, 0.6, 0.8, up) > at (bent, 0.6, 0.8, low) + 6.0, "Orchestra: the timpani stand on the root, and follow the bend of the key");

            const auto held = strike ("Roll into the Hit", {}, { { 0.0, 1, 50, 0.9f }, { 0.05, 0, 50, 0.0f } }, 7.0), free = strike ("Roll into the Hit", { { "hitOneShot", 0.0f } }, { { 0.0, 1, 50, 0.9f }, { 0.8, 0, 50, 0.0f } }, 7.0);
            std::printf ("  the roll: %.1f dB at its start, %.1f before the hit, %.1f at the hit; let go of in time %.1f\n", db (held, 0.0, 0.2), db (held, 1.3, 1.5), db (held, 1.6, 1.8), db (free, 1.6, 1.8));
            check (db (held, 1.6, 1.8) > db (held, 1.3, 1.5) + 3.0 && db (held, 1.3, 1.5) > db (held, 0.0, 0.2) + 6.0 && whole (held) && held.voices == 0, "Orchestra: a lead climbs, and everybody strikes at its end");
            check (db (free, 1.6, 1.8) < db (held, 1.6, 1.8) - 20.0 && free.voices == 0, "Orchestra: a key that is up before the hit calls it off");
            // Held strings: a second after the blow the bows are still there, over the winds (winds left alone are an organ), they close with Cutoff, and they end.
            {
                auto winds = dry; winds["orcHeld"] = 0.0f; auto bows = dry; bows["orcWoods"] = bows["orcHigh"] = 0.0f; bows["orcPlayers"] = 0.0f; auto dark = bows; dark["cutoffHome"] = 3500.0f; dark["cutoff"] = 200.0f;
                const auto w = strike ("Full Orchestra in Minor", winds, struckOnce, 5.0), b = strike ("Full Orchestra in Minor", bows, struckOnce, 5.0), c = strike ("Full Orchestra in Minor", dark, struckOnce, 5.0);
                std::printf ("  after the blow: winds %.1f dB, held strings %.1f, their highs %.1f, with Cutoff closed %.1f\n", db (w, 0.5, 0.8), db (b, 0.5, 0.8), highs (b), highs (c));
                check (db (b, 0.5, 0.8) > db (w, 0.5, 0.8) - 1.0 && highs (c) < highs (b) - 10.0 && whole (b) && b.voices == 0, "Orchestra: the held strings carry the end of the chord");
            }
            // On the beat: 3.2 s are eight beats at 120 (4 s), and the hit stands out from the way to it. The strings tremble before it, and Players turns the brass down.
            const std::vector<Event> tapped { { 0.0, 1, 50, 0.95f }, { 0.2, 0, 50, 0.0f } };
            const auto onIt = strike ("Long Road to the Hit", {}, tapped, 8.0), offIt = strike ("Long Road to the Hit", { { "orcOnBeat", 0.0f } }, tapped, 8.0);
            std::printf ("  on the beat: %.1f dB before 4 s, %.1f after; off it %.1f before 3.2 s, %.1f after\n", db (onIt, 3.85, 3.99), db (onIt, 4.0, 4.1), db (offIt, 3.05, 3.19), db (offIt, 3.2, 3.3));
            check (db (onIt, 4.0, 4.1) > db (onIt, 3.85, 3.99) + 8.0 && db (offIt, 3.2, 3.3) > db (offIt, 3.05, 3.19) + 2.0 && whole (onIt) && onIt.voices == 0, "Orchestra: the hit lands on a beat of the song, clear of the way to it");
            auto bowsOnly = dry; for (auto* d : { "orcWoods", "orcTimpani", "orcDrum", "orcCymbals", "orcPlayers", "orcHigh" }) bowsOnly[d] = 0.0f;
            const auto trembles = strike ("Long Road to the Hit", bowsOnly, tapped, 5.0); bowsOnly["orcTremble"] = 0.0f; const auto waits = strike ("Long Road to the Hit", bowsOnly, tapped, 5.0);
            std::printf ("  tremolo: %.1f dB at 1 s, %.1f at 3.5 s; without it %.1f\n", db (trembles, 0.9, 1.1), db (trembles, 3.4, 3.6), db (waits, 3.4, 3.6));
            check (db (trembles, 3.4, 3.6) > db (trembles, 0.9, 1.1) + 3.0 && db (waits, 0.5, 3.6) < -80.0, "Orchestra: the strings tremble towards the hit, and wait without Tremolo");
            // High brass: up to an octave over the chord, there with the hit and not on the way to it; it bends with the key, closes with Cutoff, and a key that is up in time calls it off.
            {
                auto only = dry; for (auto* d : { "orcWoods", "orcStrings", "orcHeld", "orcTimpani", "orcDrum", "orcCymbals", "orcPlayers", "orcTremble" }) only[d] = 0.0f; only["orcHigh"] = 0.7f;
                const double d5 = 440.0 * std::exp2 (5.0 / 12.0), f5 = 440.0 * std::exp2 (8.0 / 12.0), e5 = 440.0 * std::exp2 (7.0 / 12.0);
                const auto up = strike ("Full Orchestra in Minor", only, struckOnce, 4.0), over = strike ("Full Orchestra in Minor", only, { { 0.0, 1, 50, 0.9f }, { 0.01, 2, 50, 2.0f }, { 0.1, 0, 50, 0.0f } }, 4.0);
                auto dark = only; dark["cutoffHome"] = 3500.0f; dark["cutoff"] = 200.0f; const auto closed2 = strike ("Full Orchestra in Minor", dark, struckOnce, 4.0);
                const auto road = strike ("Long Road to the Hit", only, tapped, 8.0); only["hitOneShot"] = 0.0f; const auto off = strike ("Long Road to the Hit", only, { { 0.0, 1, 50, 0.95f }, { 3.95, 0, 50, 0.0f } }, 6.0);
                std::printf ("  High brass: D5 %.1f dB, F5 %.1f, between them %.1f; bent by two keys, E5 %.1f; highs %.1f, with Cutoff closed %.1f; on the road %.1f before the hit, %.1f at it, %.1f where the key was up in time\n",
                             at (up, 0.1, 0.4, d5), at (up, 0.1, 0.4, f5), at (up, 0.1, 0.4, e5), at (over, 0.1, 0.4, e5), highs (up), highs (closed2), db (road, 0.0, 3.95), db (road, 4.0, 4.3), db (off, 0.0, 5.0));
                check (at (up, 0.1, 0.4, d5) > at (up, 0.1, 0.4, e5) + 12.0 && at (up, 0.1, 0.4, f5) > at (up, 0.1, 0.4, e5) + 12.0 && at (over, 0.1, 0.4, e5) > at (up, 0.1, 0.4, e5) + 12.0, "Orchestra: High brass stands an octave over the chord, and bends with the key");
                check (highs (closed2) < highs (up) - 10.0 && whole (up) && up.voices == 0, "Orchestra: High brass closes with Cutoff, and ends");
                check (db (road, 0.0, 3.95) < -80.0 && db (road, 4.0, 4.3) > -60.0 && db (off, 0.0, 5.0) < -80.0, "Orchestra: High brass comes in with the hit, and not at all when it is called off");
            }
            // Keys struck together are one orchestra: the first has all of its players and the others share, as loud as if they did not. A key that comes later has all of them again.
            {
                const int keys[] = { 50, 54, 57, 62 }; double worst = 0.0; bool fewer = true, later = true;
                for (const char* name : { "Full Orchestra in Minor", "Brass Hit in Major", "Woodwind Hit", "Stopped Horn Sting" })
                {
                    auto quiet = dry; quiet["outputGain"] = -36.0f; std::vector<Event> down, up; double sum = 0.0; int one = 0;      // (far under the limiter)
                    for (const int k : keys)
                    {
                        down.push_back ({ 0.0, 1, k, 0.6f }); up.push_back ({ 0.4, 0, k, 0.0f });
                        const auto t = strike (name, quiet, { { 0.0, 1, k, 0.6f }, { 0.4, 0, k, 0.0f } }, 2.0); sum += std::pow (10.0, 0.1 * db (t, 0.0, 1.0)); one = std::max (one, t.players);
                    }
                    down.insert (down.end(), up.begin(), up.end());
                    const auto t = strike (name, quiet, down, 2.0), two = strike (name, quiet, { { 0.0, 1, 50, 0.6f }, { 0.3, 0, 50, 0.0f }, { 1.5, 1, 57, 0.6f }, { 1.8, 0, 57, 0.0f } }, 3.0), alone = strike (name, quiet, { { 0.0, 1, 57, 0.6f }, { 0.3, 0, 57, 0.0f } }, 1.5);
                    const double off = db (t, 0.0, 1.0) - 10.0 * std::log10 (sum); worst = std::max (worst, std::abs (off)); fewer = fewer && t.players <= (int) (2.6 * one) && t.players > one && whole (t);
                    later = later && two.players == alone.players;
                    std::printf ("  four keys of %s: %d players, one has %d; %+.1f dB against four that were struck alone\n", name, t.players, one, off);
                }
                check (fewer && worst < 3.0, "Hits: keys struck together share one orchestra, and are as loud as four");
                check (later, "Hits: a key that comes later has all of its players");
            }
        }
    }

    std::printf ("\n%s (%d failure%s)\n", failures > 0 ? "TESTS FAILED" : chosen.empty() ? "ALL TESTS PASSED" : "THE CHOSEN SECTIONS PASSED", failures, failures == 1 ? "" : "s");
    return failures == 0 ? 0 : 1;
}
