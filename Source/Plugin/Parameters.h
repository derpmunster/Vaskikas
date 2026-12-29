/*
  ==============================================================================
    Vaskikas - Parameters.h

    All automatable parameters (IDs are stable: presets and host automation
    depend on them, never rename one). Values are stored in real units (Hz,
    seconds, dB, cents) so .preset files are human-readable.
  ==============================================================================
*/
#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "../DSP/VaskikasEngine.h"

namespace vaskikas
{

namespace ParamIDs
{
    // Engine A - oscillators
    inline constexpr auto sawLevel     = "sawLevel";
    inline constexpr auto subLevel     = "subLevel";
    inline constexpr auto detune       = "detune";
    inline constexpr auto drift        = "drift";
    // Engine A - filter
    inline constexpr auto cutoff       = "cutoff";
    inline constexpr auto resonance    = "resonance";
    inline constexpr auto keyTrack     = "keyTrack";
    inline constexpr auto filterEnvAmt = "filterEnvAmt";
    inline constexpr auto fAttack      = "fAttack";
    inline constexpr auto fDecay       = "fDecay";
    inline constexpr auto fSustain     = "fSustain";
    inline constexpr auto fRelease     = "fRelease";
    // Engine A - amp
    inline constexpr auto ampAttack    = "ampAttack";
    inline constexpr auto ampDecay     = "ampDecay";
    inline constexpr auto ampSustain   = "ampSustain";
    inline constexpr auto ampRelease   = "ampRelease";
    inline constexpr auto velSens      = "velSens";
    // Engine B - ensemble
    inline constexpr auto ensMix       = "ensMix";
    inline constexpr auto ensRate      = "ensRate";
    inline constexpr auto ensDepth     = "ensDepth";
    // Per-note expression
    inline constexpr auto mpeEnabled   = "mpeEnabled";
    inline constexpr auto bendRange    = "bendRange";
    inline constexpr auto masterBend   = "masterBend";
    inline constexpr auto atCutoff     = "atCutoff";
    inline constexpr auto atVibrato    = "atVibrato";
    inline constexpr auto timbreCutoff = "timbreCutoff";
    inline constexpr auto vibratoRate  = "vibratoRate";
    // Engine C - granular pad send
    inline constexpr auto granMix      = "granMix";
    inline constexpr auto grainSize    = "grainSize";
    inline constexpr auto granPitch    = "granPitch";
    inline constexpr auto granDensity  = "granDensity";
    inline constexpr auto granSpread   = "granSpread";
    // The players: who plays, and the second instrument their tone can go over to
    inline constexpr auto windOn       = "windOn";
    inline constexpr auto windWho      = "windWho";
    inline constexpr auto windOther    = "windOther";
    inline constexpr auto toneMorph    = "toneMorph";
    inline constexpr auto toneLfoRate  = "toneLfoRate";
    inline constexpr auto toneLfoDepth = "toneLfoDepth";
    inline constexpr auto toneEnvSrc   = "toneEnvSrc";
    inline constexpr auto toneEnvAmt   = "toneEnvAmt";
    // How they play. "windLane1" .. "windLane16": what a note does by its color (or MIDI channel)
    inline juce::String windLane (int i) { return "windLane" + juce::String (i + 1); }
    inline constexpr auto windFrill    = "windFrill";
    inline constexpr auto windFrills   = "windFrills";
    inline constexpr auto windMute     = "windMute";
    inline constexpr auto windMuteOpen = "windMuteOpen";
    inline constexpr auto windVibrato  = "windVibrato";
    inline constexpr auto windVibDelay = "windVibDelay";
    inline constexpr auto windDynamics = "windDynamics";
    inline constexpr auto windBright   = "windBright";
    inline constexpr auto windAir      = "windAir";
    inline constexpr auto windSlur     = "windSlur";
    inline constexpr auto windOverlap  = "windOverlap";
    inline constexpr auto windLungs    = "windLungs";
    inline constexpr auto windHuman    = "windHuman";
    inline constexpr auto windTuning   = "windTuning";
    inline constexpr auto windPlayers  = "windPlayers";
    inline constexpr auto windStage    = "windStage";
    inline constexpr auto windEnds     = "windEnds";
    inline constexpr auto windEnsemble = "windEnsemble";
    inline constexpr auto windEndsThin = "windEndsThin";
    inline constexpr auto windChamber  = "windChamber";
    // Players and synth as one (Hybrid.h)
    inline constexpr auto hybBreath    = "hybBreath";
    inline constexpr auto hybHorn      = "hybHorn";
    inline constexpr auto hybBell      = "hybBell";
    inline constexpr auto hybBrass     = "hybBrass";
    inline constexpr auto hybStart     = "hybStart";
    inline constexpr auto hybStartTime = "hybStartTime";
    inline constexpr auto granFrom     = "granFrom";
    // Pipe organ (stop n: "orgStop1" ...)
    inline juce::String orgStop (int i) { return "orgStop" + juce::String (i + 1); }
    inline constexpr auto orgSplit     = "orgSplit";
    inline constexpr auto orgSwell     = "orgSwell";
    inline constexpr auto orgTremulant = "orgTremulant";
    inline constexpr auto orgTremRate  = "orgTremRate";
    inline constexpr auto orgWind      = "orgWind";
    inline constexpr auto orgChiff     = "orgChiff";
    inline constexpr auto orgMistuned  = "orgMistuned";
    inline constexpr auto orgAir       = "orgAir";
    inline constexpr auto orgSpeech    = "orgSpeech";
    // XY pad
    inline constexpr auto xyX          = "xyX";
    inline constexpr auto xyY          = "xyY";
    // Modulation (LFO n: "lfo1Shape" ..., matrix slot n: "mod1Src", "mod1Dst", "mod1Amt")
    inline constexpr auto modEnvA      = "modEnvA";
    inline constexpr auto modEnvD      = "modEnvD";
    inline constexpr auto modEnvS      = "modEnvS";
    inline constexpr auto modEnvR      = "modEnvR";
    inline juce::String lfoShape (int i) { return "lfo" + juce::String (i + 1) + "Shape"; }
    inline juce::String lfoRate  (int i) { return "lfo" + juce::String (i + 1) + "Rate"; }
    inline juce::String lfoSync  (int i) { return "lfo" + juce::String (i + 1) + "Sync"; }
    inline juce::String lfoDiv   (int i) { return "lfo" + juce::String (i + 1) + "Div"; }
    inline juce::String modSrc   (int i) { return "mod" + juce::String (i + 1) + "Src"; }
    inline juce::String modDst   (int i) { return "mod" + juce::String (i + 1) + "Dst"; }
    inline juce::String modAmt   (int i) { return "mod" + juce::String (i + 1) + "Amt"; }
    // Trance gate ("gateStep1" .. "gateStep16")
    inline constexpr auto gateOn       = "gateOn";
    inline constexpr auto gateDiv      = "gateDiv";
    inline constexpr auto gateSteps    = "gateSteps";
    inline constexpr auto gateDepth    = "gateDepth";
    inline constexpr auto gateLength   = "gateLength";
    inline constexpr auto gateSwing    = "gateSwing";
    inline constexpr auto gateAttack   = "gateAttack";
    inline constexpr auto gateRelease  = "gateRelease";
    inline juce::String gateStep (int i) { return "gateStep" + juce::String (i + 1); }
    // Bowshots
    inline constexpr auto bowOn        = "bowOn";
    inline constexpr auto bowPhrase    = "bowPhrase";
    inline constexpr auto bowRate      = "bowRate";
    inline constexpr auto bowSwell     = "bowSwell";
    inline constexpr auto bowLegato    = "bowLegato";
    inline constexpr auto bowOctave    = "bowOctave";
    inline constexpr auto bowLatch     = "bowLatch";     // shown as "Hold" (keeps playing after you let go)
    inline constexpr auto bowKey       = "bowKey";
    inline constexpr auto bowScale     = "bowScale";
    inline constexpr auto bowSwing     = "bowSwing";
    inline constexpr auto bowLoose     = "bowLoose";
    inline constexpr auto bowFlair     = "bowFlair";
    inline constexpr auto bowSeed      = "bowSeed";
    // Flair parts n = 1..4 (Fills, Variations, Repeats, Breaths): "bowF1Every", "bowF1Len", "bowF1Pos", "bowF1Amt"
    inline juce::String bowFlairEvery (int i) { return "bowF" + juce::String (i + 1) + "Every"; }
    inline juce::String bowFlairLen   (int i) { return "bowF" + juce::String (i + 1) + "Len"; }
    inline juce::String bowFlairPos   (int i) { return "bowF" + juce::String (i + 1) + "Pos"; }
    inline juce::String bowFlairAmt   (int i) { return "bowF" + juce::String (i + 1) + "Amt"; }
    inline constexpr auto bowAuto      = "bowAuto";      // as written, off, or the lanes below
    // Automation, lanes n = 1..4: "bowL1To", "bowL1Shape", "bowL1Over", "bowL1Amt"
    inline juce::String bowLaneTo     (int i) { return "bowL" + juce::String (i + 1) + "To"; }
    inline juce::String bowLaneShape  (int i) { return "bowL" + juce::String (i + 1) + "Shape"; }
    inline juce::String bowLaneOver   (int i) { return "bowL" + juce::String (i + 1) + "Over"; }
    inline juce::String bowLaneAmt    (int i) { return "bowL" + juce::String (i + 1) + "Amt"; }
    // FX suite: IDs come from dsp::fx::kFxParams[].id and dsp::fx::kFxOnIds[]
    // Master
    inline constexpr auto spread       = "spread";
    inline constexpr auto saturation   = "saturation";
    inline constexpr auto outputGain   = "outputGain";

    // Envelope bends (-1..1 per segment): "ampCurveA", "fCurveD", "modCurveR", ...
    inline juce::String envCurve (int envelope, int segment)   // envelope 0 amp, 1 filter, 2 mod; segment 0 attack, 1 decay, 2 release
    {
        static const char* const env[] = { "amp", "f", "mod" };
        static const char* const seg[] = { "A", "D", "R" };
        return juce::String (env[envelope]) + "Curve" + seg[segment];
    }
    // More of the synth: how many oscillators play a note, noise and a harder start, and a vibrato of its own
    inline constexpr auto synSection   = "synSection";
    inline constexpr auto synBreath    = "synBreath";
    inline constexpr auto synVibrato   = "synVibrato";
    inline constexpr auto filterType   = "filterType";
    // What makes a hit of one key (Hits.h)
    inline constexpr auto hitChord     = "hitChord";
    inline constexpr auto hitOneShot   = "hitOneShot";
    inline constexpr auto hitTail      = "hitTail";
    // Who strikes behind the brass (Orchestra.h)
    inline constexpr auto orcWoods     = "orcWoods";
    inline constexpr auto orcStrings   = "orcStrings";
    inline constexpr auto orcTimpani   = "orcTimpani";
    inline constexpr auto orcDrum      = "orcDrum";
    inline constexpr auto orcCymbals   = "orcCymbals";
    inline constexpr auto orcLength    = "orcLength";
    inline constexpr auto orcLead      = "orcLead";
    inline constexpr auto orcWeight    = "orcWeight";
    inline constexpr auto orcTop       = "orcTop";
    inline constexpr auto orcLeft      = "orcLeft";
    inline constexpr auto orcPlayers   = "orcPlayers";
    inline constexpr auto orcTremble   = "orcTremble";
    inline constexpr auto orcOnBeat    = "orcOnBeat";
    inline constexpr auto orcHeld      = "orcHeld";
    inline constexpr auto orcHigh      = "orcHigh";
}

juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

/** Caches raw parameter pointers so the audio thread can read them lock-free. */
class ParameterReader
{
public:
    explicit ParameterReader (juce::AudioProcessorValueTreeState& apvts);

    /** Fills the engine parameter struct from the current parameter values. A value that is no number
        (a host can send one) is first put back to what its parameter has when nothing is set: in the
        engine it would stay in the filters and delays for good, and the synth would be silent until it
        is loaded again. */
    void read (dsp::EngineParameters& out) const noexcept;

    bool mpeEnabled() const noexcept       { return mpe->load() > 0.5f; }
    int  perNoteBendRange() const noexcept { return (int) std::lround (bend->load()); }
    int  masterBendRange() const noexcept  { return (int) std::lround (masterBendRaw->load()); }

private:
    std::atomic<float>* get (juce::AudioProcessorValueTreeState& s, const juce::String& id);

    struct Kept { std::atomic<float>* value; float usual; };
    std::vector<Kept> kept;                                  // every parameter, and what it has when nothing is set

    std::atomic<float> *sawLevel, *subLevel, *detune, *drift, *cutoff, *resonance, *keyTrack, *filterEnvAmt,
                       *fAttack, *fDecay, *fSustain, *fRelease, *ampAttack, *ampDecay, *ampSustain, *ampRelease,
                       *velSens, *ensMix, *ensRate, *ensDepth, *mpe, *bend, *masterBendRaw, *atCutoff, *atVibrato,
                       *timbreCutoff, *vibratoRate, *spread, *saturation, *outputGain;

    std::atomic<float> *granMix, *grainSize, *granPitch, *granDensity, *granSpread,
                       *windOn, *windWho, *windOther, *toneMorph, *toneLfoRate, *toneLfoDepth, *toneEnvSrc, *toneEnvAmt,
                       *windFrill, *windFrills, *windMute, *windMuteOpen, *windVibrato, *windVibDelay, *windDynamics, *windBright, *windAir,
                       *windSlur, *windOverlap, *windLungs, *windHuman, *windTuning, *windPlayers, *windStage, *windEnds, *windEndsThin, *windChamber, *windEnsemble,
                       *hybBreath, *hybHorn, *hybBell, *hybBrass, *hybStart, *hybStartTime, *granFrom,
                       *orgSplit, *orgSwell, *orgTremulant, *orgTremRate, *orgWind, *orgChiff, *orgMistuned, *orgAir, *orgSpeech,
                       *xyX, *xyY, *modEnvA, *modEnvD, *modEnvS, *modEnvR,
                       *synSection, *synBreath, *synVibrato, *filterType, *hitChord, *hitOneShot, *hitTail,
                       *orcWoods, *orcStrings, *orcTimpani, *orcDrum, *orcCymbals, *orcLength, *orcLead, *orcWeight, *orcTop, *orcLeft, *orcPlayers, *orcTremble, *orcOnBeat, *orcHeld, *orcHigh;
    std::array<std::atomic<float>*, 16> windLane {};
    std::array<std::atomic<float>*, dsp::kOrganStops> orgStop {};
    std::array<std::array<std::atomic<float>*, 3>, 3> envCurve {};
    std::array<std::atomic<float>*, 2> lfoShape {}, lfoRate {}, lfoSync {}, lfoDiv {};
    std::array<std::atomic<float>*, dsp::kNumModSlots> modSrc {}, modDst {}, modAmt {};

    std::atomic<float> *gateOn, *gateDiv, *gateSteps, *gateDepth, *gateLength, *gateSwing, *gateAttack, *gateRelease;
    std::array<std::atomic<float>*, dsp::kGateMaxSteps> gateStep {};
    std::atomic<float> *bowOn, *bowPhrase, *bowRate, *bowSwell, *bowLegato, *bowOctave, *bowLatch,
                       *bowKey, *bowScale, *bowSwing, *bowLoose, *bowFlair, *bowSeed, *bowAuto;
    std::array<std::atomic<float>*, 4> bowFEvery {}, bowFLen {}, bowFPos {}, bowFAmt {}, bowLTo {}, bowLShape {}, bowLOver {}, bowLAmt {};

    std::array<std::atomic<float>*, dsp::fx::kNumFxParams> fxValue {};
    std::array<std::atomic<float>*, dsp::fx::kNumFx> fxOn {};
};

} // namespace vaskikas
