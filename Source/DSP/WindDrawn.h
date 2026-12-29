/*
  ==============================================================================
    Vaskikas - WindDrawn.h

    A wind instrument drawn overtone by overtone: up to 32 of them, whose
    strength follows the key and the loudness as it was measured on recorded
    players (WindTones.h), each with a slow life of its own, and the breath
    beside them. Told what to do by a WindPlayer, once in every control block.
  ==============================================================================
*/
#pragma once

#include "DspUtils.h"
#include "Four.h"
#include "ToneFilter.h"
#include "WindPlayer.h"
#include "WindTones.h"

namespace vaskikas::dsp
{

/** What an instrument does besides its average tone. */
struct WindLife
{
    float lowSlow = 0.4f, highSlow = 1.8f;           // dB: how far the first and the tenth overtone wander by themselves
    float lowFast = 0.25f, highFast = 1.1f;          // the same, quicker than a vibrato
    float lateDb = 0.0f, lateTime = 0.08f;           // dB: how much the tenth overtone lags at the start, and for how long
    float follow = 0.8f;                             // dB: how much brighter the tenth gets when the breath stirs by 1 dB
    float noiseStart = 0.0f, noiseTop = 0.0f;        // dB: more breath at a start, at the bottom and at the top
    float noise[8] {};                               // dB: the breath in eight bands, against the table
    const float* blare = nullptr;                    // dB at kMutePoints frequencies that are missing from the table when somebody plays as loud as they can (+12 dB)
    float pulse = 0.0f;                              // 0 the breath streams evenly .. 1 it comes in puffs, one each time reed or lips open
};

/** What the sound goes through on its way out, and what else colors it. One for all players of a kind of instrument. */
struct WindColor
{
    const windtone::Tone* other = nullptr; float morph = 0.0f; float otherShift = 0.0f;      // a second instrument, and how much of it
    const float* mute = nullptr; float muted = 0.0f;                                         // dB at kMutePoints frequencies, and how much of that
    float bright = 0.0f;                                                                     // dB that the tenth overtone gets more
    float air = 0.0f;                                                                        // dB that the breath gets more
    bool  whole = false;                                                                     // a single player whose loud notes open up all the way, with every overtone there is
    bool  rugged = false;                                                                    // its overtones stand at uneven heights, as recorded ones do, and stand still there when it is loud
    float thin = 0.0f;                                                                       // dB that a note which rings out loses with every octave under kThinUnder
    static constexpr float kThinUnder = 420.0f;
    const OvertoneFilter* filter = nullptr;                                                  // Cutoff and Type, once they have something to do (nobody: they rest)
    float beside = 0.0f;                                                                     // 0 the players are alone .. 1 the synth plays with them: then a filter leaves them as loud as it leaves the synth
    // 100 Hz .. 12.8 kHz, half an octave from one to the next
    static constexpr int kMutePoints = 15;
    static float along (const float* curve, float hz) noexcept
    {
        const float at = clampf (2.0f * std::log2 (std::max (hz, 1.0f) * 0.01f), 0.0f, (float) (kMutePoints - 1) - 0.001f); const int i = (int) at; const float f = at - (float) i;
        return curve[i] + f * (curve[i + 1] - curve[i]);
    }
};

/** What is the same for every player and at every moment, worked out once: where an overtone stands, and the heights of an uneven tube. */
struct WindLadder
{
    static constexpr int kOver = windtone::kOvertones, kGroups = 11, kUnder = 64, kSteps = 200;
    alignas (16) float high[kOver], in[kOver], out[kOver];      // how high it is (1: the tenth), and how much it has of the second and of the first of two groups that wander together
    int   group[kOver];                                          // the first of the two
    float height[kSteps];                                        // step i - kUnder of the tube
    WindLadder() noexcept
    {
        for (int k = 0; k < kOver; ++k)
        {
            high[k] = std::min (1.6f, (float) k * (1.0f / 9.0f)); const float g = std::min ((float) (kGroups - 1) - 0.01f, 2.2f * std::log2 ((float) k + 1.0f));
            group[k] = (int) g; in[k] = g - (float) group[k]; out[k] = 1.0f - in[k];
        }
        for (int i = 0; i < kSteps; ++i) height[i] = 5.5556f * hash ((i - kUnder) * 7 + 3);
    }
    static float hash (int k) noexcept { const float v = std::sin ((float) k * 12.9898f + 4.1f) * 43758.547f; return 0.18f * (v - std::floor (v)); }
};
inline const WindLadder windLadder;

class DrawnWind
{
public:
    static constexpr int kOver = windtone::kOvertones, kBands = 8;

    void prepare (double sampleRate, int block, uint32_t seed) noexcept
    {
        sr = (float) sampleRate; size = block; rng.setSeed (seed);
        for (int i = 0; i < 4; ++i) hiss.setSeed (i, seed * (2u * (uint32_t) i + 3u) + 0x51ED27u);
        for (auto& w : slow) { w.prepare (sr / (float) block, 0.30f); w.start (rng); }
        for (auto& w : quick) { w.prepare (sr / (float) block, 0.030f); w.start (rng); }
        for (int k = 0; k < kOver; ++k) { const float a = 6.2831853f * WindLadder::hash (k); turnC[k] = std::cos (a); turnS[k] = std::sin (a); amp[k] = 0.0f; }
        for (int b = 0; b < kBands; ++b)
        {
            const float g = std::tan (3.14159265f * std::min (kCentre[b], 0.45f * sr) / sr), k = 0.65f;
            fa[b] = 1.0f / (1.0f + g * (g + k)); fg[b] = g; fk[b] = k; s1[b] = s2[b] = q1[b] = q2[b] = 0.0f; hissAmp[b] = 0.0f;
            even[b] = std::sqrt (3.0f * 0.5f * sr / (k * kCentre[b] * 0.7854f));              // (what the two filters leave of white noise)
        }
        phase = 0.0f; lastDp = 0.0f; before = 0; above = 0.0f; ratio = 0.7f;
    }
    /** Several of them that begin together are not one. */
    void turnTo (float place) noexcept { phase = place - std::floor (place); }

    bool overtones = true;      // (without them: the breath alone)
    /** shift: keys that its table is read lower (a relative that is built smaller sounds as this one does lower down). */
    void become (const windtone::Tone& t, const WindLife& l, float shift = 0.0f) noexcept { tone = &t; life = l; lower = shift; }

    /** Adds one control block. gain: of the whole, 1 is a middle loudness at an amplitude of 0.1. */
    void render (const Blow& b, float* out, float gain, const WindColor& color = {}) noexcept
    {
        // (Lips and reeds at full strength are never quite the same from one swing to the next.)
        const float strain = color.whole ? clampf ((b.level - 2.0f) * 0.1f, 0.0f, 1.0f) : 0.0f; if (strain > 0.0f) shiver += (rng.nextBipolar() - shiver) * 0.45f; else shiver = 0.0f;
        const float hz = midiNoteToHz (b.midi + 0.10f * strain * shiver), dp = hz / sr, loud = color.whole && life.blare != nullptr ? clampf (b.level * (1.0f / 12.0f), 0.0f, 1.25f) : 0.0f;
        const float at = clampf (b.midi - lower - (float) tone->low, 0.0f, (float) (tone->keys - 1)); const int i = std::min ((int) at, tone->keys - 2); const float f = at - (float) i;
        const std::int8_t* b0 = tone->base + i * kRow; const std::int8_t* s0 = tone->slope + i * kRow;
        const windtone::Tone* to = color.morph > 0.0f ? color.other : nullptr; const std::int8_t *b1 = nullptr, *s1Row = nullptr; float f1 = 0.0f;
        if (to != nullptr) { const float a1 = clampf (b.midi - color.otherShift - (float) to->low, 0.0f, (float) (to->keys - 1)); const int i1 = std::min ((int) a1, to->keys - 2); f1 = a1 - (float) i1; b1 = to->base + i1 * kRow; s1Row = to->slope + i1 * kRow; }
        const auto mixed = [&] (float& base, float& slope, int k)
        {
            if (to == nullptr) return;
            base += color.morph * (((1.0f - f1) * (float) b1[k] + f1 * (float) b1[k + kRow]) * (1.0f / 1.5f) - base); slope += color.morph * (((1.0f - f1) * (float) s1Row[k] + f1 * (float) s1Row[k + kRow]) * 0.25f - slope);
        };
        const float x = clampf (b.level, -40.0f, 20.0f) * 0.1f, late = b.tongue > 0.0f ? 0.0f : life.lateDb * std::exp (-std::max (0.0f, b.since) / life.lateTime);
        const float whole = 0.1f * gain * dbToGain (b.level + 0.9f * strain * shiver), lively = b.lively * (1.0f + 0.5f * strain);
        const float calm = color.rugged ? 1.0f - 0.6f * clampf (0.1f * (b.level + 4.0f), 0.0f, 1.0f) : 1.0f;      // (measured, 28 Dec 2026: loud overtones of a sax wander by 1 to 3 dB, not by 5)
        for (int g = 0; g < kGroups; ++g) { slowNow[g] = slow[g].next (rng); quickNow[g] = quick[g].next (rng); }
        // Every overtone's level: the table, the loudness, and its own wandering. Four at a time, and every sum in the order that it always had: not a sample is different.
        alignas (16) float next[kOver], level[kOver], rises[kOver];
        const int count = std::min (kOver, (int) (0.46f / dp)), drawn = overtones ? count : 0;
        const Four third (1.0f / 1.5f), quarter (0.25f), upper (f), lower4 (1.0f - f), upper1 (f1), lower1 (1.0f - f1), morph (color.morph);
        for (int k = 0; k < drawn; k += 4)
        {
            Four base = (lower4 * Four::fromBytes (b0 + k) + upper * Four::fromBytes (b0 + k + kRow)) * third, slope = (lower4 * Four::fromBytes (s0 + k) + upper * Four::fromBytes (s0 + k + kRow)) * quarter;
            if (to != nullptr)
            {
                base  = base  + morph * ((lower1 * Four::fromBytes (b1 + k) + upper1 * Four::fromBytes (b1 + k + kRow)) * third - base);
                slope = slope + morph * ((lower1 * Four::fromBytes (s1Row + k) + upper1 * Four::fromBytes (s1Row + k + kRow)) * quarter - slope);
            }
            base.to (level + k); slope.to (rises + k);
        }
        if (color.mute != nullptr) for (int k = 0; k < drawn; ++k) level[k] += color.muted * WindColor::along (color.mute, hz * (float) (k + 1));
        if (color.thin > 0.0f)     for (int k = 0; k < drawn && hz * (float) (k + 1) < WindColor::kThinUnder; ++k) level[k] -= color.thin * std::log2 (WindColor::kThinUnder / (hz * (float) (k + 1)));
        if (loud > 0.0f)           for (int k = 0; k < drawn; ++k) level[k] += loud * WindColor::along (life.blare, hz * (float) (k + 1));
        if (color.rugged)          for (int k = 1; k < drawn; ++k) level[k] += uneven (hz * (float) (k + 1), k);
        {
            const Four restless (calm * lively), slow0 (life.lowSlow), slow1 (life.highSlow - life.lowSlow), fast0 (life.lowFast), fast1 (life.highFast - life.lowFast), follow (life.follow), stir (b.stir);
            const Four x4 (x), most (kMostWander), part (1.0f / kMostWander), spread (0.0133f), dull (late + b.dark - color.bright), toNeper (0.115129f);
            for (int k = 0; k < drawn; k += 4)
            {
                const Four high = Four::from (windLadder.high + k), in = Four::from (windLadder.in + k), out4 = Four::from (windLadder.out + k); const int* j = windLadder.group + k;
                const Four slowly  = out4 * Four::of (slowNow[j[0]], slowNow[j[1]], slowNow[j[2]], slowNow[j[3]]) + in * Four::of (slowNow[j[0] + 1], slowNow[j[1] + 1], slowNow[j[2] + 1], slowNow[j[3] + 1]);
                const Four quickly = out4 * Four::of (quickNow[j[0]], quickNow[j[1]], quickNow[j[2]], quickNow[j[3]]) + in * Four::of (quickNow[j[0] + 1], quickNow[j[1] + 1], quickNow[j[2] + 1], quickNow[j[3] + 1]);
                const Four reach = slow0 + slow1 * high, own = restless * (reach * slowly + (fast0 + fast1 * high) * quickly) + follow * high * stir, wide = restless * reach;
                const Four kept = most * bent (own * part);      // (a player's tone moves, but no part of it ever breaks out)
                (toNeper * (Four::from (level + k) + Four::from (rises + k) * x4 + kept - spread * wide * wide - dull * high)).to (level + k);
            }
        }
        for (int k = 0; k < drawn; ++k) next[k] = whole * std::exp (level[k]);
        for (int k = drawn; k < kOver; ++k) next[k] = 0.0f;
        float back = 1.0f;
        if (color.filter != nullptr)
        {
            // What a filter takes, it takes from the loudness: half of that (in dB) is given back. With a weak first overtone, as low brass has it, hardly anything would be left otherwise.
            alignas (16) float lets[kOver]; color.filter->gains (hz, kOver, lets); float had = 0.0f, has = 0.0f;
            for (int k = 0; k < count; ++k) { had += next[k] * next[k]; next[k] *= lets[k]; has += next[k] * next[k]; }
            if (had > 1.0e-20f)
            {
                const float lost = had / std::max (has, 1.0e-24f); back = clampf (std::sqrt (std::sqrt (lost)), 0.5f, 4.0f);
                // (beside the synth all of it is given back, but no more than 12 dB on top of that half: the synth's filter takes hardly any loudness, and the players would be gone from under it)
                if (color.beside > 0.0f) back *= std::pow (clampf (back, 1.0f, 4.0f), color.beside);
            }
            for (int k = 0; k < count; ++k) next[k] *= back;
        }
        Four sum[kMost];                                          // (every player writes the same place in memory: with a band of its own for each, 200 of them would push each other out of the cache)
        // The waves: each overtone turns k times as fast as the first, from places that follow from its phase alone.
        alignas (16) float c[kOver], s[kOver], wc[kOver], ws[kOver];
        const float a = 6.2831853f * phase, w = 6.2831853f * (lastDp > 0.0f ? 0.5f * (lastDp + dp) : dp);
        const int groups = (std::max (count, before) + 3) / 4; const float per = 1.0f / (float) size;
        const float ca = std::cos (a), sa = std::sin (a), cw = std::cos (w), sw = std::sin (w);
        {
            float x1 = ca, y1 = sa, x2 = cw, y2 = sw; c[0] = x1; s[0] = y1; wc[0] = x2; ws[0] = y2;
            for (int k = 1; k < 4 * groups; ++k)              // (the first, turned k + 1 times)
            {
                const float t1 = x1 * ca - y1 * sa, t2 = x2 * cw - y2 * sw; y1 = y1 * ca + x1 * sa; y2 = y2 * cw + x2 * sw; x1 = t1; x2 = t2;
                c[k] = x1; s[k] = y1; wc[k] = x2; ws[k] = y2;
            }
        }
        for (int k = 0; k < 4 * groups; k += 4)
        {
            const Four c0 = Four::from (c + k), sn = Four::from (s + k), tc = Four::from (turnC + k), ts = Four::from (turnS + k);
            (c0 * tc - sn * ts).to (c + k); (sn * tc + c0 * ts).to (s + k);
        }
        if (groups == 0) for (int n = 0; n < size; ++n) sum[n] = Four (0.0f);
        for (int g = 0; g < groups; g += 2)                       // (two rows of four side by side: while one waits for its result, the other is worked out)
        {
            const int k = 4 * g; const Four slope4 (per);
            Four co = Four::from (c + k), si = Four::from (s + k), am = Four::from (amp + k); const Four tc = Four::from (wc + k), ts = Four::from (ws + k), step = (Four::from (next + k) - am) * slope4;
            if (g + 1 == groups)
            {
                for (int n = 0; n < size; ++n)
                {
                    am = am + step; sum[n] = (g == 0 ? Four (0.0f) : sum[n]) + am * si;
                    const Four t = co * tc - si * ts; si = si * tc + co * ts; co = t;
                }
                break;
            }
            Four co2 = Four::from (c + k + 4), si2 = Four::from (s + k + 4), am2 = Four::from (amp + k + 4); const Four tc2 = Four::from (wc + k + 4), ts2 = Four::from (ws + k + 4), step2 = (Four::from (next + k + 4) - am2) * slope4;
            for (int n = 0; n < size; ++n)
            {
                am = am + step; am2 = am2 + step2; sum[n] = (g == 0 ? Four (0.0f) : sum[n]) + am * si + am2 * si2;
                const Four t = co * tc - si * ts, t2 = co2 * tc2 - si2 * ts2; si = si * tc + co * ts; si2 = si2 * tc2 + co2 * ts2; co = t; co2 = t2;
            }
        }
        // Over the last of them: a low note has many more than are in the table, and without them it sounds as if it came through a filter. They go on as the last ones fall, by 10 dB in every 1,000 Hz at least.
        const float most = std::min (0.44f * sr, 13000.0f); int more32 = color.whole && overtones && count == kOver ? (int) (most / hz) - kOver : 0; float over = 0.0f, fallTo = ratio;
        if (more32 > 1)
        {
            float low = 0.0f, high = 0.0f; for (int k = 16; k < 24; ++k) { low += std::log (next[k] + 1.0e-12f); high += std::log (next[k + 8] + 1.0e-12f); }
            fallTo = clampf (std::exp ((high - low) * (1.0f / 64.0f)), 0.55f, std::exp (-0.00115f * hz)); over = std::exp (high * 0.125f) * std::pow (fallTo, 4.5f);
        }
        if (over > 1.0e-7f || above > 1.0e-7f)
        {
            if (more32 < 2) more32 = std::max (2, (int) (most / hz) - kOver);
            float zc = ca, zs = sa, pc = std::cos (33.0f * a), ps = std::sin (33.0f * a), qc = std::cos ((float) more32 * a), qs = std::sin ((float) more32 * a);
            const float zwc = cw, zws = sw, pwc = std::cos (33.0f * w), pws = std::sin (33.0f * w), qwc = std::cos ((float) more32 * w), qws = std::sin ((float) more32 * w);
            float g = above, r = ratio, rm = std::pow (ratio, (float) more32); const float dg = (over - g) * per, dr = (fallTo - r) * per, drm = (std::pow (fallTo, (float) more32) - rm) * per;
            for (int n = 0; n < size; ++n)                       // a row that falls evenly, summed at once: z^33 (1 - (r z)^m) / (1 - r z)
            {
                const float ur = 1.0f - rm * qc, ui = -rm * qs, dre = 1.0f - r * zc, dim = -r * zs, inv = 1.0f / (dre * dre + dim * dim);
                const float vr = (ur * dre + ui * dim) * inv, vi = (ui * dre - ur * dim) * inv; out[n] += g * (pc * vi + ps * vr);
                const float zt = zc * zwc - zs * zws; zs = zs * zwc + zc * zws; zc = zt; const float pt = pc * pwc - ps * pws; ps = ps * pwc + pc * pws; pc = pt; const float qt = qc * qwc - qs * qws; qs = qs * qwc + qc * qws; qc = qt;
                g += dg; r += dr; rm += drm;
            }
        }
        above = over; ratio = fallTo;
        for (int k = 0; k < kOver; ++k) amp[k] = next[k];
        phase += (lastDp > 0.0f ? 0.5f * (lastDp + dp) : dp) * (float) size; phase -= std::floor (phase); lastDp = dp; before = count;
        // The breath: noise in eight bands.
        alignas (16) float ng[kBands];
        const float more = std::exp (-std::max (0.0f, b.since) / 0.045f), bite = 5.0f * b.bite * more + color.air;
        for (int j = 0; j < kBands; ++j)
        {
            float base = ((1.0f - f) * (float) b0[kOver + j] + f * (float) b0[kOver + j + kRow]) * (1.0f / 1.5f), slope = ((1.0f - f) * (float) s0[kOver + j] + f * (float) s0[kOver + j + kRow]) * 0.25f;
            mixed (base, slope, kOver + j);
            if (color.mute != nullptr) base += color.muted * WindColor::along (color.mute, kCentre[j]);
            if (loud > 0.0f && ! color.rugged) base += 0.5f * loud * std::max (0.0f, WindColor::along (life.blare, kCentre[j]));
            if (kCentre[j] < hz) base -= std::min (36.0f, 18.0f * std::log2 (hz / kCentre[j]));      // (what was recorded down there was the room)
            ng[j] = whole * std::exp (0.115129f * (base + slope * x + more * (life.noiseStart + (life.noiseTop - life.noiseStart) * (float) j * (1.0f / 7.0f)) + life.noise[j] + bite)) * even[j];
            if (color.filter != nullptr) ng[j] *= back * color.filter->gain (kCentre[j]);
        }
        const Four A0 = Four::from (fa), G0 = Four::from (fg), A1 = Four::from (fa + 4), G1 = Four::from (fg + 4), K (fk[0]);
        Four z1 = Four::from (s1), z2 = Four::from (s2), y1 = Four::from (s1 + 4), y2 = Four::from (s2 + 4), h0 = Four::from (hissAmp), h1 = Four::from (hissAmp + 4);
        Four p1 = Four::from (q1), p2 = Four::from (q2), r1 = Four::from (q1 + 4), r2 = Four::from (q2 + 4);
        const float turnIn = cw, turnOut = sw, even1 = 1.0f / std::sqrt (1.0f + 0.5f * life.pulse * life.pulse), deep = life.pulse * even1; float px = ca, py = sa;
        const Four d0 = (Four::from (ng) - h0) * Four (per), d1 = (Four::from (ng + 4) - h1) * Four (per), two (2.0f);
        const auto band = [two] (Four v, Four& z, Four& y, Four A, Four G) { const Four mid = A * (z + G * (v - y)), l = y + G * mid; z = two * mid - z; y = two * l - y; return mid; };
        for (int n = 0; n < size; ++n)
        {
            const Four v = hiss.nextBipolar(); h0 = h0 + d0; h1 = h1 + d1;
            const Four low = band (K * band (v, z1, z2, A0, G0), p1, p2, A0, G0), high = band (K * band (v, y1, y2, A1, G1), r1, r2, A1, G1);
            const float open = even1 + deep * px, t = px * turnIn - py * turnOut; py = py * turnIn + px * turnOut; px = t;
            out[n] += (sum[n] + K * Four (open) * (low * h0 + high * h1)).sum();
        }
        z1.to (s1); z2.to (s2); y1.to (s1 + 4); y2.to (s2 + 4); p1.to (q1); p2.to (q2); r1.to (q1 + 4); r2.to (q2 + 4); for (int j = 0; j < kBands; ++j) hissAmp[j] = ng[j];
    }

private:
    static constexpr int kRow = windtone::kOvertones + windtone::kNoiseBands, kGroups = WindLadder::kGroups, kMost = 64;
    static constexpr float kMostWander = 8.0f;      // dB
    static constexpr float kCentre[kBands] { 180.0f, 370.0f, 740.0f, 1500.0f, 2500.0f, 3700.0f, 5400.0f, 7700.0f };
    /** The heights of neighboring overtones differ by 3 to 5 dB in recorded saxes, bassoons and horns, and smooth ones are heard as a filter. What
        makes them uneven is the tube and its holes, so it stays at its frequency when the pitch moves. dB, about 3.4 either way. */
    static float uneven (float hz, int k) noexcept
    {
        const float at = 9.0f * std::log2 (hz * 0.02f), i = std::floor (at), f = at - i; const int step = std::clamp ((int) i + WindLadder::kUnder, 0, WindLadder::kSteps - 2);
        const float a = windLadder.height[step], b = windLadder.height[step + 1], u = f * f * (3.0f - 2.0f * f);
        return 12.0f * (a + (b - a) * u - 0.5f) * std::min (1.0f, 0.4f * (float) k);
    }
    /** std::tanh of four numbers. Under 0.52 (nearly always) it takes the steps that a C library takes, e^-2x - 1 as a fraction, four at a time: for each of the
        1.06 billion numbers there the last bit is that of glibc. */
    static Four bent (Four x) noexcept
    {
        const Four large = abs (x);
        if (! allUnder (large, Four (0.5198603f))) { alignas (16) float v[4]; x.to (v); for (auto& y : v) y = std::tanh (y); return Four::from (v); }
        const Four size = large * Four (2.0f), half (0.5f), one (1.0f), two (2.0f), near0 (0.34657359f);                 // (from ln 2 / 2 up one ln 2 is taken off first, in two parts)
        const Four hi = whereUnder (near0, size, Four (6.9313812256e-01f)) - size, lo = whereUnder (near0, size, Four (9.0580006145e-06f));
        const Four r = hi + lo, c = (hi - r) + lo, hfx = half * r, hxs = r * hfx;
        const Four r1 = one + hxs * (Four (-3.3333335072e-02f) + hxs * (Four (1.5873016091e-03f) + hxs * (Four (-7.9365076090e-05f) + hxs * (Four (4.0082177293e-06f) + hxs * Four (-2.0109921195e-07f)))));
        const Four t = Four (3.0f) - r1 * hfx, e0 = hxs * ((r1 - t) / (Four (6.0f) - r * t)), e = (r * (e0 - c) - c) - hxs, halves = whereUnder (near0, size, half);
        const Four m = (one - halves) * (r - e) - halves, z = (Four (0.0f) - m) / (m + two);
        return z * (one - whereUnder (x, Four (0.0f), two));
    }

    const windtone::Tone* tone = &windtone::clarinet; WindLife life;
    float sr = 48000.0f, lower = 0.0f; int size = 32, before = 0; Random rng; FourRandom hiss;
    Wander slow[kGroups + 1], quick[kGroups + 1]; float slowNow[kGroups + 1] {}, quickNow[kGroups + 1] {};
    float turnC[kOver], turnS[kOver], phase = 0.0f, lastDp = 0.0f, above = 0.0f, ratio = 0.7f, shiver = 0.0f;
    alignas (16) float amp[kOver] {}, fa[kBands], fg[kBands], fk[kBands], s1[kBands], s2[kBands], q1[kBands], q2[kBands], even[kBands], hissAmp[kBands];
};

} // namespace vaskikas::dsp
