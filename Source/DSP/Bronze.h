/*
  ==============================================================================
    Vaskikas - Bronze.h

    The cymbals of the full orchestra: a pair that clashes, a large thin one that
    rings on behind it, and a roll with soft mallets that climbs up to the hit.

    From NiilBongo (its engine/Bronze.h and Dsp.h, same author, MIT, see
    LICENSE.txt): some 1,400 modes a cymbal, and noise in their very shape, one
    inverse FFT every ten milliseconds. Its figures are set against recorded
    cymbals and were approved by ear there, so nothing is changed here.
  ==============================================================================
*/
#pragma once
#include "Four.h"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

namespace vaskikas::dsp::bronze
{

constexpr float kTau = 6.2831853f;

struct Rng { // xorshift, one per voice: cheap and different for every hit
    uint32_t s = 22222;
    float next() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return (int32_t)s * (1.f / 2147483648.f); }
};

// 1.0.11: one table of white noise that every brush stroke reads from its own place (cheaper than a generator per voice)
constexpr int kNoiseTab = 1 << 15;
inline const float* noiseTable() {
    static const std::vector<float> t = [] { std::vector<float> v(kNoiseTab); uint32_t s = 0x2545F491u; for (auto& x : v) { s ^= s << 13; s ^= s >> 17; s ^= s << 5; x = (int32_t)s * (1.f / 2147483648.f); } return v; }();
    return t.data();
}

struct Svf { // Simper's trapezoidal state variable filter
    float a1 = 0, a2 = 0, a3 = 0, k = 1, z1 = 0, z2 = 0;
    void tune(float hz, float q, float sr) { const float g = std::tan(3.14159265f * std::min(hz, .45f * sr) / sr); k = 1 / q; a1 = 1 / (1 + g * (g + k)); a2 = g * a1; a3 = g * a2; }
    void run(float x, float& lo, float& band) { const float v3 = x - z2, v1 = a1 * z1 + a2 * v3, v2 = z2 + a2 * z1 + a3 * v3; z1 = 2 * v1 - z1; z2 = 2 * v2 - z2; lo = v2; band = v1; }
    float low(float x) { float l, b; run(x, l, b); return l; }
    float bandpass(float x) { float l, b; run(x, l, b); return b * k; } // unity gain at the centre
    float high(float x) { float l, b; run(x, l, b); return x - k * b - l; }
    void clear() { z1 = z2 = 0; }
};

// An inverse FFT of 1024, 2048 or 4096 points, for the cymbals and the tails of the big hits
struct Fft {
    int n; std::vector<int> rev; std::vector<float> c, s;
    explicit Fft(int size) : n(size), rev(size), c(size / 2), s(size / 2) {
        int bits = 0; while ((1 << bits) < n) ++bits;
        for (int i = 0; i < n; ++i) { int r = 0; for (int b = 0; b < bits; ++b) if (i >> b & 1) r |= 1 << (bits - 1 - b); rev[i] = r; }
        for (int i = 0; i < n / 2; ++i) { c[i] = std::cos(kTau * i / n); s[i] = std::sin(kTau * i / n); }
        for (int len = 8; len <= n; len <<= 2) { // the factors in the order in which inverse() reads them
            const int half = len / 2, step = n / len; auto put = [&](const std::vector<float>& from, int first, int by) { for (int j = 0; j < half; ++j) turns.push_back(from[first + j * by]); };
            put(c, 0, step); put(s, 0, step); if (2 * len <= n) { put(c, 0, step / 2); put(s, 0, step / 2); put(c, n / 4, step / 2); put(s, n / 4, step / 2); }
        }
    }
    // In place, not scaled. Two rounds of butterflies in one go and four numbers at a time, but every sum is the one a plain loop would make, in the same order: the cymbals of older versions keep every bit
    void inverse(float* re, float* im) const {
        float tr[kMost], ti[kMost]; const bool fits = n <= kMost; std::vector<float> br, bi; if (!fits) br.resize(n), bi.resize(n); float *xr = fits ? tr : br.data(), *xi = fits ? ti : bi.data();
        const float c1 = c[n / 4], s1 = s[n / 4]; // the first two rounds, picking the numbers up where they belong
        for (int i = 0; i < n; i += 4) {
            const int *q = rev.data() + i; const float r0 = re[q[0]], r1 = re[q[1]], r2 = re[q[2]], r3 = re[q[3]], i0 = im[q[0]], i1 = im[q[1]], i2 = im[q[2]], i3 = im[q[3]];
            const float ar = r0 + r1, ai = i0 + i1, br_ = r0 - r1, bi_ = i0 - i1, cr = r2 + r3, ci = i2 + i3, dr = r2 - r3, di = i2 - i3, er = dr * c1 - di * s1, ei = dr * s1 + di * c1;
            xr[i] = ar + cr; xi[i] = ai + ci; xr[i + 1] = br_ + er; xi[i + 1] = bi_ + ei; xr[i + 2] = ar - cr; xi[i + 2] = ai - ci; xr[i + 3] = br_ - er; xi[i + 3] = bi_ - ei;
        }
        const float* w = turns.data();
        for (int len = 8; len <= n; len <<= 2) {
            const int h = len / 2;
            if (2 * len <= n) {
                for (int i = 0; i < n; i += 2 * len) for (int j = 0; j < h; j += 4) {
                    const int a = i + j, b = a + h, d = b + h, e = d + h; const Four c0 = Four::from(w + j), s0 = Four::from(w + h + j), c2 = Four::from(w + 2 * h + j), s2 = Four::from(w + 3 * h + j), c3 = Four::from(w + 4 * h + j), s3 = Four::from(w + 5 * h + j);
                    const Four ar = Four::from(xr + a), ai = Four::from(xi + a), br_ = Four::from(xr + b), bi_ = Four::from(xi + b), dr = Four::from(xr + d), di = Four::from(xi + d), er = Four::from(xr + e), ei = Four::from(xi + e);
                    const Four pr = br_ * c0 - bi_ * s0, pi = br_ * s0 + bi_ * c0, qr = er * c0 - ei * s0, qi = er * s0 + ei * c0, Ar = ar + pr, Ai = ai + pi, Br = ar - pr, Bi = ai - pi, Dr = dr + qr, Di = di + qi, Er = dr - qr, Ei = di - qi;
                    const Four ur = Dr * c2 - Di * s2, ui = Dr * s2 + Di * c2, vr = Er * c3 - Ei * s3, vi = Er * s3 + Ei * c3;
                    (Ar + ur).to(re + a); (Ai + ui).to(im + a); (Ar - ur).to(re + d); (Ai - ui).to(im + d); (Br + vr).to(re + b); (Bi + vi).to(im + b); (Br - vr).to(re + e); (Bi - vi).to(im + e);
                }
                w += 6 * h;
            } else for (int j = 0; j < h; j += 4) {
                const Four c0 = Four::from(w + j), s0 = Four::from(w + h + j), ar = Four::from(xr + j), ai = Four::from(xi + j), br_ = Four::from(xr + j + h), bi_ = Four::from(xi + j + h), pr = br_ * c0 - bi_ * s0, pi = br_ * s0 + bi_ * c0;
                (ar + pr).to(re + j); (ai + pi).to(im + j); (ar - pr).to(re + j + h); (ai - pi).to(im + j + h);
            }
            xr = re; xi = im;
        }
    }
    static const Fft& of(int size) { static const Fft a(1024), b(2048), c(4096); return size <= 1024 ? a : size <= 2048 ? b : c; }
private:
    static constexpr int kMost = 4096; std::vector<float> turns;
};

struct BronzeBand { float hz, level, dip, swell, fall, ring, down, air; }; // Hz; dB; dB missing at the strike, and the s it takes to come; s to fall by 60 dB at first and later on; dB down where the later rate takes over; how much of the band is noise (0 all metal, 1 all noise)
struct BronzeKind { // one cymbal. Levels and times typed in by hand, set against measurements of real cymbals and drum machines
    const char* name;
    float gap, uneven;              // Hz from one mode to the next, and how unequal they are (0: all alike)
    float waver, settled, calm;     // how far the modes waver in Hz right after a hard hit and once settled, and the s in between
    float decay, splash, swell;     // what Decay, Splash time and Swell time say when it plays as written
    float stick, stickHz, stickMs;  // the stick: level, Hz, ms
    float bits, top, end;           // a sampler's grain: bits (0: none), the highest Hz, and the s after which the sound is cut (0: never)
    int bands; BronzeBand band[9];
    float melt = 0;                 // s in which its metal melts into air: it rings at the stick and leaves no note behind (0: the share stays as it is)
    float grain = 0;                // dB: fine hills and valleys in its air, a 24th of an octave apart and the same at every hit, as a plate's are. Even noise is a hiss; with them the ear hears metal, and still no note
    float rise = 0;                 // s it plays backwards first, up to its strike: a tape turned round. Below 0: s that soft mallets roll up to it, the middle first and the highs last (0: it starts with the strike)
};

struct BronzeHit { float tune = 1, decay = 1, tone = 0, air = 0, stick = 1, splash = 1, splashTime = 1, swell = 1, swellTime = 1, width = 1, soft = 0, loud = 1, roll = 0; }; // tune to swellTime: times the kind's own, but tone and air: -1..1, 0 as the kind has it; soft: 0 a full hit, 1 the softest; loud: for the stick's noise at high sample rates (Voice::fit); roll: s more on the way up to the strike; a kind that has none of its own (BronzeKind::rise) is rolled up to it with soft mallets

class BronzeBank {
public:
    static constexpr int kMost = 1472, kZones = 36, kLobe = 4, kFine = 32, kPad = 8;
    void prepare(float rate) {
        sr = rate; n = rate > 100000 ? 4096 : rate > 50000 ? 2048 : 1024; hop = n / 2; fft = &Fft::of(n); noise = noiseTable(); lobe();
        for (auto* v : {&bin, &rr, &ri, &gain, &qr, &qi, &pr, &pi, &was}) v->assign(kMost, 0.f);
        for (auto* v : {&re, &im}) v->assign(n, 0.f); arch.resize(n); for (int i = 0; i < n; ++i) arch[i] = std::sin(3.14159265f * (i + .5f) / n); for (auto& v : spec) v.assign(n / 2 + 2 * kPad + 2, 0.f); rough.assign(n / 2 + 1, 1.f); for (auto& v : acc) v.assign(n, 0.f);
        made = nullptr; pos = 0;
    }
    void start(const BronzeKind& kind, const BronzeHit& h, Rng& hit) {
        k = &kind; const float frame = hop / sr;
        if (made != &kind || madeTune != h.tune || madeWidth != h.width) build(kind, h.tune, h.width);
        const float rise = std::fabs(kind.rise) * h.decay * h.swellTime; const int way = (int)std::lround((rise + h.roll) / frame); ahead = rolls = kind.rise != 0 ? std::max(1, way) : way > 0 ? way : -1; pace = h.roll > 0 ? rise / (rise + h.roll) : 1; cut = .25f * kind.end * h.decay; end = kind.end > 0 ? kind.end * h.decay + std::max(0, ahead) * frame : 0; time = 0;
        for (int z = 0; z <= kZones; ++z) { zone[z] = zoneOf(kind, h, z); zone[z].a *= scale; zone[z].b *= scale; struck[z] = zone[z]; }
        melts = kind.melt > 0 ? std::exp(-frame / kind.melt) : 1; airy = melts < 1; for (int z = 0; z <= kZones; ++z) airy |= zone[z].air > 0;
        for (int i = 0; i < count; ++i) { const float ph = 3.14159265f * hit.next(); pr[i] = std::cos(ph); pi[i] = std::sin(ph); was[i] = 0; }
        const float bins = n / sr; waver = std::min(1.f, kind.waver * (1 - .6f * h.soft) * bins); settled = std::min(1.f, kind.settled * bins); /* past one bin the steps in next() no longer hold: sample rates under 24 kHz */ calm = std::exp(-frame / kind.calm);
        sway = .1f * (1 - h.soft); for (int g = 0; g < 4; ++g) { swayAt[g] = 3.14159265f * hit.next(); swayBy[g] = kTau * (1.7f + 1.1f * hit.next()) * frame; } // it swings on its stand
        level[0] = level[1] = 0; shake = hit.s; for (auto& v : acc) std::fill(v.begin(), v.end(), 0.f); next(); next(); pos = 0; // the frame centred on the hit, and the one after it
        if (h.stick > 0 && kind.stick > 0 && h.roll < .02f) { // the stick itself: a few ms of noise, duller when it comes down softly
            Svf f; f.tune(kind.stickHz * std::pow(h.tune, .5f) * std::exp2(-1.2f * h.soft + .4f * h.tone), .55f, sr); const float K = std::exp(-1 / (kind.stickMs * .001f * sr)); float e = kind.stick * h.stick * .8f * h.loud; if (h.roll > 0) e *= 1 - h.roll / .02f; const int m = std::min(hop, (int)(.02f * sr));
            for (int i = 0; i < m; ++i, e *= K) { const float x = f.bandpass(hit.next()) * e; acc[0][i] += x; acc[1][i] += x; }
        }
        grains();
    }
    void forget() { made = nullptr; } // for a kind that has changed under the same address
    void get(float& l, float& r) { if (pos == hop) { next(); pos = 0; grains(); } l = acc[0][pos]; r = acc[1][pos++]; }
    int left() const { return ahead >= 0 ? (ahead + 2) * hop - pos : 0; } // samples until the strike of one that is still on its way up
    bool over() const { return end > 0 && time > end + 2 * hop / sr; }

private:
    struct Zone { float a, b, ka, kb, dip, kd, metal, air; };
    static const float* lobe() { // the Hann window seen from the frequency side: 8 bins for each of kFine places a mode can have between two bins
        static const std::vector<float> t = [] { std::vector<float> v((kFine + 1) * 2 * kLobe); auto sinc = [](double x) { return std::fabs(x) < 1e-9 ? 1. : std::sin(3.14159265358979 * x) / (3.14159265358979 * x); };
            for (int f = 0; f <= kFine; ++f) for (int j = 0; j < 2 * kLobe; ++j) { const double x = j - (kLobe - 1) - (double)f / kFine; v[f * 2 * kLobe + j] = (float)((j & 1 ? -1 : 1) * (.5 * sinc(x) + .25 * sinc(x - 1) + .25 * sinc(x + 1))); } return v; }();
        return t.data();
    }
    Zone zoneOf(const BronzeKind& kind, const BronzeHit& h, int z) const { // one zone of the spectrum: its level and how it moves, read off the kind's bands
        const float f = mid[z], at = std::log2(f / h.tune), frame = hop / sr; int b = 0; while (b < kind.bands - 2 && at > std::log2(kind.band[b + 1].hz)) ++b;
        const BronzeBand &lo = kind.band[b], &hi = kind.band[b + 1]; const float x = std::clamp((at - std::log2(lo.hz)) / std::log2(hi.hz / lo.hz), 0.f, 1.f);
        auto lin = [&](float a, float c) { return a + (c - a) * x; }; auto geo = [&](float a, float c) { return a * std::pow(c / a, x); };
        const float up = std::max(0.f, std::log2(f / 800)), low = std::clamp((3200 * h.tune - f) / (1600 * h.tune), 0.f, 1.f); // how far above the splash; 1 where the splash is
        const float level = lin(lo.level, hi.level) + 3 * h.tone * std::log2(f / 2500) - 9 * h.soft * up; // a soft hit is darker, the more the higher up
        const float dip = lin(lo.dip, hi.dip) * h.swell * (1 - .8f * h.soft), down = std::pow(10.f, -lin(lo.down, hi.down) / 20), first = 1 + (h.splash - 1) * low, g = std::pow(10.f, level / 20) / (1 + down);
        const float fall = geo(lo.fall, hi.fall) * (low * h.splashTime + (1 - low) * h.decay), ring = geo(lo.ring, hi.ring) * h.decay;
        const float own = lin(lo.air, hi.air), air = std::clamp(h.air < 0 ? own * (1 + h.air) : own + (1 - own) * h.air, 0.f, 1.f); // metal and noise share the power, so the cymbal keeps its level and its shape whatever the share
        return {g * first, g * down, std::exp(-6.908f * frame / fall), std::exp(-6.908f * frame / ring), 1 - std::pow(10.f, -std::max(0.f, dip) / 20), std::exp(-frame / std::max(1e-4f, geo(lo.swell, hi.swell) * h.swellTime * (1 + .5f * h.soft))), std::sqrt(1 - air), std::sqrt(air)};
    }
    void build(const BronzeKind& kind, float tune, float width) { // what stays the same from hit to hit: the cymbal
        made = &kind; madeTune = tune; madeWidth = width; Rng m; m.s = 0x9E3779B9u ^ ((uint32_t)std::lround(kind.gap * 1000) * 2654435761u + (uint32_t)std::lround(kind.band[1].level * 77 + kind.band[2].ring * 991)); if (!m.s) m.s = 1; for (int i = 0; i < 8; ++i) m.next(); const uint32_t own = m.s;
        auto bell = [&] { return (m.next() + m.next() + m.next()) * 1.0f; }; // about normal, sigma 1
        const float hi = std::min({kind.top * std::max(1.f, tune), .46f * sr, 19500.f}), lo = std::min(std::max(120.f, kind.band[0].hz * tune), hi - 500) /* 1.0.15: however high it is tuned, some modes are left */, warp = 9000; // the modes stand a little wider apart towards the top, where the ear takes them together anyway
        const float c0 = std::log(1 + lo / warp), c1 = std::log(1 + hi / warp); float gap = kind.gap * tune / warp; count = std::clamp((int)((c1 - c0) / gap), 1, kMost); gap = (c1 - c0) / count;
        std::vector<float>& at = was; { float sum = 0; for (int i = 0; i < count; ++i) { const float u = .5f + .4999f * m.next(), step = std::sqrt(-std::log(1 - u)); at[i] = sum + .5f * step; sum += step; } for (int i = 0; i < count; ++i) at[i] *= count / sum; } // the gaps are as uneven as a plate's: modes set out like the teeth of a comb would beat together, a flutter
        const float turn = kTau * hop / sr; double power[kZones] = {}; int z = 0; const float l0 = std::log2(lo), per = kZones / (std::log2(hi) - l0); from[0] = 0;
        for (int q = 0; q <= kZones; ++q) mid[q] = std::exp2(l0 + q / per);
        for (int i = 0; i < count; ++i) {
            const float f = warp * (std::exp(c0 + gap * at[i]) - 1), wide = std::sqrt(1 + f / warp);
            for (const int up = std::min(kZones - 1, (int)((std::log2(std::max(f, lo)) - l0) * per)); z < up;) from[++z] = i;
            bin[i] = f * n / sr; rr[i] = std::cos(turn * f); ri[i] = std::sin(turn * f); gain[i] = wide * std::exp(kind.uneven * bell()); power[z] += .5 * gain[i] * gain[i];
            const float ph = 3.14159265f * width * std::clamp((f - 150) / 350, 0.f, 1.f) * m.next(), g = std::exp(.2f * width * m.next()); qr[i] = g * std::cos(ph); qi[i] = g * std::sin(ph); // the same mode, heard from the other side
        }
        while (z < kZones) from[++z] = count;
        stereo = width > .001f; const float u = 2 * kind.uneven, spread = u > .001f ? std::sinh(u) / u : 1; // the modes' power is the same in every Hz, so the noise's is too
        hiss = std::sqrt(1.5f * spread * spread * spread / (gap * warp) * sr / n); both = std::sqrt(1 - .45f * width); apart = std::sqrt(.45f * width);
        std::fill(rough.begin(), rough.end(), 1.f);
        if (kind.grain > 0) { // the hills: a level for every 24th of an octave above 60 Hz and a line from each to the next. Every third of an octave keeps its power, so they stay a grain and never whistle
            Rng g; g.s = (own ^ 0x5BD1E995u) | 1; float hill[204], relief[204]; for (auto& v : hill) v = std::exp((g.next() + g.next() + g.next()) * kind.grain * .1405f);
            for (int j = 0; j < 204; ++j) { float e = 0; const int a = std::max(0, j - 4), b = std::min(203, j + 4); for (int i = a; i <= b; ++i) e += hill[i] * hill[i]; relief[j] = std::log(hill[j] / std::sqrt(e / (b - a + 1))); }
            for (int i = 1; i <= n / 2; ++i) { const float u = std::clamp(24 * std::log2(i * sr / n / (60 * tune)), 0.f, 202.f); const int j = (int)u; rough[i] = std::exp(relief[j] + (relief[j + 1] - relief[j]) * (u - j)); }
        }
        double sum = 1e-9; BronzeHit plain; plain.tune = tune; const int frames = std::max(1, (int)(.4f * sr / hop)); // every kind is about as loud over its first .4 s as it is written
        for (int q = 0; q < kZones; ++q) { Zone w = zoneOf(kind, plain, q); for (int t = 0; t < frames; ++t) { const double e = (w.a + w.b) * (1 - w.dip); sum += e * e * power[q] / frames; w.a *= w.ka; w.b *= w.kb; w.dip *= w.kd; } }
        scale = .16f / (float)std::sqrt(sum);
    }
    void next() {
        for (auto& v : acc) { std::copy(v.begin() + hop, v.end(), v.begin()); std::fill(v.begin() + hop, v.end(), 0.f); }
        const int half = n / 2; for (auto& v : spec) std::fill(v.begin(), v.end(), 0.f);
        float *ar = spec[0].data() + kPad, *ai = spec[1].data() + kPad, *br = spec[2].data() + kPad, *bi = spec[3].data() + kPad; const float* table = lobe();
        float sw[4]; for (int g = 0; g < 4; ++g) { sw[g] = 1 + sway * std::sin(swayAt[g]); swayAt[g] += swayBy[g]; }
        const float roam = waver; waver = settled + (waver - settled) * calm; shake = shake * 1664525u + 1013904223u; const float* rnd = noise + (shake >> 8) % (kNoiseTab - kMost);
        float edge[kZones + 1]; bool rings[kZones + 1]; float wash[kZones + 1]; // how loud the modes are now at every zone's edge; in between they follow a straight line
        if (ahead >= 0) { // on the way up. Backwards: every zone where it will be as many frames after the strike. A roll: the higher, the later, and in the middle each stroke of the mallets can be heard
            const float left = ahead / (float)rolls;
            for (int z = 0; z <= kZones; ++z) { const Zone& q = struck[z]; Zone& w = zone[z];
                if (k->rise > 0) { const float at = ahead * pace; w.a = q.a * std::pow(q.ka, at); w.b = q.b * std::pow(q.kb, at); w.dip = q.dip * std::pow(q.kd, at); }
                else { const float g = std::exp2(-left * (3.5f + 1.7f * std::max(0.f, std::log2(mid[z] / 500)))) * (1 + .09f * left * (ahead % 7) * std::clamp(3 - mid[z] / 1000, 0.f, 1.f)); w.a = q.a * g; w.b = q.b * g; w.dip = q.dip; } }
            --ahead;
        }
        for (int z = 0; z <= kZones; ++z) { Zone& q = zone[z]; const float e = (q.a + q.b) * (1 - q.dip) * sw[z & 3]; edge[z] = e * q.metal; wash[z] = e * q.air; rings[z] = q.metal * (q.a + q.b) > 2e-7f; q.a *= q.ka; q.b *= q.kb; q.dip *= q.kd; if (melts < 1 && ahead < 0 && q.metal > 0) { q.metal *= melts; if (q.metal < .03f) q.metal = 0; q.air = std::sqrt(1 - q.metal * q.metal); } }
        bool rung = false; // once only the air is left, there is nothing here to turn into sound
        for (int z = 0; z < kZones; ++z) {
            const int here = from[z + 1] - from[z]; if (!here || !(rings[z] || rings[z + 1])) continue; float e = edge[z]; const float up = (edge[z + 1] - e) / here; e += .5f * up;
            for (int i = from[z]; i < from[z + 1]; ++i, e += up) {
                const float d = roam * rnd[i], x = 1.5707963f * (was[i] + d), xx = x * x, co = 1 - xx * (.5f - xx * (1 / 24.f)), si = x * (1 - xx * (1 / 6.f - xx * (1 / 120.f))); was[i] = d; // the phase follows the wavering frequency, so frames meet without a dip
                const float tr = rr[i] * co - ri[i] * si, ti = rr[i] * si + ri[i] * co; float a = pr[i] * tr - pi[i] * ti, b = pr[i] * ti + pi[i] * tr; const float g = 1.5f - .5f * (a * a + b * b); pr[i] = a *= g; pi[i] = b *= g;
                const float at = bin[i] + d; const int whole = (int)at, first = whole - (kLobe - 1); const float* h = table + 2 * kLobe * (int)((at - whole) * kFine + .5f); const float amp = first & 1 ? -e * gain[i] : e * gain[i];
                const float cr = amp * a, ci = amp * b; lay(ar + first, cr, h); lay(ai + first, ci, h); rung = true;
                if (stereo) { const float dr = cr * qr[i] - ci * qi[i], di = cr * qi[i] + ci * qr[i]; lay(br + first, dr, h); lay(bi + first, di, h); }
            }
        }
        if (rung) { turn(); for (int i = 0; i < n; ++i) { acc[0][i] += re[i]; acc[1][i] += (stereo ? im : re)[i]; } }
        if (airy) { // the air: noise in the same shape. Its frames have nothing in common, so they meet under a sine window, which keeps their power level
            for (auto& v : spec) std::fill(v.begin(), v.end(), 0.f); shake = shake * 1664525u + 1013904223u; rnd = noise + (shake >> 8) % (kNoiseTab - 4 * half);
            for (int z = 0; z < kZones; ++z) {
                const int a = std::clamp((int)(mid[z] * n / sr + .5f), 1, half), b = std::clamp((int)(mid[z + 1] * n / sr + .5f), 1, half); if (a == b) continue; float e = hiss * wash[z]; const float up = (hiss * wash[z + 1] - e) / (b - a); e += .5f * up;
                for (int i = a; i < b; ++i, e += up) { const float *r = rnd + 4 * i, w = e * rough[i]; ar[i] = w * r[0]; ai[i] = w * r[1]; if (stereo) { const float x = w * apart * r[2], y = w * apart * r[3]; br[i] = both * ar[i] - x; bi[i] = both * ai[i] - y; ar[i] = both * ar[i] + x; ai[i] = both * ai[i] + y; } }
            }
            turn(); for (int i = 0; i < n; ++i) { acc[0][i] += arch[i] * re[i]; acc[1][i] += arch[i] * (stereo ? im : re)[i]; }
        }
    }
    static void lay(float* bins, float level, const float* lobe) { const Four g(level); for (int j = 0; j < 2 * kLobe; j += 4) (Four::from(bins + j) + g * Four::from(lobe + j)).to(bins + j); }
    void turn() { // both sides in one inverse FFT: left comes out as its real part, right as its imaginary one
        const int half = n / 2; const float *ar = spec[0].data() + kPad, *ai = spec[1].data() + kPad, *br = spec[2].data() + kPad, *bi = spec[3].data() + kPad;
        re[0] = im[0] = re[half] = im[half] = 0;
        if (stereo) for (int i = 1; i < half; ++i) { re[i] = .5f * (ar[i] - bi[i]); im[i] = .5f * (ai[i] + br[i]); re[n - i] = .5f * (ar[i] + bi[i]); im[n - i] = .5f * (br[i] - ai[i]); }
        else { std::copy(ar + 1, ar + half, re.begin() + 1); std::copy(ai + 1, ai + half, im.begin() + 1); std::fill(re.begin() + half, re.end(), 0.f); std::fill(im.begin() + half, im.end(), 0.f); }
        fft->inverse(re.data(), im.data());
    }
    void grains() { // the hop about to be heard, through the sampler: few bits, which follow the level as they did there, and the end of its chip
        if (k->bits > 0) { const float steps = std::exp2(k->bits - 1), fall = std::exp(-1 / (.03f * sr));
            for (int c = 0; c < 2; ++c) { float lv = level[c]; for (int i = 0; i < hop; ++i) { float& x = acc[c][i]; lv = std::max(std::fabs(x), lv * fall); const float g = steps / std::max(lv, 1e-6f); x = std::round(x * g) / g; } level[c] = lv; } }
        if (end > 0) for (int i = 0; i < hop; ++i) { const float t = time + i / sr, g = std::clamp((end - t) / cut, 0.f, 1.f); acc[0][i] *= g; acc[1][i] *= g; }
        time += hop / sr;
    }
    const BronzeKind *k = nullptr, *made = nullptr; float madeTune = 0, madeWidth = 0, hiss = 0, both = 1, apart = 0, sr = 44100, scale = 1, waver = 0, settled = 0, calm = 1, melts = 1, sway = 0, swayAt[4] = {}, swayBy[4] = {}, mid[kZones + 1] = {}, level[2] = {}, end = 0, cut = 1, time = 0;
    int n = 1024, hop = 512, pos = 0, count = 0, ahead = -1, rolls = -1, from[kZones + 1] = {}; float pace = 1; bool stereo = false, airy = false; uint32_t shake = 1; const Fft* fft = nullptr; const float* noise = nullptr; Zone zone[kZones + 1] = {}, struck[kZones + 1] = {};
    std::vector<float> bin, rr, ri, gain, qr, qi, pr, pi, was, re, im, arch, rough, spec[4], acc[2]; // one entry a mode; then one a bin or a sample
};

enum { clash, ring, roll };
inline const BronzeKind kBronzes[] = {
    {"Clash pair", 12.25f, .4f, 14, 6, .35f, 3.4f, .3f, .05f, .062f, 6000, 3.4f, 0, 18500, 0, 8, {
        {250, -10, 6.5f, .037f, .39f, 2.5f, 20, .66f}, {500, -9.5f, 10.5f, .04f, .54f, 3.1f, 18, .66f}, {1000, -8.5f, 16.5f, .043f, 1.01f, 4.4f, 15.5f, .66f}, {1700, -9, 20, .051f, 1.16f, 4.5f, 17, .66f},
        {3000, -6.5f, 22, .062f, 2.45f, 5, 16.5f, .66f}, {5500, -9, 21, .057f, 2.53f, 5.6f, 17, .66f}, {9000, -10.5f, 20, .042f, 1.34f, 4.6f, 19, .66f}, {16000, -10.5f, 19, .035f, 1.07f, 4.2f, 20, .66f}}, .4f, 5.1f},
    {"Endless air", 12.8f, .36f, 14, 6, .35f, 6.5f, .24f, .2f, .083f, 7000, 1.1f, 0, 18500, 0, 8, {
        {265, -30, 0, .235f, .25f, 4.3f, 30, .87f}, {530, -19.5f, 0, .235f, .19f, 5.9f, 30, .87f}, {1059, -11.5f, 0, .235f, .18f, 2.5f, 30, .87f}, {1801, -12.5f, 0, .235f, .22f, 4.8f, 30, .87f},
        {3178, -10, 9, .218f, .87f, 5, 19, .87f}, {5827, -8, 14.5f, .205f, 1.27f, 6.7f, 7, .87f}, {9535, -9.5f, 16.5f, .189f, 1.55f, 6.6f, 3.5f, .87f}, {16951, -13, 16.5f, .182f, 1.62f, 5.8f, 3.5f, .87f}}, .41f, 5.6f},
    {"Soft roll", 12.05f, .7f, 9, 3, .35f, 5, .5f, .05f, 0, 3000, 2.1f, 0, 17000, 0, 8, {
        {250, -12.5f, 1.5f, .246f, 1.6f, 9.3f, 1.5f, .5f}, {500, -13, 1.5f, .246f, 1.6f, 9.6f, 1, .5f}, {1000, -15, 2, .25f, 1.48f, 9, 2, .5f}, {1700, -14, 3, .25f, 1.47f, 8.5f, 2, .5f},
        {3000, -8.5f, 3, .234f, 2.03f, 10, 0, .5f}, {5500, -11, 4.5f, .218f, 2.02f, 7.4f, .5f, .5f}, {9000, -19, 4.5f, .205f, 1.69f, 4.8f, 1.5f, .5f}, {16000, -27.5f, 4, .202f, 1.62f, 4.4f, 2, .5f}}, .5f, 6.5f, -1.1f}};

} // namespace vaskikas::dsp::bronze
