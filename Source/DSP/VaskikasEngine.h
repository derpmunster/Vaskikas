/*
  ==============================================================================
    Vaskikas - VaskikasEngine.h

    Top-level, host-independent synth engine.

      32 x PerNoteVoice (Engine A: the synth) ---> BBD Ensemble (Engine B) --+
                                                                             +--> mix
      WindBand (the players, see WindBand.h) --------------------------------+     '--> grains (-12 st, 4 kHz LP, 0-40 %)
      mix + grains --> Trance gate --> FX suite (7 effects, user order)
                   --> Tape saturation --> Output --> Soft limiter (-0.1 dBFS)

    Bowshots (optional) sits in front of the voices: held keys drive a phrase
    player that generates the notes (see Bowshots.h).

    XY pad: X = Ensemble <-> Granular, Y = Synth <-> Players (when the players are on).

    Voice allocation
      - 32 voices, newest note always gets a voice (last-note priority).
      - Stealing order: the quietest releasing voice first, otherwise the oldest
        held voice. Stolen voices fade out in ~3 ms before the new note starts.

    Threading: call everything from the audio thread. No allocation after prepare().
  ==============================================================================
*/
#pragma once

#include "Bowshots.h"
#include "Ensemble.h"
#include "FxSuite.h"
#include "FxExtras.h"
#include "Granular.h"
#include "Hits.h"
#include "Orchestra.h"
#include "MasterBus.h"
#include "PerNoteVoice.h"
#include "WindBand.h"
#include "TranceGate.h"
#include <array>
#include <atomic>
#include <cmath>
#include <limits>

namespace vaskikas::dsp
{

struct LayerParams
{
    // Granular pad send
    float granularMix      = 0.15f;   // 0 .. 0.4 send level
    float grainSeconds     = 0.35f;   // 0.2 .. 0.5
    float granularPitch    = -12.0f;  // semitones
    float granularDensity  = 6.0f;    // overlap 2 .. 8
    float granularSpread   = 0.6f;    // position range in seconds

    // The players: how far the tone of the first instrument has gone over to the second, and what moves it
    float toneLfoRateHz    = 0.1f;    // 0.05 .. 0.2
    float toneLfoDepth     = 0.0f;    // 0..1
    int   toneEnvSource    = 0;       // 0 off, 1 filter envelope, 2 volume envelope, 3 mod envelope: the highest of the notes that sound
    float toneEnvAmount    = 0.5f;    // -1..1
    bool  windsInEnsemble  = false;   // the ensemble takes the players too
    int   grainsFrom       = 0;       // 0 everything, 1 the synth, 2 the players

    // XY pad
    float xyX = 0.5f;   // 0 = ensemble, 1 = granular
    float xyY = 0.5f;   // 0 = synth,    1 = players
};

/** Raw (unsmoothed) parameter targets, written by the host wrapper once per block. */
struct EngineParameters
{
    EngineAParams    engineA;
    ExpressionParams expression;
    ModulationParams modulation;
    std::array<LfoParams, 2> lfo;
    EnsembleParams   ensemble;
    LayerParams      layers;
    WindParams       winds;
    OrchestraParams  orchestra;
    HybridParams     hybrid;
    HitParams        hits;
    TranceGateParams gate;
    BowSettings      bowshots;
    fx::FxParameters fx;
    MasterParams     master;
};

/** One envelope of the newest note, for the playhead in the window (written by the audio thread). */
struct EnvelopeView
{
    std::atomic<int>   stage { 0 };            // AdsrEnvelope::Stage as an int
    std::atomic<float> level { 0.0f }, releaseStart { 0.0f };
};

/** What modulation adds to the knobs at this moment, for the arcs in the window (written by the audio thread). */
struct ModView
{
    /** One for every ModDest, in the units of modDestScale: those of a note are the newest note's. For the cutoff it
        is the whole way from the knob, with the filter envelope, key follow, velocity, pressure and slide. */
    std::array<std::atomic<float>, (size_t) kNumModDests> added {};
    std::atomic<float> limiter { 1.0f };      // how far the limiter holds the output back: 1 is not at all
};

/** How often any engine in this process had to start itself clean (see VaskikasEngine::recover).
    0 in a healthy run: the tests read it after long runs. */
inline std::atomic<int>& engineRecoveryTotal() noexcept { static std::atomic<int> total { 0 }; return total; }

class VaskikasEngine
{
public:
    static constexpr int kNumVoices = 32;

    void prepare (double sampleRate)
    {
        sr = (float) sampleRate;
        const float controlRate = sr / (float) kControlBlock;

        for (int i = 0; i < kNumVoices; ++i)
            voices[(size_t) i].prepare (sr, i);

        ensemble.prepare (sr);
        winds.prepare (sr); woods.prepare (sr); heights.prepare (sr); orchestra.prepare (sr);
        granular.prepare (sr, 0x6A0001u);
        horn.prepare (sr);
        saturation.prepare (sr);
        limiter.prepare (sr);
        effects.prepare (sr);
        fxExtras.prepare (sr);
        effects.hooks = &fxExtras;
        gate.prepare (sr);
        hall.prepare (sr);
        sTail.prepare (controlRate, 0.05f);
        sTail.reset (targets.hits.tail);
        bowshots.reset();
        bowMoveOfAll = {};
        bowMoves = false;
        lfos[0].prepare (0x1F01u);
        lfos[1].prepare (0x1F02u);

        for (auto* s : { &sCutoff, &sHome, &sRes, &sSaw, &sSub, &sDetune, &sDrift, &sFenv, &sOutGain,
                         &sSynth, &sWinds, &sGranSend, &sMorph, &sOneBreath,
                         &sSection, &sBreath, &sSynthVib })
            s->prepare (controlRate, 0.03f);

        newestVoice = nullptr;
        applyTargets (true);
    }

    void reset()
    {
        for (auto& v : voices) v.hardReset();
        ensemble.reset();
        winds.reset(); woods.reset(); heights.reset(); orchestra.reset(); blowAge = 1.0e9f;
        granular.reset(); horn.reset();
        saturation.reset();
        limiter.reset();
        fxExtras.reset();
        effects.flush();
        hall.reset();
        forgetStruck();
    }

    int getLatencySamples() const noexcept { return limiter.getLatencySamples(); }

    /** Sets new parameter targets; continuous values are smoothed internally.
        snap = true jumps straight to the new values (after prepare / while silent). */
    void setParameters (const EngineParameters& p, bool snap = false) noexcept
    {
        targets = p;
        asked = { p.orchestra.lead, p.engineA.ampDecay, p.modulation.modEnvDecay }; onBeat();
        targets.winds.strikes = p.hits.oneShot || p.hits.chord != 0;
        if (p.hits.oneShot) targets.winds.overlap = false;                 // (keys that only strike are never slurred)
        applyTargets (snap);
    }

    /** Host tempo / position, once per host block, before render(). */
    void setTransport (double bpmIn, double ppqAtBlockStart, bool isPlaying) noexcept
    {
        bpm = (float) std::min (999.0, std::max (20.0, bpmIn));          // (a tempo that is no number is 20 here)
        onBeat();
        ppq = std::isfinite (ppqAtBlockStart) ? ppqAtBlockStart : 0.0;   // (and a place in the song that is none is its beginning)
        if (playing && ! isPlaying) bowshots.stopWithSong();
        if (isPlaying) stopTrying();
        playing = isPlaying;
    }
    /** Holds up to four keys for a while, for whoever looks through presets in the window. They are the engine's own: a
        host neither sees nor records them. They end by themselves, on Stop and on Panic, and as soon as a song plays. */
    void tryKeys (const int* notes, int count, float seconds) noexcept
    {
        stopTrying();
        if (playing || count <= 0 || ! (seconds > 0.0f)) return;
        if (getNumActiveVoices() == 0) freeBeats = 0.0;
        tried = std::min (seconds, 60.0f);
        triedCount = std::min (count, kMostTried);
        for (int i = 0; i < triedCount; ++i)
        {
            if (targets.bowshots.on) bowshots.keyDown (kTryKey - i, notes[i], 0.8f, false);
            else                     strikeKey (kTryKey - i, notes[i], 0.8f, {});
        }
    }
    void stopTrying() noexcept
    {
        for (int i = 0; i < triedCount; ++i)                                    // (the phrase may have been switched on or off meanwhile)
            if (! bowshots.keyUp (kTryKey - i, false)) letKeyGo (kTryKey - i, 0.5f);
        triedCount = 0;
        tried = 0.0f;
    }
    bool isTrying() const noexcept { return triedCount > 0; }

    void setModWheel (float value01) noexcept { modWheel = clampf (value01, 0.0f, 1.0f); winds.setModWheel (value01); }
    /** A breath controller (MIDI CC 2): from its first message on it blows the players, and velocity is how hard the tongue is. */
    void setBreath (float value01) noexcept { winds.setBreath (value01); }
    //==============================================================================
    // Note & per-note expression API. NoteKey is host-defined (see PerNoteVoice.h).

    void noteOn (NoteKey key, int midiNote, float velocity01, const NoteExpression& expr = {}) noexcept
    {
        if (! playing && getNumActiveVoices() == 0)
            freeBeats = 0.0;   // gate starts from step 1 when playing into silence

        if (targets.bowshots.on)
        {
            if (expr.colour >= 0) phraseColour = expr.colour;       // (a phrase has the colour of the key that was played last)
            bowshots.keyDown (key, midiNote, velocity01, targets.bowshots.hold != 0);
            return;
        }
        bowshots.hintKey (midiNote);

        strikeKey (key, midiNote, velocity01, expr);
    }

    void noteOff (NoteKey key, float releaseVelocity01 = 0.5f) noexcept
    {
        if (bowshots.keyUp (key, targets.bowshots.hold != 0))
            return;
        letKeyGo (key, releaseVelocity01);
    }

    // Per-note expression. The key that leads Bowshots (the lowest held key)
    // passes its expression on to every note the phrase is currently playing.
    void setNotePitchBend (NoteKey key, float semitones) noexcept { forKey (key, [=] (PerNoteVoice& v) { v.setPitchBend (semitones); }); windsForKey (key, [=] (NoteExpression& e) { e.pitchBendSemis = semitones; }); }
    void setNotePressure  (NoteKey key, float value01) noexcept   { forKey (key, [=] (PerNoteVoice& v) { v.setPressure (value01); }); windsForKey (key, [=] (NoteExpression& e) { e.pressure = value01; }); }
    void setNoteTimbre    (NoteKey key, float value01) noexcept   { forKey (key, [=] (PerNoteVoice& v) { v.setTimbre (value01); }); windsForKey (key, [=] (NoteExpression& e) { e.timbre = value01; }); }
    void setNotePan       (NoteKey key, float panBipolar) noexcept { forKey (key, [=] (PerNoteVoice& v) { v.setPan (panBipolar); }); windsForKey (key, [=] (NoteExpression& e) { e.pan = panBipolar; }); }
    void setNoteVolume    (NoteKey key, float gain) noexcept      { forKey (key, [=] (PerNoteVoice& v) { v.setVolume (gain); }); windsForKey (key, [=] (NoteExpression& e) { e.volume = gain; }); }
    /** How a held note is blown at this moment, as in a phrase in parts (moveBowNotes): dB under its level, and how much of the vibrato it has. */
    void setNoteBlown     (NoteKey key, float dB, float vibrato) noexcept
    {
        PerNoteVoice::Moves to; to.levelDb = dB * (targets.winds.on ? 1.0f - targets.hybrid.oneBreath : 1.0f); to.mod[(size_t) ModDest::cutoff] = 0.04f * dB;
        forKey (key, [&] (PerNoteVoice& v) { v.setMoves (to); }); windsForKey (key, [=] (NoteExpression& e) { e.swell = dB; e.vibrato = vibrato; });
    }

private:
    template <typename Fn> void forKey (NoteKey key, Fn&& fn) noexcept
    {
        if (bowshots.isHeldKey (key))
        {
            if (bowshots.isLeaderKey (key))
                bowshots.forEachSoundingKey ([&] (int32_t k) { forStruck (k, [&] (NoteKey own) { if (auto* v = findVoice (own)) fn (*v); }); });
            return;
        }
        forStruck (key, [&] (NoteKey own) { if (auto* v = findVoice (own)) fn (*v); });
    }

    /** The same for the players, with a guard: a value that is no number changes nothing. */
    template <typename Fn> void windsForKey (NoteKey key, Fn&& fn) noexcept
    {
        const auto safely = [&] (NoteExpression& e)
        {
            NoteExpression next = e; fn (next);
            if (std::isfinite (next.pitchBendSemis + next.pressure + next.timbre + next.pan + next.volume)) e = next;
        };
        if (bowshots.isHeldKey (key)) { if (bowshots.isLeaderKey (key)) bowshots.forEachSoundingKey ([&] (int32_t k) { forStruck (k, [&] (NoteKey own) { winds.forKey (own, safely); woods.forKey (own, safely); heights.forKey (own, safely); }); }); return; }
        forStruck (key, [&] (NoteKey own) { winds.forKey (own, safely); woods.forKey (own, safely); heights.forKey (own, safely); });
    }

    /** What a key has struck beside its own note (Hits.h): the rest of a chord, under keys that no host knows, and how long
        it still lasts where a key only strikes. */
    struct Struck { NoteKey key = kInvalidNoteKey, first = 0; int many = 0; float left = -1.0f; };      // many: notes beside its own; left: seconds, less than nothing where the key decides
    static constexpr int     kStruckMost = 48;
    static constexpr NoteKey kStruckKeys = -1000;
    std::array<Struck, (size_t) kStruckMost> struck {};
    int struckKeys = 0, struckNext = 0;
    Struck* struckBy (NoteKey key) noexcept { if (struckKeys > 0) for (auto& s : struck) if (s.key == key) return &s; return nullptr; }
    void forgetStruck() noexcept { for (auto& s : struck) s = {}; struckKeys = 0; }

    /** The note of a key, and with it whatever else that key has struck. */
    template <typename Fn> void forStruck (NoteKey key, Fn&& fn) noexcept
    {
        fn (key);
        if (const auto* s = struckBy (key)) for (int i = 0; i < s->many; ++i) fn (s->first - i);
    }

    /** A key goes down: one note, or the chord it is asked for; and where a key only strikes, all of it ends by itself. */
    void strikeKey (NoteKey key, int midiNote, float velocity01, const NoteExpression& expr) noexcept
    {
        const auto& H = targets.hits;
        // Keys struck together are one blow of one orchestra: the first has all of its players, the others share the rest of them. (Four whole orchestras took up to twice a core.)
        shares = blowAge < kBlow && (H.chord != 0 || targets.orchestra.strikes() || targets.orchestra.woods > 0.0f || targets.orchestra.high > 0.0f);
        if (! shares) blowAge = 0.0f;
        if (H.chord == 0 && ! H.oneShot && struckKeys == 0) { startVoice (key, midiNote, velocity01, rounded (expr, midiNote)); behind (key, midiNote, velocity01, expr, true); return; }
        if (auto* s = struckBy (key)) letGo (*s, 0.5f);                                  // (the same key again: its old notes end)
        if (H.chord == 0 && ! H.oneShot) { startVoice (key, midiNote, velocity01, rounded (expr, midiNote)); behind (key, midiNote, velocity01, expr, true); return; }
        const auto chord = HitVoicing::of (H.chord);
        const auto& a = targets.engineA;
        auto& s = struck[(size_t) struckNext];
        if (s.key != kInvalidNoteKey) letGo (s, 0.5f);
        s = { key, kStruckKeys - struckNext * HitVoicing::kMost, chord.many - 1, H.oneShot ? std::max (0.05f, a.ampAttack + a.ampDecay) : -1.0f };
        struckNext = (struckNext + 1) % kStruckMost;
        ++struckKeys;
        auto ofIt = expr;
        ofIt.part = chord.level();
        if (H.oneShot && ofIt.lasts <= 0.0f) ofIt.lasts = s.left;                        // (the players know how long they have)
        for (int i = 0; i < chord.many; ++i)
        {
            const NoteKey own = i == 0 ? key : s.first - (i - 1);
            startVoice (own, std::clamp (midiNote + chord.semis[i], 0, 127), velocity01, rounded (ofIt, midiNote + chord.semis[i]));
            behind (own, std::clamp (midiNote + chord.semis[i], 0, 127), velocity01, ofIt, i == 0);
        }
    }

    /** With Weight the low brass is rounder: its overtones make room for the strings and the drums. */
    NoteExpression rounded (NoteExpression e, int note) const noexcept { if (targets.orchestra.weight > 0.0f) e.timbre = std::max (0.0f, e.timbre - 0.45f * targets.orchestra.weight * clampf ((58.0f - (float) note) * 0.1f, 0.0f, 1.0f)); return e; }
    /** Who strikes behind the brass (Orchestra.h). first: the key's own note, not one of its chord. */
    void behind (NoteKey key, int note, float velocity01, const NoteExpression& expr, bool first) noexcept
    {
        const auto& O = targets.orchestra;
        const float velocity = clampf (velocity01, 0.0f, 1.0f);
        if (O.strikes())
        {
            orchestra.noteOn (key, note, velocity, O, expr.part, expr.pitchBendSemis + targets.expression.masterTuneSemis, first, expr.lasts, shares);
            if (first) { leadKey = key; leadLeft = O.lead; }
        }
        // (the woodwinds stand an octave over the brass, and leave the basses to them)
        if (O.woods > 0.0f && (first || note >= 48)) { setWoods (0.0f); woods.noteOn (key, O.top > 0.0f && note >= 60 && note < 72 ? note + 24 : note < 72 ? note + 12 : note, velocity, expr, 0.0f, shares); }     // (Top: the high ones go up where nobody covers them)
        // (trumpets and horns where a score has them in a tutti: up to an octave over the chord. They have nothing to do before the hit, and come in with it)
        const int up = note < 72 ? note + 12 : note;
        if (O.high > 0.0f && (first || note >= 48) && up >= 57 && up <= 84) { setHeights (0.0f); heights.noteOn (key, up, velocity, expr, O.lead, shares); }
    }
    void setWoods (float breath) noexcept { woods.setParameters (behindThem (kWoodwinds, breath)); }
    void setHeights (float breath) noexcept { auto w = behindThem (kWindHigh, breath); w.players = std::min (w.players, 0.5f); w.bright += 0.25f; heights.setParameters (w); }
    WindParams behindThem (int who, float breath) const noexcept
    {
        WindParams w = targets.winds;
        w.on = true; w.choice = who; w.other = -1; w.mute = 0; w.muteOpen = 0.0f; w.chamber = 0.0f;
        w.stage = std::min (1.0f, w.stage + 0.15f); w.blow = breath; w.tune = targets.expression.masterTuneSemis;
        const auto& a = targets.engineA;
        w.filter = { a.filterType, a.cutoffHz, a.cutoffHomeHz, a.resonance, a.keyTrack, 0.0f, 0.0f };
        if (targets.orchestra.held > 0.0f) w.vibrato = std::max (w.vibrato, 0.75f);         // (beside bows that swing nobody blows a straight pipe)
        return w;
    }
    static constexpr int kWoodwinds = kWindFirstGroup + 8;                  // Orchestral Woodwinds
    void letGo (Struck& s, float releaseVelocity01) noexcept
    {
        const auto was = s;
        s = {}; --struckKeys;
        releaseVoice (was.key, releaseVelocity01);
        for (int i = 0; i < was.many; ++i) releaseVoice (was.first - i, releaseVelocity01);
    }
    void letKeyGo (NoteKey key, float releaseVelocity01) noexcept
    {
        auto* s = struckBy (key);
        if (leadLeft > 0.0f && key == leadKey && (s == nullptr || s->left < 0.0f)) { leadLeft = 0.0f; orchestra.callOff(); }       // (up before the hit has come: there is none)
        if (s == nullptr)          releaseVoice (key, releaseVelocity01);
        else if (s->left < 0.0f)   letGo (*s, releaseVelocity01);                         // (else it plays to its end)
    }

    void startVoice (NoteKey key, int midiNote, float velocity01, const NoteExpression& expr) noexcept
    {
        ++ageCounter;
        if (targets.winds.on) winds.noteOn (key, midiNote, clampf (velocity01, 0.0f, 1.0f), expr, 0.0f, shares);

        PerNoteVoice* chosen = findVoice (key);   // same key re-used: retrigger in place
        if (chosen == nullptr)
            for (auto& v : voices)
                if (! v.isActive()) { chosen = &v; break; }

        if (chosen != nullptr)
        {
            chosen->start (key, midiNote, velocity01, expr, ageCounter);
            newestVoice = chosen;
            return;
        }

        // All voices busy: steal (last-note priority - the new note always wins).
        PerNoteVoice* victim = nullptr;

        for (auto& v : voices)   // 1) quietest releasing voice
            if (v.isReleasing() && (victim == nullptr || v.getLevel() < victim->getLevel()))
                victim = &v;

        if (victim == nullptr)   // 2) oldest held voice
            for (auto& v : voices)
                if (victim == nullptr || v.getAge() < victim->getAge())
                    victim = &v;

        victim->steal (key, midiNote, velocity01, expr, ageCounter);
        newestVoice = victim;
    }

    void releaseVoice (NoteKey key, float releaseVelocity01) noexcept
    {
        winds.noteOff (key); woods.noteOff (key); heights.noteOff (key);
        if (auto* v = findVoice (key, true))
            v->release (releaseVelocity01);
    }

public:
    void allNotesOff() noexcept
    {
        forgetStruck();
        int count = 0;
        bowshots.stopAll (bowEvents, count);
        for (auto& v : voices) if (v.isHeld()) v.release();
        winds.allNotesOff(); woods.allNotesOff(); heights.allNotesOff();
    }

    /** Bowshots Play / Pause / Stop (0 stop, 1 play, 2 pause). Audio thread. */
    void setBowshotsDeck (int deck) noexcept { bowshots.requestDeck (deck); }
    /** Stop was pressed in the host, also when its song was not running (a song that stops running is noticed without it). */
    void stopBowshotsWithSong() noexcept { stopTrying(); bowshots.stopWithSong(); }

    /** Panic: fast-fade every voice and clear all delay / grain buffers. */
    void panic() noexcept
    {
        bowshots.reset();
        triedCount = 0;
        tried = 0.0f;
        effects.flush();
        fxExtras.reset();
        for (auto& v : voices) v.kill();
        ensemble.reset();
        winds.reset(); woods.reset(); heights.reset(); orchestra.reset(); blowAge = 1.0e9f;
        granular.reset(); horn.reset();
        gate.reset();
        hall.reset();
        forgetStruck();
    }

    /** Everything that keeps sound starts clean. Notes that sound stop; the settings stay. */
    void recover() noexcept
    {
        ++recoveries;
        engineRecoveryTotal().fetch_add (1, std::memory_order_relaxed);
        for (auto& v : voices) v.hardReset();
        effects.flush();
        fxExtras.reset();
        ensemble.reset();
        winds.reset(); woods.reset(); heights.reset(); orchestra.reset(); blowAge = 1.0e9f;
        granular.reset(); horn.reset();
        gate.reset();
        saturation.reset();
        limiter.reset();
        hall.reset();
        forgetStruck();
        toneEnv = 0.0f;
        applyTargets (true);
    }

    //==============================================================================
    void render (float* left, float* right, int numSamples) noexcept
    {
        std::fill (left, left + numSamples, 0.0f);
        std::fill (right, right + numSamples, 0.0f);

        const auto& L = targets.layers;
        ModDestValues addedToAll {};

        for (int pos = 0; pos < numSamples; pos += kControlBlock)
        {
            const int n = std::min (kControlBlock, numSamples - pos);
            float* l = left + pos;
            float* r = right + pos;
            const float dt = (float) n / sr;

            // Safety net: a sample that is not a number would stay in the delays and filters for
            // good. The limiter turns it into silence, so nothing would show at the output: the
            // synth would just be quiet until it is reloaded. So the buses are checked along the
            // way, and a bad one starts everything clean (this block is silent, the next one plays).
            auto clean = [] (const float* a, const float* b, int count) noexcept
            {
                float sum = 0.0f;
                for (int i = 0; i < count; ++i) sum += a[i] * 0.0f + b[i] * 0.0f;   // 0 for numbers, not-a-number otherwise
                return std::isfinite (sum);
            };
            auto startClean = [&] { recover(); std::fill (l, l + n, 0.0f); std::fill (r, r + n, 0.0f); };

            if (tried > 0.0f && (tried -= dt) <= 0.0f) stopTrying();
            blowAge += dt;
            if (leadLeft > 0.0f) leadLeft -= dt;
            // On the beat: whoever blows holds back on the way, takes a breath in the last moment, and is there with everybody else.
            const float holds = targets.orchestra.onBeat && leadLeft > 0.004f ? (leadLeft < 0.09f ? 0.12f : 0.36f) : 1.0f;
            onTheWay = holds == 1.0f && onTheWay > 0.999f ? 1.0f : onTheWay + (holds - onTheWay) * (1.0f - std::exp (-dt * (holds == 1.0f ? 250.0f : 60.0f)));
            if (struckKeys > 0) for (auto& s : struck) if (s.left >= 0.0f && (s.left -= dt) < 0.0f) letGo (s, 0.5f);

            // ---- Global modulation -----------------------------------------------
            GlobalModState g;
            for (size_t i = 0; i < 2; ++i)
            {
                const auto& lp = targets.lfo[i];
                const float v = (lp.sync && playing) ? lfos[i].locked (lp, ppq) : lfos[i].advance (lp, dt, bpm);
                (i == 0 ? g.lfo1 : g.lfo2) = v;
            }
            g.modWheel = modWheel;
            const double blockBeats = (double) dt * (double) bpm / 60.0;
            const double gateBeatPos = playing ? ppq : freeBeats;
            ppq += blockBeats;
            freeBeats += blockBeats;

            // ---- Bowshots phrase player --------------------------------------------
            {
                const bool bowOn = targets.bowshots.on != 0;
                if (bowOn != bowWasOn)
                {
                    if (bowOn)   // keys already down join in as Bowshots keys
                    {
                        for (auto& v : voices)
                            if (v.isActive() && v.isHeld() && v.getKey() >= 0 && v.getKey() < BowshotsPlayer::kKeyBase)
                            {
                                bowshots.keyDown (v.getKey(), v.getNote(), 0.8f, false);
                                if (auto* s = struckBy (v.getKey())) letGo (*s, 0.5f);
                                else { winds.noteOff (v.getKey()); woods.noteOff (v.getKey()); heights.noteOff (v.getKey()); v.release(); }
                            }
                    }
                    else         // keys still down play as plain notes again
                    {
                        bowshots.forEachDownKey ([this] (int32_t k, int note, float vel) { strikeKey (k, note, vel, ofPhrase()); });
                        int count = 0;
                        bowshots.keysOff (bowEvents, count);
                        performBowEvents (count);
                    }
                    bowWasOn = bowOn;
                }
                performBowEvents (bowshots.advance (targets.bowshots, playing, gateBeatPos, blockBeats, bowEvents));
                if (const bool moves = targets.bowshots.anyLane() || targets.bowshots.isPlayed(); moves || bowMoves) { moveBowNotes(); bowMoves = moves; }
            }

            ModDestValues globalMod {};
            {
                const ModSourceValues* voiceSrc = (newestVoice != nullptr && newestVoice->isActive())
                                                    ? &newestVoice->getSourceValues() : nullptr;
                for (const auto& slot : targets.modulation.matrix)
                {
                    if (slot.source == ModSource::none || slot.dest == ModDest::none || isPerVoiceDest (slot.dest))
                        continue;
                    float src = 0.0f;
                    if (slot.source == ModSource::lfo1)          src = g.lfo1;
                    else if (slot.source == ModSource::lfo2)     src = g.lfo2;
                    else if (slot.source == ModSource::modWheel) src = g.modWheel;
                    else if (voiceSrc != nullptr)                src = (*voiceSrc)[(size_t) slot.source];
                    globalMod[(size_t) slot.dest] += src * slot.amount * modDestScale (slot.dest);
                }
            }

            // Automation of a phrase, in what is one for the whole sound (a step takes a hundredth of a second)
            {
                static constexpr std::pair<BowMove, ModDest> kForAll[] = { { BowMove::tone, ModDest::toneMorph }, { BowMove::muteOpen, ModDest::muteOpen }, { BowMove::granular, ModDest::granularMix }, { BowMove::ensemble, ModDest::ensembleMix } };
                for (size_t i = 0; i < bowMoveOfAll.size(); ++i)
                {
                    const float to = targets.bowshots.anyLane() ? bowshots.getMoveOfAll (kForAll[i].first) : 0.0f;
                    auto& now = bowMoveOfAll[i];
                    if (to == 0.0f && now == 0.0f) continue;
                    now += (1.0f - std::exp (-dt / 0.01f)) * (to - now);
                    if (to == 0.0f && std::abs (now) < 1.0e-5f) now = 0.0f;
                    globalMod[(size_t) kForAll[i].second] += now;
                }
            }

            addedToAll = globalMod;

            // ---- Layer levels from the XY pad -------------------------------------
            const float x = clampf (L.xyX + globalMod[(size_t) ModDest::xyX], 0.0f, 1.0f);
            const float y = clampf (L.xyY + globalMod[(size_t) ModDest::xyY], 0.0f, 1.0f);
            const bool  windsOn = targets.winds.on;
            const float windTarget  = windsOn ? std::sin (y * kPi * 0.5f) : 0.0f;
            const float synthTarget = ! windsOn ? 1.0f : y >= 0.9999f ? 0.0f : std::cos (y * kPi * 0.5f);   // all the way up is the players alone
            const float granTarget    = clampf (L.granularMix * std::min (1.0f, 2.0f * x)
                                                + globalMod[(size_t) ModDest::granularMix], 0.0f, 0.4f);
            sSynth.setTarget (synthTarget);
            sWinds.setTarget (windTarget);
            sGranSend.setTarget (granTarget);

            const float synthGain   = sSynth.next();
            const float windGain    = sWinds.next();
            const float granSend    = sGranSend.next();
            g.synthHeard = synthGain > 1.0e-5f || synthTarget > 0.0f;

            // ---- Engine A: voices --------------------------------------------------
            EngineAParams a = targets.engineA;
            a.cutoffHz         = std::exp2 (sCutoff.next());   // smoothed in log domain
            a.cutoffHomeHz     = std::exp2 (sHome.next());
            a.resonance        = sRes.next();
            a.sawLevel         = sSaw.next();
            a.subLevel         = sSub.next();
            a.detuneCents      = sDetune.next();
            a.driftAmount      = sDrift.next();
            a.filterEnvOctaves = sFenv.next();
            a.section          = sSection.next();
            a.breath           = sBreath.next();
            ExpressionParams expr = targets.expression;
            expr.synthVibratoCents = sSynthVib.next();

            const auto& H = targets.hybrid;
            const float oneBreath = windsOn ? sOneBreath.next() : 0.0f, startFrom = windsOn ? H.start : 0.0f;
            for (auto& v : voices)
                if (v.isActive()) v.breatheWith (windsOn ? winds.breathFor (v.getKey()) : KeyBreath {}, oneBreath, startFrom, H.startTime);

            for (auto& v : voices)
                v.render (a, expr, targets.modulation, g, l, r, n);

            for (int i = 0; i < n; ++i) { l[i] *= kVoiceMixGain; r[i] *= kVoiceMixGain; }
            if (faultForTest) { l[0] = r[0] = std::numeric_limits<float>::quiet_NaN(); faultForTest = false; }
            if (! clean (l, r, n)) { startClean(); continue; }     // the voices

            // ---- The synth through a bell -------------------------------------------
            {
                const int played = targets.winds.choice, first = played >= kWindFirstGroup && played < kWindFirstGroup + kWindGroups ? windGroups()[played - kWindFirstGroup].row[0].instrument : played < kWindInstruments ? played : (int) idHorn;
                const int bell = H.bell > 0 ? std::min (H.bell - 1, kWindInstruments - 1) : std::max (0, first), mute = targets.winds.mute;
                const float open = mute == (int) WindMute::plunger || mute == (int) WindMute::harmon ? 1.0f - 0.85f * clampf (targets.winds.muteOpen + globalMod[(size_t) ModDest::muteOpen], 0.0f, 1.0f) : 1.0f;
                horn.process (l, r, n, g.synthHeard ? H.horn : 0.0f, H.brass, bell, windMuteCurve (mute, (int) windInstruments()[bell].family), open);
            }

            // ---- The players -------------------------------------------------------
            float wl[kControlBlock] = {}, wr[kControlBlock] = {};
            const float morph = sMorph.next();
            if (windsOn || winds.isActive())
            {
                toneLfoPhase += L.toneLfoRateHz * dt;
                toneLfoPhase -= std::floor (toneLfoPhase);
                float envNow = 0.0f;
                if (L.toneEnvSource > 0)
                {
                    const auto src = L.toneEnvSource == 1 ? ModSource::filterEnv : L.toneEnvSource == 2 ? ModSource::ampEnv : ModSource::modEnv;
                    for (auto& v : voices) if (v.isActive()) envNow = std::max (envNow, v.getSourceValues()[(size_t) src]);
                }
                toneEnv += (envNow - toneEnv) * (1.0f - std::exp (-dt / 0.012f));
                WindParams w = targets.winds;
                w.morph = clampf (morph + 0.5f * L.toneLfoDepth * std::sin (kTwoPi * toneLfoPhase) + globalMod[(size_t) ModDest::toneMorph]
                                  + (L.toneEnvSource > 0 ? L.toneEnvAmount * toneEnv : 0.0f), 0.0f, 1.0f);
                w.muteOpen = clampf (w.muteOpen + globalMod[(size_t) ModDest::muteOpen], 0.0f, 1.0f);
                w.blow = globalMod[(size_t) ModDest::breath];
                w.tune = targets.expression.masterTuneSemis;
                w.start = H.start; w.startTime = H.startTime;
                currentToneMorph = w.morph;
                w.filter = { a.filterType, a.cutoffHz, a.cutoffHomeHz, a.resonance, a.keyTrack, a.filterEnvOctaves, a.velocityToCutoff * a.velocitySens };
                w.beside = clampf (synthGain * 6.0f, 0.0f, 1.0f);
                winds.setParameters (w);
                for (auto& v : voices)                                       // what the matrix does to a note, it does to its players
                    if (v.isActive() && v.isHeld())
                    {
                        const auto& m = v.getAddedModulation();
                        winds.modulate (v.getKey(), m[(size_t) ModDest::pitch], m[(size_t) ModDest::volume], m[(size_t) ModDest::cutoff]);
                    }
                for (auto& v : voices) if (v.isActive()) winds.filterWith (v.getKey(), v.getPlayersOctaves(), v.getFilterEnvLevel());
                winds.render (wl, wr, n);
                if (const float g = targets.orchestra.playersGain() * onTheWay; g != 1.0f) for (int i = 0; i < n; ++i) { wl[i] *= g; wr[i] *= g; }
                if (! clean (wl, wr, n)) { startClean(); continue; }
            }
            else currentToneMorph = clampf (morph, 0.0f, 1.0f);

            // ---- The rest of the orchestra (Orchestra.h) ---------------------------
            if (woods.isActive())
            {
                setWoods (globalMod[(size_t) ModDest::breath]);
                for (auto& v : voices) if (v.isActive() && v.isHeld()) { const auto& m = v.getAddedModulation(); woods.modulate (v.getKey(), m[(size_t) ModDest::pitch], m[(size_t) ModDest::volume], m[(size_t) ModDest::cutoff]); }
                float bl[kControlBlock] = {}, br[kControlBlock] = {};
                woods.render (bl, br, n);
                const float g = 0.8f * OrchestraParams::gain (targets.orchestra.woods) * dbToGain (4.0f * targets.orchestra.top) * onTheWay;
                for (int i = 0; i < n; ++i) { wl[i] += g * bl[i]; wr[i] += g * br[i]; }
            }
            if (heights.isActive())
            {
                setHeights (globalMod[(size_t) ModDest::breath]);
                for (auto& v : voices) if (v.isActive() && v.isHeld()) { const auto& m = v.getAddedModulation(); heights.modulate (v.getKey(), m[(size_t) ModDest::pitch], m[(size_t) ModDest::volume], m[(size_t) ModDest::cutoff]); }
                float bl[kControlBlock] = {}, br[kControlBlock] = {};
                heights.render (bl, br, n);
                const float g = 0.8f * OrchestraParams::gain (targets.orchestra.high);
                for (int i = 0; i < n; ++i) { wl[i] += g * bl[i]; wr[i] += g * br[i]; }
            }
            if (orchestra.isActive())
            {
                for (auto& v : voices) if (v.isActive()) orchestra.bend (v.getKey(), v.getExpression().pitchBendSemis + v.getAddedModulation()[(size_t) ModDest::pitch] + targets.expression.masterTuneSemis);
                float bl[kControlBlock] = {}, br[kControlBlock] = {};
                orchestra.render (bl, br, n);
                filterOrchestra (bl, br, n);
                for (int i = 0; i < n; ++i) { wl[i] += bl[i]; wr[i] += br[i]; }
                if (! clean (wl, wr, n)) { startClean(); continue; }
            }
            else orcFiltered = -1.0f;                                      // (the next hit begins with the filter where it is)

            for (int i = 0; i < n; ++i) { l[i] *= synthGain; r[i] *= synthGain; wl[i] *= windGain * kWindMixGain; wr[i] *= windGain * kWindMixGain; }
            float pl[kControlBlock], pr[kControlBlock];                               // (the players by themselves, for the grains)
            std::copy (wl, wl + n, pl); std::copy (wr, wr + n, pr);
            if (L.windsInEnsemble)
                for (int i = 0; i < n; ++i) { l[i] += wl[i]; r[i] += wr[i]; wl[i] = wr[i] = 0.0f; }

            // ---- Engine B: ensemble on the synth ---------------------------------
            EnsembleParams ens = targets.ensemble;
            ens.mix = clampf (ens.mix * std::min (1.0f, 2.0f * (1.0f - x)) + globalMod[(size_t) ModDest::ensembleMix], 0.0f, 1.0f);
            ensemble.setParameters (ens);
            ensemble.process (l, r, n);
            float sl[kControlBlock], sr2[kControlBlock];                              // (and the synth)
            std::copy (l, l + n, sl); std::copy (r, r + n, sr2);
            for (int i = 0; i < n; ++i) { l[i] += wl[i]; r[i] += wr[i]; }

            // ---- Granular pad send (always records, plays when > 0) ---------------
            float gl[kControlBlock] = {}, gr[kControlBlock] = {};
            GranularParams gp;
            gp.grainSeconds    = L.grainSeconds;
            gp.pitchSemis      = L.granularPitch;
            gp.overlap         = L.granularDensity;
            gp.positionSeconds = L.granularSpread;
            gp.positionMod     = globalMod[(size_t) ModDest::granularPosition];
            gp.lowpassHz       = 4000.0f;
            granular.setParameters (gp);
            granular.process (L.grainsFrom == 1 ? sl : L.grainsFrom == 2 ? pl : l, L.grainsFrom == 1 ? sr2 : L.grainsFrom == 2 ? pr : r, gl, gr, n, granSend > 1.0e-4f);
            for (int i = 0; i < n; ++i)
            {
                l[i] += gl[i] * granSend * kGranularGain;
                r[i] += gr[i] * granSend * kGranularGain;
            }

            if (! clean (l, r, n)) { startClean(); continue; }                             // ensemble, grains

            // ---- Trance gate -------------------------------------------------------
            gate.process (targets.gate, l, r, n, gateBeatPos, bpm);

            // ---- The hall behind a hit ---------------------------------------------
            sTail.setTarget (targets.hits.tail);
            hall.process (sTail.next(), l, r, n);

            // ---- FX suite (order chosen by the user) -------------------------------
            effects.order.store (targets.fx.order, std::memory_order_relaxed);
            effects.process (l, r, n, targets.fx.v.data(), (double) bpm);

            if (! clean (l, r, n)) { startClean(); continue; }                             // gate, effects

            // ---- Master bus --------------------------------------------------------
            saturation.process (l, r, n);

            const float out = sOutGain.next();
            for (int i = 0; i < n; ++i) { l[i] *= out; r[i] *= out; }

            limiter.process (l, r, n, targets.master.ceilingDb);

            if (! clean (l, r, n)) startClean();                                           // saturation, limiter
        }

        // The newest note's envelopes, for the playhead in the envelope editor.
        const bool sounding = newestVoice != nullptr && newestVoice->isActive();
        const AdsrEnvelope* envs[3] = { sounding ? &newestVoice->getAmpEnv() : nullptr, sounding ? &newestVoice->getFilterEnv() : nullptr,
                                        sounding ? &newestVoice->getModEnv() : nullptr };
        for (size_t i = 0; i < 3; ++i)
        {
            envelopeViews[i].stage.store (envs[i] != nullptr ? (int) envs[i]->getStage() : 0, std::memory_order_relaxed);
            envelopeViews[i].level.store (envs[i] != nullptr ? envs[i]->getLevel() : 0.0f, std::memory_order_relaxed);
            envelopeViews[i].releaseStart.store (envs[i] != nullptr ? envs[i]->getReleaseStart() : 0.0f, std::memory_order_relaxed);
        }

        // What modulation adds to the knobs, for the arcs around them.
        ModDestValues added = addedToAll;
        if (sounding)
        {
            const auto& own = newestVoice->getAddedModulation();
            for (size_t d = 0; d < added.size(); ++d) added[d] += own[d];      // (a destination is either a note's or everyone's)
            added[(size_t) ModDest::cutoff] = newestVoice->getCutoffOctaves (targets.engineA);
        }
        for (size_t d = 0; d < added.size(); ++d) modView.added[d].store (added[d], std::memory_order_relaxed);
        modView.limiter.store (limiter.getGain(), std::memory_order_relaxed);
    }

    /** 0 amp, 1 filter, 2 mod envelope of the newest note (any thread may read it). */
    const EnvelopeView& getEnvelopeView (int which) const noexcept { return envelopeViews[(size_t) std::min (2, std::max (0, which))]; }

    /** What modulation adds to the knobs now (any thread may read it). */
    const ModView& getModView() const noexcept { return modView; }

    /** How often the safety net had to start the engine clean (0 in a healthy run; tests check it). */
    int getRecoveryCount() const noexcept { return recoveries; }
    /** For the tests only: puts one not-a-number into the voice bus of the next block. */
    void injectFaultForTest() noexcept { faultForTest = true; }

    //==============================================================================
    // Introspection (UI, tests).
    /** Everybody who blows right now: the brass in front, the woodwinds and the high brass behind it. */
    int countPlayers() const noexcept { return winds.countPlayers() + woods.countPlayers() + heights.countPlayers(); }
    int getNumActiveVoices() const noexcept
    {
        int count = 0;
        for (auto& v : voices) count += v.isActive() ? 1 : 0;
        return count;
    }

    const PerNoteVoice* getVoiceForKey (NoteKey key) const noexcept
    {
        for (auto& v : voices)
            if (v.isActive() && v.getKey() == key)
                return &v;
        return nullptr;
    }

    /** True while a key still has a use: a voice is playing it (held or releasing), or Bowshots
        holds it as a key. Wrappers that own their voices (FL Studio) hand a note back once false. */
    bool isKeyAlive (NoteKey key) const noexcept
    {
        return getVoiceForKey (key) != nullptr || winds.isKeyAlive (key) || woods.isKeyAlive (key) || heights.isKeyAlive (key) || bowshots.isDownKey (key);
    }

    const std::array<PerNoteVoice, kNumVoices>& getVoices() const noexcept { return voices; }
    float getCurrentToneMorph() const noexcept { return currentToneMorph; }
    const WindBand& getWinds() const noexcept { return winds; }
    int   getGateStep() const noexcept            { return gate.getCurrentStep(); }
    /** Beats into the Bowshots pass that plays now, or -1. */
    float getBowshotsPosition() const noexcept    { return bowshots.getPosition(); }
    int   getBowshotsDeck() const noexcept        { return bowshots.getDeck(); }
    long  getBowshotsPass() const noexcept        { return bowshots.getPassIndex(); }
    int   getBowshotsRootPc() const noexcept      { return bowshots.getRootPc(); }
    int   getBowshotsChordMinor() const noexcept  { return bowshots.getChordMinor(); }
    /** Compressor meters (UI): per band input level and gain change in dB. */
    const fx::Compressor& getCompressor() const noexcept { return effects.comp; }
    /** Hear one compressor band by itself (-1 = all). Safe from any thread. */
    void setCompressorSolo (int band) noexcept { effects.comp.solo.store (band); }

private:
    NoteExpression ofPhrase() const noexcept { NoteExpression e; e.colour = phraseColour; return e; }
    /** What a note of the phrase says beside its pitch: in parts it has a colour of its own, and there, and for players
        who read their notes, how long it will be held. (A synth alone plays the older phrases without lengths.) */
    NoteExpression ofPhrase (const BowEvent& ev) const noexcept
    {
        auto e = ofPhrase();
        if (ev.colour >= 0) e.colour = ev.colour;
        e.straight = ev.straight;
        e.pan = ev.pan;
        if (ev.colour >= 0 || targets.winds.on) e.lasts = ev.beats * 60.0f / std::max (1.0f, bpm);
        return e;
    }

    /** Hands every note of the phrase what the lanes of its automation make of it now. A note that has been let go keeps the last. */
    void moveBowNotes() noexcept
    {
        std::array<std::pair<NoteKey, PerNoteVoice::Moves>, BowshotsPlayer::kMaxSounding> all {};
        std::array<float, BowshotsPlayer::kMaxSounding> blown {}, vibrato {}; vibrato.fill (1.0f);
        size_t count = 0;
        bowshots.forEachSoundingKey ([&] (int32_t k) { if (count < all.size()) all[count++].first = (NoteKey) k; });
        bowshots.forEachMove ([&] (int32_t k, int lane, float v)
        {
            for (size_t i = 0; i < count; ++i)
            {
                if (all[i].first != (NoteKey) k) continue;
                auto& to = all[i].second;
                switch ((BowMove) targets.bowshots.lanes()[lane].target)
                {
                    case BowMove::cutoff:      to.mod[(size_t) ModDest::cutoff]      += v; break;
                    case BowMove::resonance:   to.mod[(size_t) ModDest::resonance]   += v; break;
                    case BowMove::pan:         to.mod[(size_t) ModDest::pan]         += v; break;
                    case BowMove::volume:      to.mod[(size_t) ModDest::volume]      += v; break;
                    case BowMove::breath:      blown[i] += v; break;
                    case BowMove::modX:        to.timbre   += v; break;
                    case BowMove::modY:        to.pressure += v; break;
                    default: break;
                }
            }
        });
        // How a note of a phrase in parts is played: a swell is breath, so the tone goes with it, and the vibrato
        // grows through the note. (A synth that breathes with its player has it from there.)
        if (targets.bowshots.isPlayed())
            bowshots.forEachTouch ([&] (int32_t k, const BowTouch& touch, float t, float)
            {
                for (size_t i = 0; i < count; ++i)
                {
                    if (all[i].first != (NoteKey) k) continue;
                    auto& to = all[i].second; const float under = bowArmAt (touch.arm, t);
                    to.levelDb = under * (targets.winds.on ? 1.0f - targets.hybrid.oneBreath : 1.0f); blown[i] += under;
                    to.mod[(size_t) ModDest::cutoff]      += 0.04f * under;
                    if (touch.arm != 0) vibrato[i] = 0.55f + 0.65f * std::min (1.0f, 1.25f * t);
                }
            });
        for (size_t i = 0; i < count; ++i)
        {
            if (auto* v = findVoice (all[i].first)) v->setMoves (all[i].second);
            for (auto* band : { &winds, &woods, &heights }) band->forKey (all[i].first, [&] (NoteExpression& x) { x.swell = blown[i]; x.vibrato = vibrato[i]; });
        }
    }

    void performBowEvents (int numEvents) noexcept
    {
        for (int e = 0; e < numEvents; ++e)
        {
            const auto& ev = bowEvents[(size_t) e];
            if (ev.type == BowEvent::Type::noteOn)       strikeKey (ev.key, ev.note, ev.value, ofPhrase (ev));
            else if (ev.type == BowEvent::Type::noteOff) letKeyGo (ev.key, ev.value);
            else
            {
                forStruck (ev.key, [&] (NoteKey own)
                {
                    if (auto* v = findVoice (own)) v->setVolume (ev.value);
                    for (auto* band : { &winds, &woods, &heights }) band->forKey (own, [&ev] (NoteExpression& x) { x.volume = ev.value; });
                });
            }
        }
    }

    PerNoteVoice* findVoice (NoteKey key, bool heldOnly = false) noexcept
    {
        for (auto& v : voices)
            if (v.isActive() && v.getKey() == key && (! heldOnly || v.isHeld()))
                return &v;
        return nullptr;
    }

    void applyTargets (bool snap) noexcept
    {
        const auto& a = targets.engineA;
        const auto& L = targets.layers;
        const std::pair<LinearSmoother*, float> pairs[] = {
            { &sCutoff, std::log2 (std::max (20.0f, a.cutoffHz)) }, { &sHome, std::log2 (std::max (20.0f, a.cutoffHomeHz > 0.0f ? a.cutoffHomeHz : a.cutoffHz)) }, { &sRes, a.resonance }, { &sSaw, a.sawLevel },
            { &sSub, a.subLevel }, { &sDetune, a.detuneCents }, { &sDrift, a.driftAmount },
            { &sFenv, a.filterEnvOctaves }, { &sOutGain, dbToGain (targets.master.outputGainDb) },
            { &sMorph, targets.winds.morph }, { &sOneBreath, targets.hybrid.oneBreath },
            { &sSection, a.section }, { &sBreath, a.breath }, { &sSynthVib, targets.expression.synthVibratoCents }
        };

        for (auto& [s, v] : pairs)
        {
            if (snap) s->reset (v);
            else      s->setTarget (v);
        }

        if (snap)
        {
            const float y = clampf (L.xyY, 0.0f, 1.0f), x = clampf (L.xyX, 0.0f, 1.0f);
            sWinds.reset (targets.winds.on ? std::sin (y * kPi * 0.5f) : 0.0f);
            sSynth.reset (! targets.winds.on ? 1.0f : y >= 0.9999f ? 0.0f : std::cos (y * kPi * 0.5f));
            sGranSend.reset (clampf (L.granularMix * std::min (1.0f, 2.0f * x), 0.0f, 0.4f));
            ensemble.setParameters (targets.ensemble, true);
        }

        saturation.setDrive (targets.master.driveDb, snap);
        winds.setParameters (targets.winds);          // (a note that comes before the next block is for the players that are set now)
    }

    /** Cutoff and Type for strings and drums. It rests where the preset has Cutoff, as it does for the players (ToneFilter.h). */
    void filterOrchestra (float* l, float* r, int n) noexcept
    {
        const auto& a = targets.engineA;
        const float home = std::max (45.0f, a.cutoffHomeHz > 0.0f ? a.cutoffHomeHz : a.cutoffHz), moved = std::log2 (std::max (20.0f, a.cutoffHz) / home);
        const bool  rests = isLowpass (a.filterType) && moved > -0.01f;
        if (orcFiltered < 0.0f) { orcFiltered = rests ? 0.0f : 1.0f; orcCurve.reset(); for (auto& side : orcState) for (auto& s : side) s = {}; }
        if (rests && orcFiltered <= 0.0f) { orcCurve.reset(); for (auto& side : orcState) for (auto& s : side) s = {}; return; }
        const float down = clampf (std::log (std::max (40.0f, a.cutoffHz) / 40.0f) / std::max (0.1f, std::log (home / 40.0f)), 0.0f, 1.0f);
        orcCurve.setBlock (a.filterType, isLowpass (a.filterType) ? 60.0f * std::pow (300.0f, down) : a.cutoffHz, a.resonance, sr, n);
        const float to = rests ? 0.0f : 1.0f, step = (to > orcFiltered ? 1.0f : -1.0f) / (0.03f * sr);
        for (int i = 0; i < n; ++i)
        {
            if (orcFiltered != to) orcFiltered = clampf (orcFiltered + step, 0.0f, 1.0f);
            l[i] += orcFiltered * (orcCurve.process (l[i], orcState[0], i) - l[i]);
            r[i] += orcFiltered * (orcCurve.process (r[i], orcState[1], i) - r[i]);
        }
    }

    static constexpr float kVoiceMixGain = 0.3f;
    static constexpr float kWindMixGain  = 0.6f;
    static constexpr float kGranularGain = 1.6f;   // grains lose level to windowing and the 4 kHz LP

    float sr = 48000.0f;
    std::array<PerNoteVoice, kNumVoices> voices;
    PerNoteVoice* newestVoice = nullptr;
    Ensemble ensemble;
    WindBand winds, woods, heights;                     // the players, the woodwinds behind them, trumpets and horns over them
    Orchestra orchestra;
    ToneCurve orcCurve; ToneCurve::State orcState[2][2]; float orcFiltered = 0.0f;
    /** Hit on the beat: the whole way to it is as long as the song's beats say. */
    void onBeat() noexcept
    {
        auto& O = targets.orchestra;
        if (! O.onBeat || asked.lead < 0.15f) return;
        O.lead = asked.lead; O.lead = O.leadAt (bpm);
        targets.engineA.ampDecay = asked.ampDecay + O.lead - asked.lead; targets.modulation.modEnvDecay = asked.modEnvDecay * O.lead / asked.lead;
    }
    struct { float lead = 0.0f, ampDecay = 0.0f, modEnvDecay = 0.0f; } asked;
    NoteKey leadKey = kInvalidNoteKey; float leadLeft = 0.0f, onTheWay = 1.0f;
    static constexpr float kBlow = 0.06f; float blowAge = 1.0e9f; bool shares = false;      // seconds since the first key of a blow, and whether this one shares its players (strikeKey)
    GranularLayer granular;
    SynthHorn horn;
    std::array<EnvelopeView, 3> envelopeViews;
    ModView modView;
    TapeSaturation saturation;
    SoftLimiter limiter;
    std::array<Lfo, 2> lfos;
    TranceGate gate;
    HitHall hall;
    LinearSmoother sTail;
    BowshotsPlayer bowshots;
    int  phraseColour = -1;                  // the colour of the notes of a Bowshots phrase (see NoteExpression)
    BowshotsPlayer::Events bowEvents {};
    bool bowWasOn = false;
    std::array<float, 4> bowMoveOfAll {};    // what the automation of a phrase adds to the tone, the mute, the grains and the ensemble
    bool bowMoves = false;
    fx::Effects effects;
    FxExtras fxExtras;
    double freeBeats = 0.0;
    EngineParameters targets;
    uint64_t ageCounter = 0;

    static constexpr int     kMostTried = 4;
    static constexpr NoteKey kTryKey  = -3;             // the keys of tryKeys, downwards from here: no host has such ones
    int   triedCount = 0;                    // how many of them are held, and for how much longer
    float tried = 0.0f;

    float bpm = 120.0f, modWheel = 0.0f;
    double ppq = 0.0;
    bool playing = false;
    float toneLfoPhase = 0.0f, currentToneMorph = 0.0f, toneEnv = 0.0f;
    int recoveries = 0;
    bool faultForTest = false;

    LinearSmoother sCutoff, sHome, sRes, sSaw, sSub, sDetune, sDrift, sFenv, sOutGain,
                   sSynth, sWinds, sGranSend, sMorph, sOneBreath, sSection, sBreath, sSynthVib;
};

} // namespace vaskikas::dsp
