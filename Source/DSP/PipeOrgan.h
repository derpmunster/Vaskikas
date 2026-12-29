/*
  ==============================================================================
    Vaskikas - PipeOrgan.h

    A pipe organ: thirteen stops for the hands and three for the feet. Every
    pipe that sounds is a sound of its own, with its own start, its own small
    mistuning and its own place in the case, drawn overtone by overtone after
    pipes of recorded organs (OrganTones.h). All of them live on one wind: a
    full chord makes it sag, the bellows answer, the tremulant shakes it.

    As on the real thing a key is either down or not: how hard it is struck
    changes nothing. The swell box does the soft and the loud, and it takes the
    treble first.
  ==============================================================================
*/
#pragma once

#include "Four.h"
#include "OrganTones.h"
#include "PerNoteVoice.h"
#include "StagePlaces.h"
#include <cstring>
#include <memory>

namespace vaskikas::dsp
{

/** What a stop is made of. foot: 8 sounds as written, 4 an octave higher. The three of the feet play on the keys below the split. */
struct OrganStop
{
    const char* id; const char* name; const char* about; const std::int8_t* tone; float foot; int family;      // 0 flute, 1 principal, 2 strings, 3 reed
    float db;                                        // how loud, against Principal 8'
    float speaks;                                    // how long it takes to speak, against the others
    float chiff;                                     // dB: how much the overtones come before the tone
    float tilt;                                      // dB an octave of overtones
    bool  pedal;
};
inline constexpr int kOrganStops = 16;
inline const OrganStop* organStops() noexcept
{
    using namespace organtone;
    static const OrganStop all[kOrganStops]
    {
        { "Bourdon16",   "Bourdon 16'",       "Stopped wood, an octave under the keys",          bourdon,    16.0f,      0, -3.0f, 1.2f, 6.0f,  0.0f, false },
        { "Principal8",  "Principal 8'",      "The organ's own voice",                           montre,     8.0f,       1,  0.0f, 1.0f, 6.0f,  1.0f, false },
        { "Flute8",      "Flute 8'",          "Round and quiet",                                 flute,      8.0f,       0, -2.5f, 1.0f, 5.0f,  0.0f, false },
        { "Gedackt8",    "Gedackt 8'",        "Stopped, with a clear start to every note",       gedackt,    8.0f,       0, -3.0f, 0.7f, 7.5f, 0.0f, false },
        { "Gamba8",      "Gamba 8'",          "Narrow pipes that sound of strings",              gamba,      8.0f,       2, -6.0f, 1.8f, 5.0f,  0.5f, false },
        { "Celeste8",    "Voix Celeste 8'",   "Two soft ranks, one a little sharp",              salicional, 8.0f,       2, -8.0f, 1.8f, 3.0f,  0.0f, false },
        { "Octave4",     "Octave 4'",         "The principal, an octave up",                     prestant,   4.0f,       1, -3.5f, 1.0f, 6.0f,  0.5f, false },
        { "Flute4",      "Flute 4'",          "The flute, an octave up",                         flute,      4.0f,       0, -5.0f, 0.9f, 6.0f,  0.0f, false },
        { "Quint",       "Quint 2 2/3'",      "A twelfth over the key",                          prestant,   8.0f/3.0f,  1, -8.0f, 1.0f, 5.0f,  0.0f, false },
        { "Octave2",     "Octave 2'",         "Two octaves up",                                  octave,     2.0f,       1, -7.0f, 1.0f, 7.0f,  0.0f, false },
        { "Mixture",     "Mixture IV",        "Four small pipes to a key: the crown of the full organ", octave, 1.0f,     1, -9.0f, 1.0f, 6.0f,  0.0f, false },
        { "Trumpet8",    "Trumpet 8'",        "Brass tongues in tall bells",                     trumpet,    8.0f,       3, -0.5f, 0.8f, 0.0f,  1.5f, false },
        { "Oboe8",       "Oboe 8'",           "A small reed, for a tune",                        trumpet,    8.0f,       3, -7.0f, 0.8f, 0.0f, -3.5f, false },
        { "Subbass16",   "Pedal Subbass 16'", "The ground under the hands",                      bourdon,    16.0f,      0,  1.0f, 1.2f, 5.0f,  0.0f, true  },
        { "Open32",      "Pedal Open 32'",    "Two octaves under the keys: felt more than heard", montre,    32.0f,      1,  1.0f, 1.0f, 3.0f, -2.0f, true  },
        { "Trombone16",  "Pedal Trombone 16'", "The big reed",                                   trumpet,    16.0f,      3,  1.0f, 0.8f, 0.0f,  0.5f, true  },
    };
    return all;
}

struct OrganParams
{
    std::array<float, kOrganStops> stops { 0.0f, 1.0f, 0.0f, 0.8f, 0.0f, 0.0f, 0.7f };
    int   split = 48;                    // keys under it have the pedal's pipes too (0: none has)
    float swell = 1.0f;                  // 1 the box is open
    float tremulant = 0.0f, tremRate = 5.2f;
    float wind = 0.35f;                  // 0 steady .. 1 old bellows
    float chiff = 0.5f;                  // how clearly the pipes start
    float mistuned = 0.4f;               // how far each pipe is from where the tuner wanted it
    float air = 0.4f;                    // the breath in the pipes
    float speech = 0.5f;                 // 0 at once .. 1 slowly
    float bright = 0.5f, stage = 0.5f, tune = 0.0f, blow = 0.0f;
    bool  strikes = false;               // cinematic hits (Hits.h): the wind stands behind every pipe, and they speak at once
    FilterSetting filter;                // Cutoff and Type (a key of an organ has no velocity)
};

class PipeOrgan
{
public:
    static constexpr int kKeysDown = 24, kPipes = 288, kPlaces = 7, kOver = organtone::kOvertones;

    void prepare (double sampleRate)
    {
        sr = (float) sampleRate; block = sampleRate < 50000.0 ? 32 : 64; dt = (float) block / sr;
        if (pipes == nullptr) { pipes = std::make_unique<std::array<Pipe, kPipes>>(); }
        size_t ring = 1; while (ring < (size_t) (0.2f * sr) + 64) ring *= 2;
        for (auto& p : places) p.prepare (ring);
        mask = ring - 1; duller = 1.0f - std::exp (-6.2831853f * 3800.0f / sr); stoodFor = -1; rng.setSeed (0x0A6Bu);
        for (int k = 0; k < kOver; ++k) { const float a = 6.2831853f * hash (k * 7 + 3) * 0.2f; turnC[k] = std::cos (a); turnS[k] = std::sin (a); }
        reset();
    }
    void reset() noexcept
    {
        for (auto& p : *pipes) { p.live = false; p.key = -1; }
        for (auto& k : keys) k = {};
        for (auto& p : places) p.clear();
        pressure = 1.0f; moving = 0.0f; have = 0; tail = 0; tremPhase = 0.0f; tremNow = 0.0f; swellNow = -1.0f; boxNow = 0.0f; quiet = -1.0f; ages = 0; air1.fill (0.0f); air2.fill (0.0f); air3.fill (0.0f); air4.fill (0.0f);
    }
    void setParameters (const OrganParams& p) noexcept { want = p; }

    void noteOn (NoteKey id, int note, const NoteExpression& e) noexcept
    {
        noteOff (id);
        int at = -1;
        for (int i = 0; i < kKeysDown; ++i) if (! keys[(size_t) i].used) { at = i; break; }
        if (at < 0) { at = 0; for (int i = 1; i < kKeysDown; ++i) if (keys[(size_t) i].held < keys[(size_t) at].held || (keys[(size_t) i].held == keys[(size_t) at].held && keys[(size_t) i].age < keys[(size_t) at].age)) at = i; cutKey (at); }
        auto& k = keys[(size_t) at]; k = {}; k.used = k.held = true; k.id = id; k.note = note; k.age = ++ages; k.expression = e; k.volume = e.volume * e.part; k.bend = e.pitchBendSemis;
        for (int s = 0; s < kOrganStops; ++s) if (want.stops[(size_t) s] > 0.001f) pull (at, s);
    }
    void noteOff (NoteKey id) noexcept { for (auto& k : keys) if (k.used && k.held && k.id == id) k.held = false; }
    void allNotesOff() noexcept { for (auto& k : keys) k.held = false; }
    template <typename Fn> void forKey (NoteKey id, Fn&& fn) noexcept { for (auto& k : keys) if (k.used && k.held && k.id == id) fn (k.expression); }
    void filterWith (NoteKey id, float octaves, float envelope) noexcept { for (auto& k : keys) if (k.used && k.id == id) { k.octaves = octaves; k.envelope = envelope; } }
    bool isKeyAlive (NoteKey id) const noexcept { for (auto& k : keys) if (k.used && k.id == id) return true; return false; }
    bool isActive() const noexcept { return tail > 0 || anyone(); }
    int  countPipes() const noexcept { int n = 0; for (auto& p : *pipes) if (p.live) ++n; return n; }
    float getPressure() const noexcept { return pressure; }
    /** What the wind does to every flue pipe: dB and semitones. */
    float getLoudness() const noexcept { return 20.0f * std::log10 (std::max (0.1f, 1.0f + 1.1f * strainNow)); }
    float getSway() const noexcept { return 1.3f * strainNow; }

    /** Adds n samples. */
    void render (float* outL, float* outR, int n) noexcept
    {
        int done = 0;
        while (done < n)
        {
            if (have == 0) { make(); have = block; }
            const int m = std::min (n - done, have), from = block - have;
            for (int i = 0; i < m; ++i) { outL[done + i] += left[from + i]; outR[done + i] += right[from + i]; }
            done += m; have -= m;
        }
    }

private:
    struct Key { bool used = false, held = false; NoteKey id = kInvalidNoteKey; int note = 60; uint64_t age = 0; NoteExpression expression; float volume = 1.0f, bend = 0.0f; std::array<bool, kOrganStops> has {}; OvertoneFilter filter; bool filtered = false; float octaves = 0.0f, envelope = 0.0f, envelopeNow = 0.0f; };
    struct Pipe
    {
        bool live = false, ending = false; int key = -1, stop = 0, place = 0, over = 0, before = 0; float pitch = 60.0f, off = 0.0f, gain = 1.0f, since = 0.0f, wait = 0.0f, eats = 0.1f, phase = 0.0f, lastDp = 0.0f;
        float first = 0.0f, rest = 0.0f, firstTo = 0.0f, restTo = 0.0f, early = 0.0f, stopNow = 0.0f, riseFirst = 0.02f, riseRest = 0.01f, fallFirst = 0.02f, noisy = 0.0f, chiffFor = 0.03f, vol = 1.0f, bent = 0.0f; OvertoneFilter kept; bool filtered = false;      // (the filter of its key, for a pipe whose key has been taken away)
        alignas (16) float tone[kOver] {}, amp[kOver] {};
    };

    static float hash (int k) noexcept { const float v = std::sin ((float) k * 12.9898f + 78.233f) * 43758.547f; return v - std::floor (v); }     // 0 .. 1, always the same for a pipe
    static float hash2 (int k) noexcept { return 2.0f * hash (k) - 1.0f; }
    bool anyone() const noexcept { for (auto& p : *pipes) if (p.live) return true; for (auto& k : keys) if (k.used) return true; return false; }
    void cutKey (int at) noexcept { for (auto& p : *pipes) if (p.live && p.key == at) { p.key = -1; p.ending = true; p.kept = keys[(size_t) at].filter; p.filtered = keys[(size_t) at].filtered; } }

    /** The pipes of one stop for one key. */
    void pull (int at, int s) noexcept
    {
        auto& k = keys[(size_t) at]; const auto& stop = organStops()[s];
        if (k.has[(size_t) s] || (stop.pedal && k.note >= want.split)) return;
        k.has[(size_t) s] = true;
        if (! std::strcmp (stop.id, "Mixture"))
        {
            // A mixture begins again lower where its pipes would get too small: four octaves and fifths over the key.
            static constexpr float ranks[4][4] { { 24.0f, 31.02f, 36.0f, 43.02f }, { 19.02f, 24.0f, 31.02f, 36.0f }, { 12.0f, 19.02f, 24.0f, 31.02f }, { 7.02f, 12.0f, 19.02f, 24.0f } };
            const int row = k.note < 48 ? 0 : k.note < 62 ? 1 : k.note < 76 ? 2 : 3;
            for (int r = 0; r < 4; ++r) speak (at, s, (float) k.note + ranks[row][r], r, r == 3 ? -2.0f : 0.0f);
        }
        else
        {
            const float up = 12.0f * std::log2 (8.0f / stop.foot); speak (at, s, (float) k.note + up, 0, 0.0f);
            if (! std::strcmp (stop.id, "Celeste8")) speak (at, s, (float) k.note + up + 0.01f * std::max (3.0f, 9.0f - 0.07f * (float) (k.note - 48)), 1, -1.0f);
        }
    }
    void speak (int at, int s, float pitch, int rank, float db) noexcept
    {
        if (pitch > 129.0f) return;
        Pipe* p = nullptr; for (auto& x : *pipes) if (! x.live) { p = &x; break; }
        if (p == nullptr) { for (auto& x : *pipes) if (x.ending && (p == nullptr || x.first < p->first)) p = &x; if (p == nullptr) return; }
        const auto& stop = organStops()[s]; const int who = s * 1021 + rank * 131 + (int) std::lround (pitch * 1.0f);
        *p = {}; p->live = true; p->key = at; p->stop = s; p->pitch = pitch; const float hz = midiNoteToHz (pitch), period = 1.0f / hz;
        p->off = hash2 (who) + 0.6f * hash2 (who + 5);                                      // (cents, times Mistuned)
        p->gain = dbToGain (stop.db + db + 1.8f * hash2 (who + 11));
        // The tone, from the table: its own small differences are always the same.
        const float row = clampf ((pitch - (float) organtone::kLowest) / 12.0f, 0.0f, (float) (organtone::kRows - 1) - 0.001f); const int i = (int) row; const float f = row - (float) i;
        const std::int8_t* t = stop.tone + i * kOver; int over = 0; const int most = std::min (kOver, (int) (std::min (0.45f * sr, 17000.0f) / hz));
        for (int h = 0; h < most; ++h)
        {
            const float a = (1.0f - f) * (float) t[h] + f * (float) t[h + kOver], tilted = a + stop.tilt * std::log2 ((float) h + 1.0f) + (h > 0 ? 4.2f * hash2 (who * 3 + h) : 0.0f);
            p->tone[h] = tilted < -66.0f ? 0.0f : dbToGain (tilted); if (p->tone[h] > 0.0f) over = h + 1;
        }
        p->over = std::max (1, over);
        // How it starts: the higher overtones first, over their level; then the tone. Big pipes take their time.
        const float slow = stop.speaks * (0.35f + 1.3f * want.speech) * (want.strikes ? 0.35f : 1.0f), few = 1.0f + 0.25f * hash2 (who + 17);
        p->riseFirst = slow * few * (stop.family == 3 ? 0.006f + 2.5f * period : 0.005f + 4.5f * period); p->riseRest = (stop.family == 3 ? 1.15f : stop.family == 2 ? 0.9f : 0.4f) * p->riseFirst; p->chiffFor = 0.012f + 7.0f * period;
        p->early = dbToGain (stop.chiff * 2.0f * want.chiff * (0.8f + 0.4f * hash (who + 23))) - 1.0f; p->fallFirst = 0.006f + 3.0f * period;
        p->noisy = stop.family == 3 ? 0.35f : stop.family == 2 ? 1.2f : 1.0f;
        p->wait = 0.004f + (want.chiff > 0.6f ? 0.022f : 0.010f) * hash (who + 29) + std::min (0.012f, 0.6f * period); p->phase = rng.nextUnipolar(); if (want.strikes) p->wait = 0.004f * hash (who + 29);
        // Its place: the pipes of a rank stand to the left and to the right in turns, the big ones outside.
        const float outside = clampf ((84.0f - pitch) / 60.0f, 0.1f, 1.0f), side = ((int) std::lround (pitch) & 1) ? 1.0f : -1.0f;
        p->place = std::clamp ((int) std::lround (3.0f * side * outside + 0.8f * hash2 (s * 37 + 2)) + kPlaces / 2, 0, kPlaces - 1);
        p->eats = std::min (0.9f, 0.16f * std::exp2 ((60.0f - pitch) / 16.0f)) * dbToGain (0.5f * stop.db);
    }

    void make() noexcept
    {
        std::fill (left, left + block, 0.0f); std::fill (right, right + block, 0.0f);
        const bool playing = anyone(); if (playing) tail = (int) (0.4f * sr / (float) block); else if (tail > 0) --tail;
        if (! playing && tail == 0) { pressure = 1.0f; moving = 0.0f; return; }
        stand();
        const float near = 1.0f - std::exp (-dt / 0.015f);
        // The wind: what the pipes take makes it sag, and the bellows swing back.
        float eaten = 0.0f; for (auto& p : *pipes) if (p.live && ! p.ending && p.wait <= 0.0f) eaten += p.eats * p.stopNow;
        const float meant = 1.0f - want.wind * 0.16f * eaten / (eaten + 2.5f), w0 = 6.2831853f * 2.4f;
        moving += dt * (w0 * w0 * (meant - pressure) - 2.0f * 0.32f * w0 * moving); pressure += dt * moving;
        tremPhase += dt * want.tremRate; tremPhase -= std::floor (tremPhase); tremNow += (want.tremulant - tremNow) * near * 0.2f;
        const float sn = std::sin (6.2831853f * tremPhase), shaken = 0.11f * tremNow * (sn + 0.18f * std::sin (12.5663706f * tremPhase + 0.7f));
        breeze += (rng.nextBipolar() - breeze) * std::min (1.0f, dt * 9.0f);
        const float now = clampf (pressure + shaken + 0.012f * want.wind * breeze, 0.5f, 1.3f), strain = now - 1.0f; strainNow = strain;
        // How much of the whole organ is drawn: a full one is louder, but it does not have to break anything.
        float drawn = 0.0f; for (int s = 0; s < kOrganStops; ++s) drawn += want.stops[(size_t) s] * want.stops[(size_t) s] * dbToGain (2.0f * organStops()[s].db);
        const float q = std::pow (std::max (drawn, 0.3f), -0.32f); quiet = quiet < 0.0f ? q : quiet + (q - quiet) * near;
        swellNow = swellNow < 0.0f ? want.swell : swellNow + (want.swell - swellNow) * near * 0.5f; float ask = 0.0f; int down = 0; for (auto& k : keys) if (k.used && k.held) { ask += k.expression.swell; ++down; }      // (a phrase that swells moves the pedal: 15 dB is the whole way)
        if (down > 0) boxNow += (clampf (ask / (-15.0f * (float) down), 0.0f, 1.0f) - boxNow) * near * 0.3f;
        const float shut = 1.0f - swellNow * (1.0f - 0.9f * boxNow);
        const float bright = 9.0f * (want.bright - 0.5f), blow = dbToGain (want.blow);
        for (int i = 0; i < kKeysDown; ++i)
        {
            auto& k = keys[(size_t) i]; if (! k.used) continue;
            k.volume += (k.expression.volume * k.expression.part - k.volume) * near; k.bend += (k.expression.pitchBendSemis - k.bend) * near;
            k.envelopeNow += (k.envelope - k.envelopeNow) * std::min (1.0f, near * 2.0f);
            k.filtered = k.filter.set (want.filter, { k.octaves, k.envelopeNow, 1.0f, (float) k.note + k.bend }, sr, dt);
            if (k.held) for (int s = 0; s < kOrganStops; ++s) if (want.stops[(size_t) s] > 0.001f) pull (i, s);          // (a stop that is drawn while the key is down)
        }
        bool used[kPlaces] {}; std::array<bool, kKeysDown> alive {}; float mono[kPlaces][64], breath[kPlaces][2] {};
        const float airy = want.air * want.air * 0.075f;
        // (With clear starts asked for, the start of a pipe gets past closed shutters: without it, soft voices that play together grow out of nothing, as a synth with a slow filter does.)
        const float past = clampf ((want.chiff - 0.6f) * 6.0f, 0.0f, 1.0f);
        for (auto& p : *pipes)
        {
            if (! p.live) continue;
            if (p.key >= 0) { const auto& k = keys[(size_t) p.key]; if (! k.held) p.ending = true; else alive[(size_t) p.key] = true; p.vol = k.volume; p.bent = k.bend; }
            if (p.wait > 0.0f) { p.wait -= dt; if (p.ending) { p.live = false; } continue; }
            const auto& stop = organStops()[p.stop]; const float drawnTo = p.ending ? p.stopNow : want.stops[(size_t) p.stop];
            p.stopNow = p.since <= 0.0f ? drawnTo : p.stopNow + (drawnTo - p.stopNow) * near;
            if (! p.ending && p.stopNow < 0.0008f && p.key >= 0) { p.live = false; keys[(size_t) p.key].has[(size_t) p.stop] = false; continue; }
            p.since += dt;
            // (each level follows one that follows the key: air does not begin or stop with a corner, which would be heard as a click)
            const float to = p.ending ? 0.0f : 1.0f, tFirst = p.ending ? 0.65f * p.fallFirst : 0.6f * p.riseFirst, tRest = p.ending ? 0.4f * p.fallFirst : 0.6f * p.riseRest;
            const float qf = 1.0f - std::exp (-dt / tFirst), qr = 1.0f - std::exp (-dt / tRest);
            p.firstTo += (to - p.firstTo) * qf; p.restTo += (to - p.restTo) * qr; p.first += (p.firstTo - p.first) * qf; p.rest += (p.restTo - p.rest) * qr;
            if (p.ending) p.early *= std::exp (-dt / 0.004f);
            if (p.ending && p.first < 0.0006f && p.firstTo < 0.0006f) { p.live = false; continue; }
            const bool reed = stop.family == 3;
            const float cents = p.off * want.mistuned * 5.0f + strain * (reed ? 35.0f : 130.0f) - (reed ? 0.0f : 22.0f * std::exp (-p.since / (0.5f * p.riseFirst + 0.004f)));
            const float hz = midiNoteToHz (p.pitch + p.bent + want.tune + 0.01f * cents), dp = hz / sr;
            const float level = 0.24f * quiet * blow * p.gain * p.stopNow * p.vol * std::max (0.0f, 1.0f + (reed ? 1.6f : 1.1f) * strain), over = 1.0f + p.early * std::exp (-p.since / p.chiffFor);
            alignas (16) float next[kOver] {}; const int count = std::min (p.over, (int) (0.46f / dp));
            const float closed = p.ending || past <= 0.0f ? shut : shut * (1.0f - 0.75f * past * std::exp (-p.since / (1.6f * p.chiffFor)));
            for (int h = 0; h < count; ++h)
            {
                const float oct = kOct[h]; float a = p.tone[h] * (h == 0 ? p.first : p.rest * over);
                if (closed > 0.001f || std::abs (bright) > 0.01f || std::abs (strain) > 0.001f)
                    a *= std::exp (0.115129f * (oct * (bright + 24.0f * strain) - closed * (5.0f + 4.2f * std::max (0.0f, std::log2 (hz * (float) (h + 1) * (1.0f / 160.0f))))));
                next[h] = level * a;
            }
            const OvertoneFilter* filter = p.key >= 0 ? (keys[(size_t) p.key].filtered ? &keys[(size_t) p.key].filter : nullptr) : p.filtered ? &p.kept : nullptr; const float lift = filter != nullptr ? filter->lift() : 1.0f;
            if (filter != nullptr) { alignas (16) float lets[kOver]; filter->gains (hz, count, lets); for (int h = 0; h < count; ++h) next[h] *= lift * lets[h]; }
            if (! used[p.place]) { used[p.place] = true; std::fill (mono[p.place], mono[p.place] + block, 0.0f); }
            draw (p, dp, next, count, mono[p.place]);
            const float puff = 0.4f * level * p.noisy * (airy * p.first + (p.ending ? 0.0f : 0.35f * want.chiff * std::exp (-p.since / (0.7f * p.chiffFor)))) * (1.0f - 0.9f * closed) * (filter != nullptr ? lift * filter->gain (hz < 700.0f ? 1100.0f : 3600.0f) : 1.0f);
            breath[p.place][hz < 700.0f ? 0 : 1] += puff * puff;
        }
        for (int i = 0; i < kKeysDown; ++i) if (keys[(size_t) i].used && ! alive[(size_t) i] && ! keys[(size_t) i].held)
        {
            bool still = false; for (auto& p : *pipes) still = still || (p.live && p.key == i);
            if (! still) keys[(size_t) i].used = false;
        }
        // The breath of the pipes: two bands of noise at every place.
        for (int p = 0; p < kPlaces; ++p) for (int b = 0; b < 2; ++b)
        {
            const size_t z = (size_t) (2 * p + b); const float to = std::sqrt (breath[p][b]) * (b == 0 ? 2.6f : 1.9f); float g = airNow[z]; if (to < 1.0e-7f && g < 1.0e-7f) { airNow[z] = 0.0f; continue; }
            if (! used[p]) { used[p] = true; std::fill (mono[p], mono[p] + block, 0.0f); }
            const float step = (to - g) / (float) block, c = std::tan (3.14159265f * (b == 0 ? 1100.0f : 3600.0f) / sr), d = 1.1f, a1 = 1.0f / (1.0f + c * (c + d)), soft = 1.0f - std::exp (-6.2831853f * (b == 0 ? 1700.0f : 5200.0f) / sr); float& s1 = air1[z]; float& s2 = air2[z]; float& t1 = air3[z]; float& t2 = air4[z];
            for (int i = 0; i < block; ++i) { g += step; const float v = rng.nextBipolar(), mid = a1 * (s1 + c * (v - s2)), low = s2 + c * mid; s1 = 2.0f * mid - s1; s2 = 2.0f * low - s2; t1 += (1.2f * d * mid - t1) * soft; t2 += (t1 - t2) * soft; mono[p][i] += g * t2; }
            airNow[z] = to;
        }
        const float wet = std::sqrt (clampf (want.stage, 0.0f, 1.0f)), dry = 1.0f - 0.85f * wet;
        for (int p = 0; p < kPlaces; ++p)
        {
            if (! used[p]) { std::fill (mono[p], mono[p] + block, 0.0f); }
            else { float gl, gr; equalPowerPan (0.26f * (float) (p - kPlaces / 2), gl, gr); for (int i = 0; i < block; ++i) { left[i] += dry * gl * mono[p][i]; right[i] += dry * gr * mono[p][i]; } }
            for (int i = 0; i < block; i += kControlBlock)
            {
                float wl[kControlBlock] {}, wr[kControlBlock] {}; places[(size_t) p].process (mono[p] + i, duller, mask, written + (size_t) i, wl, wr, kControlBlock);
                for (int k = 0; k < kControlBlock; ++k) { left[i + k] += wet * wl[k]; right[i + k] += wet * wr[k]; }
            }
        }
        written += (size_t) block;
    }

    /** One pipe: its overtones turn as many times as fast as the first. */
    void draw (Pipe& p, float dp, const float* next, int count, float* out) noexcept
    {
        const float mean = p.lastDp > 0.0f ? 0.5f * (p.lastDp + dp) : dp, a = 6.2831853f * p.phase, w = 6.2831853f * mean; const int groups = (std::max (count, p.before) + 3) / 4;
        alignas (16) float c[kOver], s[kOver], wc[kOver], ws[kOver]; powers (std::cos (a), std::sin (a), c, s, 4 * groups); powers (std::cos (w), std::sin (w), wc, ws, 4 * groups);
        for (int k = 0; k < 4 * groups; ++k) { const float t = c[k] * turnC[k] - s[k] * turnS[k]; s[k] = s[k] * turnC[k] + c[k] * turnS[k]; c[k] = t; }
        const Four per (1.0f / (float) block); Four sum[64];
        for (int g = 0; g < groups; ++g)
        {
            Four co = Four::from (c + 4 * g), si = Four::from (s + 4 * g), am = Four::from (p.amp + 4 * g); const Four tc = Four::from (wc + 4 * g), ts = Four::from (ws + 4 * g), step = (Four::from (next + 4 * g) - am) * per;
            for (int n = 0; n < block; ++n) { am = am + step; sum[n] = g == 0 ? am * si : sum[n] + am * si; const Four t = co * tc - si * ts; si = si * tc + co * ts; co = t; }
        }
        for (int n = 0; n < block; ++n) out[n] += sum[n].sum();
        for (int k = 0; k < 4 * groups; ++k) p.amp[k] = next[k];
        p.phase += mean * (float) block; p.phase -= std::floor (p.phase); p.lastDp = dp; p.before = count;
    }
    static void powers (float c1, float s1, float* c, float* s, int n) noexcept
    {
        c[0] = c1; s[0] = s1; for (int k = 1; k < n; ++k) { c[k] = c[k - 1] * c1 - s[k - 1] * s1; s[k] = s[k - 1] * c1 + c[k - 1] * s1; }
    }

    void stand() noexcept
    {
        const int depth = (int) std::lround (20.0f * want.stage); if (depth == stoodFor) return;
        stoodFor = depth; const StagePlace::Hall church { -9.0f, 9.0f, 26.0f, 13.0f, { 1.0f, 0.7f, 0.7f, 0.6f, 0.6f, 0.45f, 0.45f, 0.4f } };
        float heard[2] {}; const float y = 4.0f + 10.0f * want.stage;
        for (int p = 0; p < kPlaces; ++p) places[(size_t) p].stand (1.5f * (float) (p - kPlaces / 2), y, 0.7f, church, sr, 1.0f, heard);
        const float even = 0.5f * (heard[0] + heard[1]);
        for (auto& p : places) for (int side = 0; side < 2; ++side) p.louder (side, std::sqrt (even / heard[side]) * 0.7071f);
    }

    static constexpr float kOct[kOver] { 0.0f, 1.0f, 1.585f, 2.0f, 2.322f, 2.585f, 2.807f, 3.0f, 3.17f, 3.322f, 3.459f, 3.585f, 3.7f, 3.807f, 3.907f, 4.0f, 4.087f, 4.17f, 4.248f, 4.322f, 4.392f, 4.459f, 4.524f, 4.585f };
    std::unique_ptr<std::array<Pipe, kPipes>> pipes; std::array<Key, kKeysDown> keys; std::array<StagePlace, kPlaces> places; OrganParams want; Random rng;
    std::array<float, 2 * kPlaces> air1 {}, air2 {}, air3 {}, air4 {}, airNow {};
    float sr = 48000.0f, dt = 0.001f, duller = 0.3f, pressure = 1.0f, moving = 0.0f, tremPhase = 0.0f, tremNow = 0.0f, strainNow = 0.0f, breeze = 0.0f, swellNow = -1.0f, boxNow = 0.0f, quiet = -1.0f, turnC[kOver] {}, turnS[kOver] {};
    int block = 32, have = 0, tail = 0, stoodFor = -1; size_t mask = 0, written = 0; uint64_t ages = 0;
    float left[64] {}, right[64] {};
};

} // namespace vaskikas::dsp
