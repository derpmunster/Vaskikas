/*
  ==============================================================================
    Vaskikas - PerNoteVoice.h

    One playing note: Engine A DSP + all per-note expression state.

    Every voice is addressed by a host-independent 32-bit NOTE KEY:
      - MPE MIDI        : juce::MPENote::noteID
      - VST3            : Steinberg note id (Note Expression events)
      - FL Studio native: the voice handle FL passes to TriggerVoice()
    Per-note pitch, pressure, timbre, pan and volume are stored HERE, per
    voice, and are never mixed into a global value. There is no global pitch
    bend path in the engine at all: a host that bends one note can only ever
    reach that note's voice.
  ==============================================================================
*/
#pragma once

#include "EngineA.h"
#include "Hybrid.h"
#include "Modulation.h"

namespace vaskikas::dsp
{

using NoteKey = int32_t;
constexpr NoteKey kInvalidNoteKey = -1;

/** Raw per-note expression values as delivered by the host. */
struct NoteExpression
{
    float pitchBendSemis = 0.0f;   // per-note bend, already in semitones (+/-48 range)
    float pressure       = 0.0f;   // 0..1 (MPE channel pressure, poly AT, VST3 NE pressure)
    float timbre         = 0.5f;   // 0..1, 0.5 = neutral (MPE CC74 "slide", VST3 NE brightness)
    float pan            = 0.0f;   // -1..1 (FL per-note pan, VST3 NE pan)
    float volume         = 1.0f;   // linear gain, 1 = unity (FL per-note volume, VST3 NE volume)
    int   colour         = -1;     // 0..15: the note's colour in FL Studio, or its MIDI channel (-1: nobody has said). It says which part of the music the note belongs to
    float lasts          = 0.0f;   // seconds the note will be held, where the host knows it when the note starts (0: it does not)
    float part           = 1.0f;   // how much of its level the note has as one of a chord that a single key plays (Hits.h)
    bool  straight       = false;  // the players leave out every ornament here (a phrase of Bowshots says so)
    float swell          = 0.0f;   // dB: how much harder (or softer) the players blow this note at this moment, and ..
    float vibrato        = 1.0f;   // .. how much of their vibrato it has (both from a phrase of Bowshots in parts)
};

/** Global parameters that shape how per-note expression is applied. */
struct ExpressionParams
{
    float pressureToCutoffOct     = 2.0f;   // aftertouch -> filter cutoff (per-note)
    float pressureToVibratoCents  = 20.0f;  // aftertouch -> vibrato depth (per-note)
    float timbreToCutoffOct       = 1.5f;   // MPE Y / brightness -> cutoff (+/- this at extremes)
    float vibratoRateHz           = 5.0f;
    float baseVibratoCents        = 0.0f;
    float voiceSpread             = 0.3f;   // static stereo offset per voice (0..1)
    float masterTuneSemis         = 0.0f;   // fixed tuning offset (not a pitch bend)

    // Vibrato of the synth itself: every voice starts it a moment after the note, at its own speed and
    // depth, as a section of players does (the speed is the Vib Rate knob).
    float synthVibratoCents       = 0.0f;   // 0..40
};

/** Mod envelope + mod matrix routing. */
struct ModulationParams
{
    float modEnvAttack = 0.5f, modEnvDecay = 1.0f, modEnvSustain = 0.0f, modEnvRelease = 1.0f;
    float modEnvCurveA = 0.0f, modEnvCurveD = 0.0f, modEnvCurveR = 0.0f;
    ModMatrix matrix {};
};

/** Values shared by all voices for one control block. */
struct GlobalModState
{
    float lfo1 = 0.0f, lfo2 = 0.0f, modWheel = 0.0f;
    bool  synthHeard = true;    // false: the players have the notes to themselves, and the synth only keeps its envelopes going
};

class PerNoteVoice
{
public:
    void prepare (float sampleRate, int index) noexcept
    {
        sr = sampleRate;
        voiceIndex = index;
        engine.prepare (sr, index);

        const float controlRate = sr / (float) kControlBlock;
        bendSmoother    .prepare (controlRate, 5.0f);
        pressureSmoother.prepare (controlRate, 15.0f);
        timbreSmoother  .prepare (controlRate, 15.0f);
        panSmoother     .prepare (controlRate, 20.0f);
        volumeSmoother  .prepare (controlRate, 10.0f);

        modEnv.prepare (controlRate);
        modEnv.reset();

        Random r (0x51A7u * (uint32_t) (index + 7));
        randomSeed.setSeed (0xC0FFEEu ^ (uint32_t) (index * 7919 + 1));
        r.nextBipolar();
        vibratoRateJitter = 1.0f + r.nextBipolar() * 0.04f;
        spreadSide = ((index & 1) ? 1.0f : -1.0f) * (0.5f + 0.5f * r.nextUnipolar());
        vibratoPhase = r.nextUnipolar();
        synthVibDepth = 1.0f + r.nextBipolar() * 0.3f;
        synthVibDelay = 0.18f + 0.16f * r.nextUnipolar();
        synthVibRate  = 1.0f + r.nextBipolar() * 0.07f;
        key = kInvalidNoteKey;
        hasPending = false;
    }

    //==============================================================================
    /** Starts a note on this (idle or retriggered) voice. */
    void start (NoteKey newKey, int midiNote, float velocity01, const NoteExpression& expr, uint64_t age) noexcept
    {
        key        = newKey;
        note       = midiNote;
        velocity   = clampf (velocity01, 0.0f, 1.0f);
        expression = expr;
        startAge   = age;
        held       = true;
        hasPending = false;

        if (! engine.isActive())
        {
            // Fresh voice: jump smoothers to the initial values so the note
            // begins exactly where the host asked (important for slide notes
            // that start already bent).
            bendSmoother.reset (expr.pitchBendSemis);
            pressureSmoother.reset (expr.pressure);
            timbreSmoother.reset (expr.timbre);
            panSmoother.reset (expr.pan);
            volumeSmoother.reset (expr.volume);
            vibratoPhase = 0.0f;
            synthVibPhase = randomSeed.nextUnipolar();
            moved = false;
        }
        moveTo = {};         // (a voice that goes straight on to its next note gets there smoothly)

        noteSeconds = 0.0f; breathGain = 1.0f; breathNow = 0.0f; if (! follows) { breathSemis = 0.0f; }
        randomValue = randomSeed.nextBipolar();
        modEnv.noteOn();
        engine.startNote (velocity);
    }

    /** Voice stealing: fade this voice out over ~3 ms, then start the new note.
        The new key takes ownership immediately so expression updates for the
        new note are not lost during the fade. */
    void steal (NoteKey newKey, int midiNote, float velocity01, const NoteExpression& expr, uint64_t age) noexcept
    {
        engine.kill();
        key        = newKey;
        held       = true;
        startAge   = age;
        hasPending = true;
        pendingNote = midiNote;
        pendingVelocity = velocity01;
        expression = expr;
    }

    void release (float releaseVelocity01 = 0.5f) noexcept
    {
        held = false;
        if (hasPending)
        {
            // Released before the stolen voice finished fading: just drop it.
            hasPending = false;
            return;
        }
        // Note-off velocity / FL per-note release: 0.5 = as set, 0 = 1.4x longer, 1 = 0.7x.
        const float scale = std::exp2 ((0.5f - clampf (releaseVelocity01, 0.0f, 1.0f)) * 1.0f);
        engine.releaseNote (scale);
        modEnv.noteOff (scale);
    }

    void kill() noexcept      { held = false; hasPending = false; engine.kill(); }
    void hardReset() noexcept { held = false; hasPending = false; engine.hardReset(); key = kInvalidNoteKey; }

    //==============================================================================
    void setPitchBend (float semitones) noexcept   { if (std::isfinite (semitones)) expression.pitchBendSemis = clampf (semitones, -96.0f, 96.0f); }
    void setPressure  (float value01) noexcept     { if (std::isfinite (value01))   expression.pressure = clampf (value01, 0.0f, 1.0f); }
    void setTimbre    (float value01) noexcept     { if (std::isfinite (value01))   expression.timbre = clampf (value01, 0.0f, 1.0f); }
    void setPan       (float bipolar) noexcept     { if (std::isfinite (bipolar))   expression.pan = clampf (bipolar, -1.0f, 1.0f); }
    void setVolume    (float gain) noexcept        { if (std::isfinite (gain))      expression.volume = clampf (gain, 0.0f, 4.0f); }

    /** One Breath: the player who has the same key lends this voice their loudness (dB against a middle one) and the moves of their pitch.
        After the player has stopped, the voice stays where they left it. share: what Start From leaves it. */
    void breatheWith (const KeyBreath& b, float amount, float start, float startTime) noexcept
    {
        follows = amount > 0.0005f; share = hybridShare (start, noteSeconds, startTime, false);
        if (! b.found) { if (! follows) { breathGain = 1.0f; breathSemis = 0.0f; } return; }
        breathNow = clampf (1.0f + b.db * (1.0f / 30.0f), 0.0f, 1.3f);
        if (! follows) { breathGain = 1.0f; breathSemis = breathOctaves = 0.0f; ownVelocity = 1.0f; return; }
        breathGain = dbToGain (amount * clampf (b.db, -80.0f, 12.0f)); breathSemis = amount * b.semis; ownVelocity = 1.0f - amount;
        breathOctaves = amount * clampf (0.075f * b.db, -3.0f, 0.7f);
    }

    //==============================================================================
    bool     isActive() const noexcept    { return engine.isActive() || hasPending; }
    bool     isHeld() const noexcept      { return held; }
    bool     isReleasing() const noexcept { return isActive() && ! held; }
    NoteKey  getKey() const noexcept      { return key; }
    int      getNote() const noexcept     { return hasPending ? pendingNote : note; }
    uint64_t getAge() const noexcept      { return startAge; }
    int      getColour() const noexcept   { return expression.colour; }
    float    getLevel() const noexcept    { return engine.getLevel(); }
    const AdsrEnvelope& getAmpEnv() const noexcept    { return engine.getAmpEnv(); }
    const AdsrEnvelope& getFilterEnv() const noexcept { return engine.getFilterEnv(); }
    const AdsrEnvelope& getModEnv() const noexcept    { return modEnv; }

    /** Current pitch in fractional MIDI notes, without drift/detune (tests). */
    float getCurrentPitch() const noexcept { return (float) note + bendSmoother.get(); }
    float getDebugFrequency() const noexcept { return engine.getDebugFrequency(); }

    //==============================================================================
    /** Renders n (<= kControlBlock) samples, adding the synth into outL / outR. */
    void render (const EngineAParams& p, const ExpressionParams& ep, const ModulationParams& mp,
                 const GlobalModState& g, float* outL, float* outR, int n) noexcept
    {
        if (hasPending && ! engine.isActive())
        {
            const NoteExpression e = expression;
            start (key, pendingNote, pendingVelocity, e, startAge);
        }

        if (! engine.isActive())
            return;

        const float dt = (float) n / sr;
        noteSeconds += dt;

        // ---- Per-note expression (control rate, smoothed) -----------------------
        const float bend     = bendSmoother.process (expression.pitchBendSemis);
        float pressure = pressureSmoother.process (expression.pressure);
        float timbre   = timbreSmoother.process (expression.timbre);
        if (moved)   // (a step takes a hundredth of a second, so that it does not click)
        {
            const float go = 1.0f - std::exp (-dt / 0.01f);
            for (size_t i = 0; i < moveNow.mod.size(); ++i) moveNow.mod[i] += go * (moveTo.mod[i] - moveNow.mod[i]);
            moveNow.timbre   += go * (moveTo.timbre - moveNow.timbre);
            moveNow.pressure += go * (moveTo.pressure - moveNow.pressure);
            moveNow.levelDb  += go * (moveTo.levelDb - moveNow.levelDb);
            pressure = clampf (pressure + moveNow.pressure, 0.0f, 1.0f);
            timbre   = clampf (timbre + moveNow.timbre, 0.0f, 1.0f);
        }
        const float pan      = panSmoother.process (expression.pan);
        const float volume   = volumeSmoother.process (expression.volume);

        // ---- Mod sources for this voice -----------------------------------------
        modEnv.setParameters (mp.modEnvAttack, mp.modEnvDecay, mp.modEnvSustain, mp.modEnvRelease,
                              mp.modEnvCurveA, mp.modEnvCurveD, mp.modEnvCurveR);
        sources[(size_t) ModSource::none]     = 0.0f;
        sources[(size_t) ModSource::lfo1]     = g.lfo1;
        sources[(size_t) ModSource::lfo2]     = g.lfo2;
        sources[(size_t) ModSource::modEnv]   = modEnv.process();
        sources[(size_t) ModSource::velocity] = velocity;
        sources[(size_t) ModSource::pressure] = pressure;
        sources[(size_t) ModSource::timbre]   = (timbre - 0.5f) * 2.0f;
        sources[(size_t) ModSource::modWheel] = g.modWheel;
        sources[(size_t) ModSource::keyTrack] = clampf (((float) note - 60.0f) / 48.0f, -1.0f, 1.0f);
        sources[(size_t) ModSource::random]   = randomValue;
        sources[(size_t) ModSource::filterEnv] = engine.getFilterEnvLevel();
        sources[(size_t) ModSource::ampEnv]    = engine.getLevel();
        sources[(size_t) ModSource::breath]    = breathNow;

        ModDestValues mod {};
        for (const auto& slot : mp.matrix)
            if (slot.source != ModSource::none && isPerVoiceDest (slot.dest))
                mod[(size_t) slot.dest] += sources[(size_t) slot.source] * slot.amount * modDestScale (slot.dest);
        if (moved)
            for (size_t i = 0; i < mod.size(); ++i) mod[i] += moveNow.mod[i];

        // ---- Vibrato: pressure-driven (per note) and the synth's own ----------
        vibratoPhase += ep.vibratoRateHz * vibratoRateJitter * dt;
        if (vibratoPhase >= 1.0f) vibratoPhase -= 1.0f;
        const float vibCents = ep.baseVibratoCents + pressure * ep.pressureToVibratoCents;
        float vibrato = std::sin (kTwoPi * vibratoPhase) * vibCents * 0.01f;

        if (ep.synthVibratoCents > 0.0f)
        {
            synthVibPhase += ep.vibratoRateHz * synthVibRate * dt;
            if (synthVibPhase >= 1.0f) synthVibPhase -= 1.0f;
            const float fadeIn = clampf ((noteSeconds - synthVibDelay) / 0.45f, 0.0f, 1.0f);
            vibrato += std::sin (kTwoPi * synthVibPhase) * ep.synthVibratoCents * synthVibDepth * fadeIn * fadeIn * 0.01f;
        }

        VoiceModulation m;
        m.pitchNote     = (float) note + ep.masterTuneSemis + bend + vibrato + mod[(size_t) ModDest::pitch] + breathSemis;
        m.cutoffOctaves = pressure * ep.pressureToCutoffOct
                        + (timbre - 0.5f) * 2.0f * ep.timbreToCutoffOct
                        + mod[(size_t) ModDest::cutoff] + breathOctaves;
        added = mod;
        addedOctaves = m.cutoffOctaves;

        const float velGain = dbToGain (-24.0f * p.velocitySens * (1.0f - velocity) * ownVelocity) * breathGain * share;
        const float modVol  = clampf (1.0f + mod[(size_t) ModDest::volume], 0.0f, 2.0f) * (moved && moveNow.levelDb != 0.0f ? dbToGain (moveNow.levelDb) : 1.0f);
        float gl, gr;
        equalPowerPan (pan + spreadSide * ep.voiceSpread * 0.35f + mod[(size_t) ModDest::pan], gl, gr);
        m.gainL = gl * velGain * volume * modVol * expression.part;
        m.gainR = gr * velGain * volume * modVol * expression.part;

        EngineAParams a = p;
        a.resonance   = clampf (p.resonance + mod[(size_t) ModDest::resonance], 0.0f, 0.95f);
        a.driftAmount = clampf (p.driftAmount + mod[(size_t) ModDest::drift], 0.0f, 1.0f);

        if (g.synthHeard) engine.render (a, m, outL, outR, n);
        else              engine.idle (a, n);
    }

    /** Automation of a Bowshots phrase: what it adds to this note, beside anything the player, the host or the mod matrix does.
        All of it is handed over anew in every control block; a note that never gets any is worked out as if there were none. */
    struct Moves { ModDestValues mod {}; float timbre = 0.0f, pressure = 0.0f, levelDb = 0.0f; };
    void setMoves (const Moves& to) noexcept { moveTo = to; if (! moved) { moveNow = to; moved = true; } }

    /** This voice's mod source values from its last render (for global destinations). */
    const ModSourceValues& getSourceValues() const noexcept { return sources; }

    /** What the mod matrix added to this voice in its last render, and how many octaves its cutoff stands from the
        knob (matrix, pressure, slide, envelope, key follow and velocity). For the window. */
    const ModDestValues& getAddedModulation() const noexcept { return added; }
    const NoteExpression& getExpression() const noexcept { return expression; }
    /** The same for the filter of its players: what pressure, brightness and the matrix add (the rest is the filter's own, see OvertoneFilter), and the envelope. */
    float getPlayersOctaves() const noexcept { return addedOctaves - breathOctaves; }
    float getFilterEnvLevel() const noexcept { return engine.getFilterEnvLevel(); }
    float getCutoffOctaves (const EngineAParams& p) const noexcept
    {
        return addedOctaves + p.keyTrack * ((float) note - 60.0f) * (1.0f / 12.0f)
             + engine.getFilterEnvLevel() * p.filterEnvOctaves + velocity * p.velocityToCutoff * p.velocitySens;
    }

private:
    float sr = 48000.0f;
    int   voiceIndex = 0;

    NoteKey  key = kInvalidNoteKey;
    int      note = 60;
    float    velocity = 1.0f;
    uint64_t startAge = 0;
    bool     held = false;
    NoteExpression expression;

    bool  hasPending = false;
    int   pendingNote = 60;
    float pendingVelocity = 1.0f;

    EngineAVoice engine;
    AdsrEnvelope modEnv;
    OnePoleSmoother bendSmoother, pressureSmoother, timbreSmoother, panSmoother, volumeSmoother;
    Random randomSeed;
    ModSourceValues sources {};
    ModDestValues   added {};
    float addedOctaves = 0.0f;
    Moves moveTo, moveNow;               // Bowshots automation
    bool  moved = false;

    bool  follows = false;
    float breathGain = 1.0f, breathNow = 0.0f, breathSemis = 0.0f, breathOctaves = 0.0f, ownVelocity = 1.0f, share = 1.0f;
    float noteSeconds = 0.0f, randomValue = 0.0f, spreadSide = 0.0f;
    float vibratoPhase = 0.0f, vibratoRateJitter = 1.0f;
    float synthVibPhase = 0.0f, synthVibRate = 1.0f, synthVibDepth = 1.0f, synthVibDelay = 0.2f;
};

} // namespace vaskikas::dsp
