#pragma once

/*
    The ring of a large instrument: the air in several metres of tube, the bell, and the floor and walls right beside the
    player. A tone that is drawn overtone by overtone has none of that, and a big, loud, low one then sounds as if it came
    through a filter: every overtone stands still at its own height. Here each of them gets some of the others' past.

    Eight short paths feed each other (a feedback delay network); the high end dies first. It rings for half a second at
    most, and gives left and right different parts of it. Nothing is added while the amount is nothing.
*/

#include "DspUtils.h"
#include <vector>

namespace vaskikas::dsp
{

class Chamber
{
public:
    void prepare (double sampleRate)
    {
        sr = (float) sampleRate; size_t need = 0;
        static constexpr float ms[kPaths] { 5.3f, 7.9f, 11.3f, 14.9f, 19.7f, 24.1f, 31.3f, 38.9f };
        for (int i = 0; i < kPaths; ++i) { length[i] = (size_t) (ms[i] * 0.001f * sr); need = std::max (need, length[i]); }
        size_t room = 1; while (room < need + 2) room <<= 1;
        mask = room - 1; for (auto& l : line) l.assign (room, 0.0f);
        for (int i = 0; i < kPaths; ++i) keep[i] = std::pow (10.0f, -3.0f * ms[i] * 0.001f / 0.55f);
        soft = 1.0f - std::exp (-6.2831853f * 3800.0f / sr); cut = 1.0f - std::exp (-6.2831853f * 45.0f / sr);
        reset();
    }
    void reset() noexcept { for (auto& l : line) std::fill (l.begin(), l.end(), 0.0f); for (auto& v : dull) v = 0.0f; low = 0.0f; at = 0; }

    /** How long it still sounds after the last note, in seconds. */
    static constexpr float kRings = 0.8f;

    /** Adds the ring of x to left and right. */
    void process (const float* x, float amount, float* left, float* right, int n) noexcept
    {
        for (int k = 0; k < n; ++k, ++at)
        {
            float out[kPaths], all = 0.0f;
            for (int i = 0; i < kPaths; ++i) { const float v = line[i][(at - length[i]) & mask]; dull[i] += (v - dull[i]) * soft; out[i] = dull[i] * keep[i]; all += out[i]; }
            low += (x[k] - low) * cut; const float in = 0.5f * (x[k] - low), back = all * (2.0f / (float) kPaths);
            for (int i = 0; i < kPaths; ++i) line[i][at & mask] = (i & 1 ? -in : in) + out[i] - back;
            left[k]  += amount * (out[0] - out[3] + out[4] - out[7]);
            right[k] += amount * (out[1] - out[2] + out[5] - out[6]);
        }
    }

private:
    static constexpr int kPaths = 8;
    std::vector<float> line[kPaths]; size_t length[kPaths] {}, mask = 0, at = 0;
    float keep[kPaths] {}, dull[kPaths] {}, sr = 48000.0f, soft = 0.4f, cut = 0.01f, low = 0.0f;
};

} // namespace vaskikas::dsp
