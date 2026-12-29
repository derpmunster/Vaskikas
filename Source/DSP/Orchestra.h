/*
  ==============================================================================
    Vaskikas - Orchestra.h

    THE FULL ORCHESTRA behind a cinematic hit: what strikes beside the brass.

      StringDesks     bows that bite and let go. The strings, the hands and the
                      wooden boxes are those of Jousimies' short strokes
                      (AcousticStrokes.h); here is only who plays which note.
      Kettles         timpani. A kettle holds its skin so that the notes it rings
                      on stand near 2 : 3 : 4 : 5 : 6, which the ear takes for one
                      note; under them is the thud of the modes it swallows.
      GreatDrum       the concert bass drum: a wide skin, struck with felt, that
                      sinks a little as it settles.
      Bronze          the cymbals (Bronze.h).

    The figures of the drums come from NiilBongo, whose timpani, bass drum and
    cymbals are by the same author. A second band of players has the woodwinds
    (WindBand.h).

    Drums and cymbals are struck once for a key, whatever the chord on it; the
    timpani take the root, in the octave where they have it. Everything that has a
    pitch follows the bend of its key.

    Lead: the hit can come some seconds after the key. Until then the mallets roll
    on the kettle and on a cymbal, softly at first, and then everybody strikes.
  ==============================================================================
*/
#pragma once
#include "AcousticStrokes.h"
#include "Bronze.h"
#include "DspUtils.h"
#include "PerNoteVoice.h"
#include <algorithm>
#include <array>
#include <memory>
#include <vector>

namespace vaskikas::dsp
{

struct OrchestraParams
{
    float woods = 0.0f, strings = 0.0f, timpani = 0.0f, bassDrum = 0.0f, cymbals = 0.0f;     // 0 they are not there .. 0.7 as in the hall .. 1
    float length = 0.35f;            // 0 the bows hardly touch .. 1 they stay half a second; the drums are damped sooner or later with them
    float lead = 0.0f;               // seconds from the key to the hit
    float weight = 0.0f;             // 0 as the chord is written .. 1 basses an octave under it, deeper drums, rounder low brass
    float top = 0.0f;                // 0 as the chord is written .. 1 violins one and two octaves over it, and the high woodwinds
    float left = 0.0f;               // 0 the strings sit as in the hall .. 1 all of them to the left
    float players = 0.7f;            // the players in front of it: 0 they are not there .. 0.7 as they are .. 1
    float tremble = 0.0f;            // the strings tremble while the hit is on its way: 0 they wait .. 1
    bool  onBeat = false;            // the hit is on its way for one, two, four, eight ... beats of the song: what comes nearest to lead
    float held = 0.0f;               // violins and violas that keep the bow on the string after the blow: 0 all strings let go .. 1
    float high = 0.0f;               // trumpets and horns up to an octave over the chord, from the hit on: 0 they are not there .. 0.7 as in the hall .. 1
    /** How long the hit is on its way at a tempo. */
    float leadAt (float bpm) const noexcept { if (! onBeat || lead < 0.15f) return lead; const float beat = 60.0f / std::max (20.0f, bpm); return beat * std::exp2 (std::round (clampf (std::log2 (lead / beat), -2.0f, 4.0f))); }
    float playersGain() const noexcept { return std::abs (players - 0.7f) < 0.002f ? 1.0f : gain (players); }
    bool  strikes() const noexcept { return strings + timpani + bassDrum + cymbals + held > 0.0f; }
    /** What a level knob says: nothing at nothing, 0 dB at 0.7, 6 dB more at 1. */
    static float gain (float knob) noexcept { return knob <= 0.0f ? 0.0f : knob >= 0.7f ? dbToGain (20.0f * (knob - 0.7f)) : dbToGain (40.0f * (knob - 0.7f)) * std::min (1.0f, knob * 10.0f); }
};

//==============================================================================
/** Forty-eight notes at most (four keys with everything on them), each for five desks, or for three where they double another. A stroke is over by itself. */
class StringDesks
{
public:
    static constexpr int kNotes = 48, kPlayers = 5;

    void prepare (float sampleRate)
    {
        sr = sampleRate;
        size_t size = 1; while ((float) size < 1.6f * sr / 27.5f) size <<= 1;
        memory.assign (size * (size_t) (StrokeString::kWays * kNotes * kPlayers), 0.0f);
        size_t at = 0;
        for (auto& note : notes) for (auto& p : note.players) { p.wire.attach (memory.data() + at, size); at += size * (size_t) StrokeString::kWays; p.hand.prepare (sr); }
        bodies.prepare (sr); stage.prepare (sr);
        rng.setSeed (0x5B0Fu);
        reset();
    }
    void reset() noexcept
    {
        for (auto& note : notes) { note.key = kInvalidNoteKey; note.sounds = false; for (auto& p : note.players) { p.wire.clear(); p.hand.reset(); } }
        bodies.reset(); stage.reset(); quietFor = 1 << 20;
    }

    void strike (NoteKey key, int midi, float velocity, float seconds, float in, float gain, float bend, float side = 0.0f, int desks = kPlayers, bool sings = false, bool few = false) noexcept
    {
        Note* note = nullptr;
        for (auto& x : notes) if (! x.sounds) { note = &x; break; }
        if (note == nullptr && few) return;                                                  // (nobody of the first key gets up for one that shares)
        if (note == nullptr) { note = &notes[0]; for (auto& x : notes) if (x.age < note->age) note = &x; }
        auto& x = *note;
        x.key = key; x.age = ++ages; x.sounds = true; x.pitch = (float) midi; x.bend = bend; x.velocity = velocity; x.quiet = 0; x.desks = desks; x.sings = sings;
        // Who has the note: basses under C2, then cellos and violas, and violins from G3 on.
        const float place = midi <= 36 ? 0.0f : midi <= 48 ? ((float) midi - 36.0f) / 12.0f : midi <= 57 ? 1.0f + ((float) midi - 48.0f) / 9.0f : midi <= 66 ? 2.0f + ((float) midi - 57.0f) / 9.0f : 3.0f;
        x.family = std::clamp ((int) std::lround (place), 0, StrokeBus::kFamilies - 1);
        x.figures = StrokeBook::at (place);
        const float hz = midiNoteToHz ((float) midi + bend), low = x.figures[StrokeBook::lands], hard = clampf ((velocity - 0.45f) * 1.9f, 0.0f, 1.0f), high = StrokeBook::height (x.figures, (float) midi);
        const float bass = clampf (3.0f * low - 2.0f, 0.0f, 1.0f);
        const float loud = dbToGain (26.0f * (velocity - 0.9f));
        x.norm = 0.42f * gain * loud * StrokeBodies::noteLevels().gainFor (x.family, (float) midi, 0) / std::sqrt ((float) kPlayers);
        static constexpr float kSeat[4] = { 0.62f, 0.42f, 0.1f, -0.5f };                   // basses and cellos to the right, violins to the left
        static constexpr float kLeft[4] = { -0.55f, -0.7f, -0.78f, -0.88f };
        const float chair = kSeat[x.family] + (kLeft[x.family] - kSeat[x.family]) * side, wide = 0.3f * (1.0f - 0.5f * side);
        for (int i = 0; i < desks; ++i)
        {
            auto& p = x.players[(size_t) i];
            const float late = i == 0 ? 0.001f : 0.007f * rng.nextUnipolar();
            p.cents = i == 0 ? 0.0f : 7.0f * (rng.nextBipolar() + rng.nextBipolar()) * 0.7f;
            p.level = 1.0f + 0.16f * rng.nextBipolar();
            const float seat = clampf (chair + wide * ((float) i / (float) (kPlayers - 1) - 0.5f) * 2.0f, -1.0f, 1.0f), angle = (seat + 1.0f) * kPi * 0.25f;
            p.left = std::cos (angle) * 1.4142f; p.right = std::sin (angle) * 1.4142f;
            p.wire.makeRoom (sr / hz);
            const float up = std::max (3.0f, 4.0f + 6.0f * high);
            StrokeBook::ring (p.wire, x.figures, hz, up, 1.0f, 1.0f, 0.0f, sr);
            p.wire.setPeriod (sr / hz, -0.0004f, 0);
            p.lies = false; p.up = up;
            ShortStroke::Plan plan;
            plan.by = ShortStroke::By::bow; plan.wait = in + late;
            plan.settle = x.figures[StrokeBook::settles] * std::exp2 (-2.6f * clampf ((high - 0.35f) * 2.0f, 0.0f, 1.0f));
            plan.scratch = clampf ((0.17f + 0.26f * hard) * (1.0f - 0.55f * clampf ((high - 0.5f) * 2.5f, 0.0f, 1.0f)) * (1.0f - 0.4f * bass), 0.0f, 1.0f);
            plan.grip = 0.7f * (0.005f + 0.008f * low) * (1.3f - 0.5f * hard);
            plan.rise = 0.6f * (0.0035f + 0.0025f * low) * (1.4f - 0.8f * hard);
            plan.accent = (1.2f + 0.8f * hard) * (1.0f + 0.9f * low) * (1.0f + 0.15f * rng.nextBipolar());
            plan.accentTime = 0.0084f * (1.0f + 0.5f * low) * (1.0f + 0.8f * hard);
            plan.hair = 0.049f; plan.edge = 10.0f * bass;
            plan.rubs = (0.14f + 0.24f * hard) * (1.0f - 0.5f * bass);
            plan.rubTime = 0.018f + 0.02f * low; plan.hairHz = x.figures[StrokeBook::hairFromHz];
            plan.knock = 0.45f + 0.55f * hard;
            plan.contact = std::max (0.035f, seconds * (1.0f + 0.1f * rng.nextBipolar()));
            plan.fade = clampf (0.25f + 1.2f * (plan.contact - 0.1f), 0.25f, 0.75f); plan.fadeFrom = 0.3f;      // (a longer stroke gives way as it goes)
            if (sings)                                                                              // a long bow: no bite of its own, a hand that swings, and it gives way like a breath
            {
                plan.grip = 0.03f; plan.rise = 0.035f + 0.02f * rng.nextUnipolar(); plan.accent = 0.3f; plan.accentTime = 0.12f; plan.scratch *= 0.35f; plan.knock *= 0.3f; plan.rubs *= 0.5f;
                plan.fade = 0.72f; plan.fadeFrom = 0.2f;
                p.swing = rng.nextUnipolar(); p.swings = 5.6f * (1.0f + 0.08f * rng.nextBipolar()); p.deep = 0.2f + 0.1f * rng.nextBipolar();
            }
            p.hand.begin (plan, hz, rng.nextUnipolar());
        }
        for (int i = desks; i < kPlayers; ++i) { x.players[(size_t) i].wire.clear(); x.players[(size_t) i].hand.reset(); }
        quietFor = 0;
    }
    void bend (NoteKey key, float semis) noexcept { for (auto& x : notes) if (x.sounds && x.key == key) x.bend = semis; }
    void stop() noexcept { for (auto& x : notes) for (auto& p : x.players) p.hand.lift(); }
    bool isActive() const noexcept { return quietFor < (int) (0.6f * sr); }

    /** Adds n samples (a control block at most). */
    void render (float* outL, float* outR, int n) noexcept
    {
        if (! isActive()) return;
        bus.begin(); quietFor += n;
        for (auto& x : notes)
        {
            if (! x.sounds) continue;
            bus.open (x.family); quietFor = 0;
            float loudest = 0.0f; bool toCome = false;
            for (int d = 0; d < x.desks; ++d)
            {
                auto& p = x.players[(size_t) d];
                if (p.hand.restsFor (n)) { toCome = true; continue; }
                float turn = 0.0f;
                if (x.sings) { p.swing += p.swings * (float) n / sr; p.swing -= std::floor (p.swing); turn = p.deep * std::sin (kTwoPi * p.swing) * clampf (std::max (0.0f, p.hand.seconds()) * 3.0f - 0.3f, 0.0f, 1.0f); }
                const float hz = midiNoteToHz (x.pitch + x.bend + 0.01f * p.cents + turn);
                if (! p.lies && p.hand.hasLeft()) { p.lies = true; StrokeBook::ring (p.wire, x.figures, hz, p.up, 1.0f, 1.0f, 60.0f / (hz * 0.11f), sr); }      // (the bow comes to rest on the string)
                p.wire.setPeriod (sr / hz, -0.0004f, n);
                ShortStroke::Bowed b;
                if (p.hand.wantsBow())
                {
                    const float force = (x.velocity - 0.7f) * (x.velocity < 0.7f ? 1.3f : 0.75f), since = std::max (0.0f, p.hand.seconds());
                    b.beta = 1.0f / 12.0f; b.comb = 0.4f;
                    float corner = (6.6f + 4.0f * x.figures[StrokeBook::lands]) * std::exp2 (clampf (0.55f + force, -0.2f, 1.0f) * 3.737f + 0.025f * std::max (0.0f, 57.0f - x.pitch)) * hz * (1.0f - 0.5f * std::exp (-since * (1.0f / 0.012f)));
                    corner = corner * 11000.0f / std::sqrt (corner * corner + 11000.0f * 11000.0f);
                    b.corner = 1.0f - std::exp (-kTwoPi * std::min (corner, 0.45f * sr) / sr);
                }
                float out[kControlBlock] = {}, air[kControlBlock] = {};
                const bool noisy = p.hand.render (p.wire, b, std::min (0.45f, hz / sr), rng, out, air, n);
                const float l = x.norm * p.level * p.left, r = x.norm * p.level * p.right;
                for (int j = 0; j < n; ++j) { bus.l[x.family][j] += l * out[j]; bus.r[x.family][j] += r * out[j]; }
                if (noisy) for (int j = 0; j < n; ++j) { bus.airL[x.family][j] += l * air[j]; bus.airR[x.family][j] += r * air[j]; }
                loudest = std::max (loudest, p.hand.loudness()); toCome |= p.hand.wantsBow() || ! p.hand.hasBegun();
            }
            if (! toCome && loudest < 1.0e-4f) { if ((x.quiet += n) > (int) (0.05f * sr)) x.sounds = false; } else x.quiet = 0;
        }
        float l[kControlBlock] = {}, r[kControlBlock] = {};
        bodies.process (bus, {}, l, r, n);
        stage.process (l, r, n);
        for (int j = 0; j < n; ++j) { outL[j] += l[j]; outR[j] += r[j]; }
    }

private:
    struct Player { StrokeString wire; ShortStroke hand; float cents = 0.0f, level = 1.0f, left = 1.0f, right = 1.0f, up = 3.0f, swing = 0.0f, swings = 5.6f, deep = 0.2f; bool lies = false; };
    struct Note { NoteKey key = kInvalidNoteKey; std::array<Player, (size_t) kPlayers> players; StrokeBook::Row figures {}; float pitch = 60.0f, bend = 0.0f, velocity = 0.8f, norm = 1.0f; int family = 0, quiet = 0, desks = kPlayers; uint32_t age = 0; bool sounds = false, sings = false; };

    float sr = 48000.0f;
    std::vector<float> memory;
    std::array<Note, (size_t) kNotes> notes;
    StrokeBus bus; StrokeBodies bodies; StrokeStage stage; Random rng;
    uint32_t ages = 0; int quietFor = 1 << 20;
};

//==============================================================================
/** A set of tones that ring by themselves, each with a place between left and right. A blow adds to what still rings. */
template <int kMost> class Ringing
{
public:
    void clear() noexcept { count = 0; for (int i = 0; i < kMost; ++i) re[i] = im[i] = 0.0f; }
    void rest() noexcept { for (int i = 0; i < kMost; ++i) re[i] = im[i] = 0.0f; }
    /** hz against the pitch of the drum, seconds until it is 60 dB down. */
    void tone (int i, float times, float seconds, float gainL, float gainR) noexcept { count = std::max (count, i + 1); ratio[i] = times; t60[i] = seconds; l[i] = gainL; r[i] = gainR; }
    void tune (float hz, float sr, float shorter = 1.0f) noexcept
    {
        for (int i = 0; i < count; ++i) { const float w = kTwoPi * std::min (0.45f * sr, hz * ratio[i]) / sr, d = std::exp (-6.908f / (t60[i] * shorter * sr)); c[i] = d * std::cos (w); s[i] = d * std::sin (w); }
    }
    void strike (int i, float level, float turn) noexcept { re[i] += level * std::sin (turn); im[i] += level * std::cos (turn); }
    void render (float* outL, float* outR, int n) noexcept
    {
        for (int j = 0; j < n; ++j)
        {
            float a = 0.0f, b = 0.0f;
            for (int i = 0; i < count; ++i)
            {
                const float x = re[i] * c[i] + im[i] * s[i], y = im[i] * c[i] - re[i] * s[i];
                re[i] = x; im[i] = y; a += l[i] * x; b += r[i] * x;
            }
            outL[j] += a; outR[j] += b;
        }
    }
    bool isQuiet() const noexcept { float e = 0.0f; for (int i = 0; i < count; ++i) e += re[i] * re[i] + im[i] * im[i]; return e < 1.0e-9f; }

private:
    int count = 0;
    float re[kMost] = {}, im[kMost] = {}, c[kMost] = {}, s[kMost] = {}, ratio[kMost] = {}, t60[kMost] = {}, l[kMost] = {}, r[kMost] = {};
};

/** The felt on a skin: noise that is soon over, through a low-pass and a high-pass. */
struct FeltNoise
{
    float level = 0.0f, falls = 0.999f, top = 0.1f, bottom = 0.01f, a = 0.0f, b = 0.0f, low = 0.0f;
    void strike (float gain, float hz, float fromHz, float seconds, float sr) noexcept { level = std::max (level, gain); falls = std::exp (-6.908f / (seconds * sr)); top = 1.0f - std::exp (-kTwoPi * hz / sr); bottom = 1.0f - std::exp (-kTwoPi * fromHz / sr); }
    float next (Random& rng) noexcept { a += top * (level * rng.nextBipolar() - a); b += top * (a - b); low += bottom * (b - low); level *= falls; return b - low; }
};

class Kettles
{
public:
    static constexpr int kDrums = 6, kTones = 27;
    void prepare (float sampleRate) noexcept { sr = sampleRate; rng.setSeed (0x7142u); reset(); }
    void reset() noexcept { for (auto& d : drums) { d.key = kInvalidNoteKey; d.rings = false; d.tones.clear(); d.felt.level = 0.0f; d.wait = -1; d.rollFor = 0.0f; } }

    /** The root of the key, in the octave that timpani have (D2 to C sharp 3 and a little around it). */
    static float noteFor (int midi) noexcept { int m = midi; while (m < 38) m += 12; while (m > 53) m -= 12; return (float) m; }

    void strike (NoteKey key, int midi, float velocity, float in, float gain, float length, float bend, float lead, bool gently) noexcept
    {
        Drum* drum = nullptr; const float note = noteFor (midi);
        for (auto& d : drums) if (d.rings && d.note == note) { drum = &d; break; }                          // (the same kettle again)
        if (drum == nullptr) for (auto& d : drums) if (! d.rings) { drum = &d; break; }
        if (drum == nullptr) { drum = &drums[0]; for (auto& d : drums) if (d.age < drum->age) drum = &d; }
        auto& d = *drum;
        if (! d.rings || d.note != note) build (d, note, length);
        d.key = key; d.age = ++ages; d.rings = true; d.note = note; d.bend = bend; d.gain = gain; d.velocity = velocity;
        d.wait = (int) ((in + lead) * sr); d.rollFor = lead; d.gently = gently; d.rolled = 0.0f; d.nextTap = 0.0f; d.since = 0.0f;
        d.tones.tune (midiNoteToHz (note + bend), sr);
    }
    void bend (NoteKey key, float semis) noexcept { for (auto& d : drums) if (d.rings && d.key == key && d.bend != semis) { d.bend = semis; d.tones.tune (midiNoteToHz (d.note + semis), sr); } }
    void stopRolls() noexcept { for (auto& d : drums) if (d.wait >= 0) { d.wait = -1; d.rollFor = 0.0f; } }
    bool isActive() const noexcept { for (const auto& d : drums) if (d.rings) return true; return false; }

    void render (float* outL, float* outR, int n) noexcept
    {
        for (auto& d : drums)
        {
            if (! d.rings) continue;
            const float dt = (float) n / sr;
            if (d.rollFor > 0.0f && d.wait > (int) (0.05f * sr))                                            // two mallets in turn, louder and louder
            {
                d.rolled += dt;
                if ((d.nextTap -= dt) <= 0.0f)
                {
                    const float x = clampf (d.rolled / d.rollFor, 0.0f, 1.0f);
                    blow (d, d.velocity * (d.gently ? 0.34f + 0.36f * x : 0.42f + 0.46f * x) * (1.0f + 0.12f * rng.nextBipolar()), 0.45f);
                    d.nextTap += 1.0f / ((11.0f + 3.0f * x) * (1.0f + 0.08f * rng.nextBipolar()));
                }
            }
            if (d.wait >= 0 && (d.wait -= n) < 0) { d.rollFor = 0.0f; blow (d, d.velocity, 1.0f); }
            float l[kControlBlock] = {}, r[kControlBlock] = {};
            d.tones.render (l, r, n);
            for (int j = 0; j < n; ++j) { const float f = d.felt.next (rng); l[j] += 1.05f * f; r[j] += 0.9f * f; outL[j] += d.gain * l[j]; outR[j] += d.gain * r[j]; }
            if (d.wait < 0 && (d.since += dt) > 0.3f && d.tones.isQuiet()) d.rings = false;
        }
    }

private:
    struct Drum { NoteKey key = kInvalidNoteKey; Ringing<kTones> tones; FeltNoise felt; float note = 45.0f, bend = 0.0f, gain = 1.0f, velocity = 0.8f, rollFor = 0.0f, rolled = 0.0f, nextTap = 0.0f, since = 0.0f; int wait = -1; uint32_t age = 0; bool gently = false, rings = false; };
    static constexpr struct { float times, level, ring; } kModes[11] = { { 1.0f, 1.0f, 1.0f }, { 1.504f, 0.95f, 1.15f }, { 1.98f, 0.72f, 1.05f }, { 2.44f, 0.5f, 0.8f }, { 2.89f, 0.34f, 0.6f }, { 3.34f, 0.22f, 0.44f }, { 3.78f, 0.15f, 0.33f }, { 4.21f, 0.11f, 0.26f }, { 4.65f, 0.08f, 0.2f }, { 5.09f, 0.06f, 0.16f }, { 5.52f, 0.05f, 0.13f } };
    static constexpr float kDead[5][2] = { { 0.85f, 1.0f }, { 1.73f, 0.5f }, { 2.36f, 0.35f }, { 2.77f, 0.3f }, { 3.3f, 0.2f } };      // those that push the air in the kettle, which soon eats them

    void build (Drum& d, float note, float length) noexcept
    {
        d.tones.clear();
        const float x = (note - 38.0f) / 12.0f, ring = 6.0f * std::exp2 (-0.4f * x) * std::exp2 (2.4f * (length - 0.6f));      // (a hand on the skin stops it in a short hit)
        int m = 0;
        const auto put = [&] (float times, float seconds) { const float pan = 0.18f + 0.35f * rng.nextBipolar(), a = (pan + 1.0f) * kPi * 0.25f; d.tones.tone (m++, times, seconds, 1.4142f * std::cos (a), 1.4142f * std::sin (a)); };
        for (int i = 0; i < 11; ++i) { put (kModes[i].times, ring * kModes[i].ring); put (kModes[i].times * (1.0f + 0.0012f * (0.6f + 0.6f * rng.nextUnipolar())), 0.9f * ring * kModes[i].ring); }      // (a skin is never tuned quite evenly: two of each, which beat slowly)
        for (const auto& z : kDead) put (z[0], 0.34f * std::exp2 (-0.3f * x));
    }
    void blow (Drum& d, float velocity, float felt) noexcept
    {
        const float loud = dbToGain (28.0f * (velocity - 0.9f)), soft = clampf (1.0f - velocity, 0.0f, 1.0f), spot = 0.75f + 0.06f * rng.nextBipolar();
        int m = 0;
        for (int i = 0; i < 11; ++i)
        {
            const float a = 0.11f * loud * kModes[i].level * std::pow (spot, 0.35f * (float) i) * dbToGain ((1.0f - 7.0f * soft) * std::log2 (kModes[i].times)) * (1.0f + 0.1f * rng.nextBipolar());
            d.tones.strike (m++, a, 0.25f * rng.nextBipolar()); d.tones.strike (m++, 0.45f * a, 0.25f * rng.nextBipolar());
        }
        for (const auto& z : kDead) d.tones.strike (m++, 0.2f * loud * z[1], 0.2f * rng.nextBipolar());
        d.felt.strike (0.55f * felt * loud * (1.0f - 0.6f * soft), 1500.0f * std::exp2 (-1.4f * soft), 180.0f, 0.07f, sr);
    }

    float sr = 48000.0f; std::array<Drum, (size_t) kDrums> drums; Random rng; uint32_t ages = 0;
};

class GreatDrum
{
public:
    void prepare (float sampleRate) noexcept { sr = sampleRate; rng.setSeed (0x6D21u); build (0.35f); reset(); }
    void reset() noexcept { tones.rest(); felt = {}; wait = -1; rings = false; }
    void strike (float velocity_, float in, float gain_, float length) noexcept { build (length); velocity = velocity_; gain = gain_; wait = (int) (in * sr); rings = true; }
    void stop() noexcept { wait = -1; }
    bool isActive() const noexcept { return rings; }
    void render (float* outL, float* outR, int n) noexcept
    {
        if (! rings) return;
        if (wait >= 0 && (wait -= n) < 0)
        {
            const float loud = dbToGain (28.0f * (velocity - 0.9f)), soft = clampf (1.0f - velocity, 0.0f, 1.0f); since = 0.0f; high = 0.35f * loud;
            for (int i = 0; i < kTones; ++i) tones.strike (i, 0.42f * loud * kSkin[i][1] * dbToGain (-9.0f * soft * std::log2 (kSkin[i][0])) * (1.0f + 0.12f * rng.nextBipolar()), 0.2f * rng.nextBipolar());
            felt.strike (1.7f * loud * (1.0f - 0.6f * soft), 420.0f * std::exp2 (-soft), 45.0f, 0.12f, sr);
        }
        since += (float) n / sr;
        tones.tune (41.0f * (1.0f + high * std::exp (-since / 0.05f)), sr);                        // (struck hard, the skin is tighter for a moment)
        float l[kControlBlock] = {}, r[kControlBlock] = {}; tones.render (l, r, n);
        for (int j = 0; j < n; ++j) { const float f = felt.next (rng); outL[j] += gain * (l[j] + f); outR[j] += gain * (r[j] + 0.94f * f); }
        if (wait < 0 && since > 0.3f && tones.isQuiet()) rings = false;
    }

private:
    static constexpr int kTones = 14;
    static constexpr float kSkin[kTones][3] = { { 1.0f, 1.0f, 1.0f }, { 1.02f, 0.5f, 1.3f }, { 1.59f, 0.75f, 0.8f }, { 1.62f, 0.4f, 0.9f }, { 2.14f, 0.55f, 0.62f }, { 2.3f, 0.5f, 0.5f }, { 2.65f, 0.4f, 0.46f }, { 2.92f, 0.34f, 0.4f }, { 3.16f, 0.28f, 0.34f }, { 3.6f, 0.24f, 0.28f }, { 4.1f, 0.18f, 0.24f }, { 4.7f, 0.14f, 0.2f }, { 5.4f, 0.1f, 0.16f }, { 6.3f, 0.07f, 0.12f } };
    void build (float length) noexcept { for (int i = 0; i < kTones; ++i) { const float a = kPi * 0.25f * (0.85f + 0.3f * (float) ((i * 5) % 7) / 6.0f - 0.06f); tones.tone (i, kSkin[i][0], 2.4f * std::exp2 (1.6f * (length - 0.5f)) * kSkin[i][2], 1.4142f * std::cos (a), 1.4142f * std::sin (a)); } }
    float sr = 48000.0f, velocity = 0.8f, gain = 1.0f, since = 0.0f, high = 0.0f; int wait = -1; bool rings = false;
    Ringing<kTones> tones; FeltNoise felt; Random rng;
};

/** Two plates that clash, a large one that rings behind them, and the mallets that roll up to it. */
class Cymbals
{
public:
    void prepare (float sampleRate) { sr = sampleRate; for (auto& b : banks) b.prepare (sr); rng.setSeed (0x3C11u); hits.s = 0x51EDu; reset(); }
    void reset() noexcept { for (auto& s : sounding) s = {}; }
    void strike (float velocity, float in, float gain, float length, float lead) noexcept
    {
        turn ^= 1;
        const float lasts = std::exp2 (2.0f * (length - 0.5f)), soft = clampf (1.35f * (1.0f - velocity), 0.0f, 1.0f), level = gain * dbToGain (24.0f * (velocity - 0.9f));
        queue (turn * 2,     bronze::clash, velocity, in + lead, 0.5f * level, 1.1f * lasts, 0.8f, soft, 0.0f);
        queue (turn * 2 + 1, bronze::ring,  velocity, in + lead, 0.3f * level, 0.7f * lasts, 0.72f, soft, 0.0f);
        if (lead > 0.15f) queue (4, bronze::roll, velocity, 0.0f, 1.05f * level, 0.6f, 0.85f, 0.3f, lead);
    }
    void stop() noexcept { for (auto& s : sounding) if (s.wait >= 0 || s.rolls) s.fades = true; }
    bool isActive() const noexcept { for (const auto& s : sounding) if (s.on) return true; return false; }
    void render (float* outL, float* outR, int n) noexcept
    {
        for (int k = 0; k < 5; ++k)
        {
            auto& s = sounding[(size_t) k]; if (! s.on) continue;
            if (s.wait >= 0) { if ((s.wait -= n) >= 0) { if (s.fades) s.on = false; continue; } begin (k); }
            float most = 0.0f;
            for (int j = 0; j < n; ++j) { float a, b; banks[(size_t) k].get (a, b); if (s.fades) s.gain *= 0.9995f; a *= s.gain; b *= s.gain; outL[j] += 0.8f * a + 0.05f * b; outR[j] += b; most = std::max (most, std::abs (a)); }
            s.since += (float) n / sr; if (s.since > s.least) { s.quiet = most < 2.0e-5f ? s.quiet + n : 0; if (s.quiet > (int) (0.1f * sr)) s.on = false; }
        }
    }

private:
    struct Sound { bool on = false, fades = false, rolls = false; int kind = 0, wait = -1, quiet = 0; float gain = 0.0f, since = 0.0f, least = 0.5f; bronze::BronzeHit hit; };
    void queue (int k, int kind, float, float in, float gain, float decay, float tune, float soft, float roll) noexcept
    {
        auto& s = sounding[(size_t) k]; s = {}; s.on = true; s.kind = kind; s.gain = gain; s.wait = (int) (in * sr); s.rolls = roll > 0.0f; s.least = 0.5f + roll;
        s.hit = {}; s.hit.tune = tune * (1.0f + 0.01f * rng.nextBipolar()); s.hit.decay = decay; s.hit.soft = soft;
        if (roll > 0.0f) { const float own = 1.1f * decay; s.hit.swellTime = std::min (1.0f, roll / own); s.hit.roll = std::max (0.0f, roll - own); }
    }
    void begin (int k) noexcept { auto& s = sounding[(size_t) k]; s.wait = -1; banks[(size_t) k].start (bronze::kBronzes[s.kind], s.hit, hits); }

    float sr = 48000.0f; std::array<bronze::BronzeBank, 5> banks; std::array<Sound, 5> sounding; Random rng; bronze::Rng hits; int turn = 0;
};

//==============================================================================
/** Strings and drums together (the woodwinds are a band of their own beside the brass: see VaskikasEngine). */
class Orchestra
{
public:
    void prepare (float sampleRate) { sr = sampleRate; strings.prepare (sampleRate); trembling.prepare (sampleRate); holding.prepare (sampleRate); shaking.setSeed (0x7E3Bu); kettles.prepare (sampleRate); drum.prepare (sampleRate); cymbals.prepare (sampleRate); rng.setSeed (0x0C4Eu); }
    void reset() noexcept { strings.reset(); trembling.reset(); holding.reset(); for (auto& t : trembles) t.left = 0.0f; kettles.reset(); drum.reset(); cymbals.reset(); }

    /** One note of a key's chord. first: the key's own note, with which the drums strike. few: a desk or two for every line of it, as loud as all of them. */
    void noteOn (NoteKey key, int midi, float velocity, const OrchestraParams& p, float part, float bend, bool first, float lasts = 0.0f, bool few = false) noexcept
    {
        const float lead = std::max (0.0f, p.lead);
        if (p.strings > 0.0f)
        {
            const float seconds = 0.05f * std::exp2 (3.3f * p.length), gain = part * OrchestraParams::gain (p.strings);
            const auto bow = [&] (int at, float much, int desks) { const int n = few ? desks / 2 : desks; strings.strike (key, at, velocity, seconds, lead + 0.001f * rng.nextUnipolar(), few ? gain * much * std::sqrt ((float) desks / (float) n) : gain * much, bend, p.left, n, false, few); };
            bow (midi, 1.0f, StringDesks::kPlayers);
            if (p.weight > 0.0f && midi <= 50 && midi >= 36) bow (midi - 12, 1.7f * p.weight, 3);           // the basses under the cellos, as nearly every score has them
            if (p.top > 0.0f && midi >= 57) { bow (midi + 12, 2.4f * p.top, 3); if (midi >= 60 && midi <= 74) bow (midi + 24, 2.0f * p.top, 3); }
        }
        if (p.held > 0.0f && midi >= 50)                                                             // the bows that stay: without them only the winds were left of a long chord, which is an organ
        {
            const float much = part * OrchestraParams::gain (p.held), seconds = clampf (lasts - lead, 0.5f, 4.0f) + 0.35f;
            const auto sing = [&] (int at, float by, int desks) { const int n = few ? desks / 2 : desks; if (at <= 100) holding.strike (key, at, velocity, seconds, lead + 0.004f, few ? much * by * std::sqrt ((float) desks / (float) n) : much * by, bend, p.left, n, true, few); };
            sing (midi, 0.8f, 2);
            if (midi >= 57) { sing (midi + 12, 1.1f * (1.0f + p.top), 4); if (midi >= 60) sing (midi + 24, 1.8f * p.top, 2); }
        }
        if (p.strings > 0.0f && p.tremble > 0.0f && lead > 0.3f)
        {
            const float much = part * OrchestraParams::gain (p.strings) * OrchestraParams::gain (p.tremble);
            if (midi >= 50) tremble (key, midi, velocity, lead, much, bend, p.left);              // (violas and violins: low strings would only rumble)
            if (midi >= 57) tremble (key, midi + 12, velocity, lead, much * (1.0f + p.top), bend, p.left);
        }
        if (! first) return;
        if (p.timpani > 0.0f)  kettles.strike (key, midi, velocity, 0.002f + 0.003f * rng.nextUnipolar(), OrchestraParams::gain (p.timpani) * dbToGain (3.0f * p.weight), p.length, bend, lead, p.onBeat);
        if (p.bassDrum > 0.0f) drum.strike (velocity, lead + 0.001f + 0.003f * rng.nextUnipolar(), 0.45f * OrchestraParams::gain (p.bassDrum) * dbToGain (5.0f * p.weight), p.length);
        if (p.cymbals > 0.0f)  cymbals.strike (velocity, 0.002f + 0.003f * rng.nextUnipolar(), 2.2f * OrchestraParams::gain (p.cymbals), p.length, lead);
    }
    /** The key is up before its hit has come: there will be none. */
    void callOff() noexcept { strings.stop(); trembling.stop(); holding.stop(); for (auto& t : trembles) t.left = 0.0f; kettles.stopRolls(); drum.stop(); cymbals.stop(); }
    void bend (NoteKey key, float semis) noexcept { strings.bend (key, semis); trembling.bend (key, semis); holding.bend (key, semis); for (auto& t : trembles) if (t.key == key) t.bend = semis; kettles.bend (key, semis); }
    bool isActive() const noexcept { return strings.isActive() || std::any_of (trembles.begin(), trembles.end(), [] (const Tremble& t) { return t.left > 0.0f; }) || trembling.isActive() || holding.isActive() || kettles.isActive() || drum.isActive() || cymbals.isActive(); }
    void render (float* l, float* r, int n) noexcept { shake (n); strings.render (l, r, n); trembling.render (l, r, n); holding.render (l, r, n); kettles.render (l, r, n); drum.render (l, r, n); cymbals.render (l, r, n); }

private:
    // Tremolo: for every note two bows, up and down some twelve times a second, nobody with anybody else, louder and louder until the hit.
    struct Tremble { NoteKey key = kInvalidNoteKey; int midi = 60; float velocity = 0.8f, gain = 1.0f, bend = 0.0f, side = 0.0f, all = 1.0f, left = 0.0f; std::array<float, 2> next {}; };
    void tremble (NoteKey key, int midi, float velocity, float lead, float gain, float bend, float side) noexcept
    {
        Tremble* free = &trembles[0]; for (auto& t : trembles) if (t.left < free->left) free = &t;
        *free = { key, midi, velocity, gain, bend, side, lead, lead, { 0.05f * shaking.nextUnipolar(), 0.05f + 0.05f * shaking.nextUnipolar() } };
    }
    void shake (int n) noexcept
    {
        const float dt = (float) n / sr;
        for (auto& t : trembles)
        {
            if (t.left <= 0.0f) continue;
            if ((t.left -= dt) < 0.06f) { t.left = 0.0f; continue; }                     // (the bows leave the string, and strike)
            const float x = 1.0f - t.left / t.all;
            for (auto& next : t.next) if ((next -= dt) <= 0.0f)
            {
                trembling.strike (t.key, t.midi, clampf (t.velocity * (0.3f + 0.55f * x) * (1.0f + 0.07f * shaking.nextBipolar()), 0.05f, 1.0f), 0.075f, 0.0f, t.gain, t.bend, t.side, 1);
                next += (1.0f / (11.0f + 2.5f * x)) * (1.0f + 0.12f * shaking.nextBipolar());
            }
        }
    }
    float sr = 48000.0f; std::array<Tremble, 12> trembles; StringDesks trembling, holding; Random shaking;
    StringDesks strings; Kettles kettles; GreatDrum drum; Cymbals cymbals; Random rng;
};

} // namespace vaskikas::dsp
