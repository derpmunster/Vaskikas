/*
  ==============================================================================
    Vaskikas - WindTubes.h

    A tube with something that drives it, step by step: a reed, a pair of lips,
    or a jet of air. The sound is what the bell or the open holes let out.
  ==============================================================================
*/
#pragma once

#include <vector>
#include "DspUtils.h"
#include "WindPlayer.h"

namespace vaskikas::dsp
{

enum class TubeKind { reed, cone, lips, jet };

/** How a tube is told to play a key: found by tools/bench/players/tune.cpp, never by hand. */
struct TubeSettings { float tune = 0.0f, gain = 1.0f; std::vector<float> shape; };

class WindTube
{
public:
    void prepare (double sampleRate, int blockSize, uint32_t seed) noexcept
    {
        size = blockSize; over = sampleRate < 64000.0 ? 2 : 1; sr = (float) sampleRate * (float) over; rng.setSeed (seed);
        line.assign (1u << 14, 0.0f); jetLine.assign (1u << 12, 0.0f); at = 0; clear();
    }
    void become (TubeKind k) noexcept { kind = k; clear(); }
    TubeKind kindNow() const noexcept { return kind; }
    /** cents and gain that make a key of this tube play in tune and as loud as asked, and one that says how loud it came out: for the tuner. */
    float tune = 0.0f, trim = 1.0f;
    // What can be set, with names for the trial.
    float zeta = 0.38f, loss = 0.93f, bright = 2600.0f, steep = 0.0f, lipDamp = 0.12f, lipAt = 0.96f, jetRatio = 0.42f, jetNoise = 0.10f, low = 0.42f, range = 0.45f, boreRatio = 0.6667f, lipGain = 30.0f, kick = 0.35f, push = 0.0f;

    void render (const Blow& b, float* out, float gain) noexcept
    {
        const float hz = midiNoteToHz (b.midi + 0.01f * tune);
        // From how loud it should be to the pressure in the mouth. Under its threshold a tube does not speak: the way down there is a fade.
        const float x = clampf (b.level, -40.0f, 14.0f), strong = clampf (0.5f + x / 26.0f, 0.0f, 1.4f);
        const float air = b.level < -46.0f || b.tongue > 0.0f ? 0.0f : low + range * strong;
        const float fade = gain * trim * dbToGain (std::min (0.0f, b.level + 6.0f) * (b.level < -14.0f ? 1.0f : 0.0f));
        const float per = 1.0f / (float) (size * over);
        if (b.fresh)                                                       // the tongue lets go with a push: a wave of the right length is in the tube already
        {
            const float round = kind == TubeKind::reed ? 0.5f * sr / hz : kind == TubeKind::lips ? sr / hz * (float) partial : sr / hz * boreRatio; const int n = std::min ((int) round, (int) line.size() - 8);
            for (int i = 0; i < n; ++i) { const float w = 6.2831853f * hz * (float) i / sr; line[(size_t) ((at - 1 - i) & (int) (line.size() - 1))] += kick * std::sin (w); }
        }
        const float dAir = (air * (1.0f + (b.since < 0.02f ? push : 0.0f)) - airNow) * per, dHz = (hz - (hzNow > 0 ? hzNow : hz)) * per, dFade = (fade - fadeNow) * per; if (hzNow <= 0) hzNow = hz;
        // The bell gives back what is low and lets out what is high.
        const float g = 1.0f - std::exp (-6.2831853f * bright / sr);
        float acc = 0.0f; int phaseOut = 0;
        const float lag = (1.0f - g) / g;                                  // of that filter, in steps
        const float wLip = 6.2831853f * hz * lipAt / sr; lipR = 1.0f - lipDamp * wLip; lipC = std::cos (wLip); lipB = 0.5f * (1.0f - lipR * lipR);
        for (int i = 0; i < size * over; ++i)
        {
            airNow += dAir; hzNow += dHz; fadeNow += dFade;
            const float noise = rng.nextBipolar();
            const float round = kind == TubeKind::reed ? 0.5f * sr / hzNow : sr / hzNow;
            float back, sent = 0.0f, heard = 0.0f;
            if (kind == TubeKind::reed)
            {
                back = -loss * bell (read (line, round - lag - 1.0f), g);
                const float pm = airNow * (1.0f + 0.01f * noise), d = pm - 2.0f * back;               // what stands before the reed when nothing flows
                reedV += reedK * (std::max (0.0f, 1.0f - reedD) - reedX) - reedR * reedV; reedX += reedV;
                const float h = zeta * std::max (0.0f, reedX), root = 0.5f * (std::sqrt (h * h + 4.0f * std::abs (d)) - h), flow = d >= 0.0f ? h * root : -h * root;
                sent = back + flow; reedD = pm - (sent + back); heard = sent + back / loss;
            }
            else if (kind == TubeKind::lips)
            {
                back = loss * bell (read (line, round * (float) partial - lag - 1.0f), g);
                const float pm = airNow * (1.0f + 0.01f * noise), across = pm - back;
                // The lips swing at their own pitch, driven by what stands across them, and let through the square of how far they open.
                const float l = lipB * (across - lipV2) + 2.0f * lipR * lipC * lipX - lipR * lipR * lipX2; lipV2 = lipV; lipV = across; lipX2 = lipX; lipX = l;
                const float open = std::min (1.0f, square (zeta * lipGain * l));
                sent = open * pm + (1.0f - open) * back; heard = sent;
            }
            else
            {
                back = -loss * bell (read (line, round * boreRatio - lag - 1.0f), g);
                const float pm = airNow * (1.0f + jetNoise * noise);
                jetLine[(size_t) (jetAt & (int) (jetLine.size() - 1))] = pm - zeta * 1.3f * back; const float j = readJet (std::min ((float) jetLine.size() - 4.0f, jetRatio * round * boreRatio)); ++jetAt;
                const float jet = clampf (j * (j * j - 1.0f), -1.0f, 1.0f); dc += 0.0008f * (jet - dc);
                sent = jet - dc + zeta * 1.3f * back; heard = sent;
            }
            sent = clampf (sent, -3.0f, 3.0f);
            line[(size_t) (at & (int) (line.size() - 1))] = sent; ++at;
            // What goes out: the part that does not come back.
            float o = kind == TubeKind::lips && steep > 0.0f ? steepen (heard) : heard;
            hp += outK * (o - hp); o = o - hp;
            y1 += 0.55f * (o - y1); y2 += 0.55f * (y1 - y2);
            acc += y2 * fadeNow;
            if (++phaseOut == over) { out[i / over] += acc / (float) over; acc = 0.0f; phaseOut = 0; }
        }
        reedK = square (6.2831853f * 2900.0f / sr); reedR = 6.2831853f * 2900.0f / sr * 0.8f; outK = 1.0f - std::exp (-6.2831853f * std::min (1500.0f, 2.5f * hz) / sr);
    }
    int partial = 4;

private:
    static float square (float x) noexcept { return x * x; }
    void clear() noexcept { std::fill (line.begin(), line.end(), 0.0f); std::fill (jetLine.begin(), jetLine.end(), 0.0f); lipX = lipV = lipX2 = lipV2 = reedV = reedD = 0.0f; reedX = 1.0f; lp = hp = y1 = y2 = dc = 0.0f; hzNow = 0.0f; airNow = fadeNow = 0.0f; }
    float bell (float x, float g) noexcept { lp += g * (x - lp); return lp; }
    float read (const std::vector<float>& l, float back) const noexcept
    {
        back = clampf (back, 2.0f, (float) l.size() - 8.0f); const int i = (int) back; const float f = back - (float) i; const int m = (int) l.size() - 1;
        const float a = l[(size_t) ((at - i + 1) & m)], b = l[(size_t) ((at - i) & m)], c = l[(size_t) ((at - i - 1) & m)], d = l[(size_t) ((at - i - 2) & m)];
        return b + 0.5f * f * (c - a + f * (2.0f * a - 5.0f * b + 4.0f * c - d + f * (3.0f * (b - c) + d - a)));      // Catmull-Rom
    }
    float readJet (float back) const noexcept
    {
        const int i = (int) back; const float f = back - (float) i; const int m = (int) jetLine.size() - 1;
        return (1.0f - f) * jetLine[(size_t) ((jetAt - i) & m)] + f * jetLine[(size_t) ((jetAt - i - 1) & m)];
    }
    /** A loud wave runs faster where its pressure is higher, and its front gets steep on the way to the bell. */
    float steepen (float x) noexcept
    {
        shock[(size_t) (shockAt & 255)] = x; const float back = clampf (60.0f - steep * x, 1.0f, 250.0f); const int i = (int) back; const float f = back - (float) i;
        const float r = (1.0f - f) * shock[(size_t) ((shockAt - i) & 255)] + f * shock[(size_t) ((shockAt - i - 1) & 255)]; ++shockAt; return r;
    }

    TubeKind kind = TubeKind::reed; int size = 32, over = 2, at = 0, jetAt = 0, shockAt = 0; float sr = 96000.0f; Random rng;
    std::vector<float> line, jetLine; float shock[256] {};
    float reedX = 1.0f, reedV = 0.0f, reedD = 0.0f, reedK = 0.03f, reedR = 0.15f, lipX = 0.0f, lipV = 0.0f, lipX2 = 0.0f, lipV2 = 0.0f, lipR = 0.99f, lipC = 1.0f, lipB = 0.01f, lp = 0.0f, hp = 0.0f, outK = 0.02f, y1 = 0.0f, y2 = 0.0f, dc = 0.0f;
    float hzNow = 0.0f, airNow = 0.0f, fadeNow = 0.0f;
};

} // namespace vaskikas::dsp
