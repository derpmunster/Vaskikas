/*
  ==============================================================================
    Vaskikas - Parameters.cpp
  ==============================================================================
*/
#include "Parameters.h"

namespace vaskikas
{

namespace
{
    using Range = juce::NormalisableRange<float>;
    using Attr  = juce::AudioParameterFloatAttributes;

    Range skewed (float lo, float hi, float centre, float step = 0.0f)
    {
        Range r (lo, hi, step);
        r.setSkewForCentre (centre);
        return r;
    }

    // Values can be typed (click a knob's read-out, double-click a number field). What is typed
    // may have a unit or not, and a comma for the decimal point. "nan" and "inf" are numbers to
    // the one that reads the text: here they are words like any other, and count as nothing.
    float typedNumber (const juce::String& text)
    {
        const float v = text.replaceCharacter (',', '.').trimStart().getFloatValue();
        return std::isfinite (v) ? v : 0.0f;
    }

    Attr withLabel (const juce::String& label, int decimals = 2)
    {
        return Attr().withLabel (label)
                     .withStringFromValueFunction ([decimals, label] (float v, int)
                     {
                         return label.isEmpty() ? juce::String (v, decimals) : juce::String (v, decimals) + " " + label;
                     })
                     .withValueFromStringFunction ([] (const juce::String& t) { return typedNumber (t); });
    }

    Attr seconds()
    {
        return Attr().withLabel ("s").withStringFromValueFunction ([] (float v, int)
        {
            return v < 1.0f ? juce::String (juce::roundToInt (v * 1000.0f)) + " ms"
                            : juce::String (v, 2) + " s";
        })
        .withValueFromStringFunction ([] (const juce::String& t)
        {
            const float v = typedNumber (t);
            const auto lower = t.toLowerCase();
            if (lower.contains ("ms")) return v * 0.001f;
            if (lower.containsChar ('s')) return v;
            return v > 30.0f ? v * 0.001f : v;      // a bare number: 250 means ms, 2.5 means seconds
        });
    }

    Attr hertz()
    {
        return Attr().withLabel ("Hz").withStringFromValueFunction ([] (float v, int)
        {
            return v < 10.0f   ? juce::String (v, 2) + " Hz"
                 : v < 100.0f  ? juce::String (v, 1) + " Hz"
                 : v < 1000.0f ? juce::String (juce::roundToInt (v)) + " Hz"
                               : juce::String (v / 1000.0f, 2) + " kHz";
        })
        .withValueFromStringFunction ([] (const juce::String& t)
        {
            return typedNumber (t) * (t.toLowerCase().containsChar ('k') ? 1000.0f : 1.0f);
        });
    }

    Attr percent()
    {
        return Attr().withLabel ("%").withStringFromValueFunction ([] (float v, int)
        {
            return juce::String (juce::roundToInt (v * 100.0f)) + " %";
        })
        .withValueFromStringFunction ([] (const juce::String& t) { return typedNumber (t) * 0.01f; });
    }

    /** A percentage with a word after it for where on the knob it is ("55 %  Violas"). */
    Attr named (std::vector<std::pair<float, juce::String>> upTo)
    {
        return Attr().withLabel ("%").withStringFromValueFunction ([upTo] (float v, int)
        {
            juce::String name;
            for (auto& [limit, n] : upTo) { name = n; if (v <= limit) break; }
            return juce::String (juce::roundToInt (v * 100.0f)) + " %  " + name;
        })
        .withValueFromStringFunction ([] (const juce::String& t) { return typedNumber (t) * 0.01f; });
    }

    /** Exponential range (TapparSAW's "Log" kind): value = lo * (hi / lo) ^ normalised. */
    Range logRange (float lo, float hi)
    {
        return Range (lo, hi,
                      [] (float a, float b, float n) { return a * std::pow (b / a, n); },
                      [] (float a, float b, float v) { return std::log (v / a) / std::log (b / a); },
                      [] (float a, float b, float v) { return juce::jlimit (a, b, v); });
    }

    Attr fxAttr (const dsp::fx::FxParamInfo& info)
    {
        const juce::String unit (info.unit);
        if (unit == "%")  return info.kind == dsp::fx::FxKind::bipolar
                                   ? Attr().withLabel ("%").withStringFromValueFunction ([] (float v, int) { return std::abs (v) < 0.005f ? juce::String ("C") : (v < 0 ? "L " : "R ") + juce::String (juce::roundToInt (std::abs (v) * 100.0f)); })
                                           .withValueFromStringFunction ([] (const juce::String& t)
                                           {
                                               const auto u = t.trim().toUpperCase();
                                               if (u.startsWithChar ('C')) return 0.0f;
                                               const float v = std::abs (typedNumber (u.trimCharactersAtStart ("LR "))) * 0.01f;
                                               return u.startsWithChar ('L') || u.startsWithChar ('-') ? -v : v;
                                           })
                                   : percent();
        if (unit == "Hz") return hertz();
        if (unit == "ms") return Attr().withLabel ("ms").withStringFromValueFunction ([] (float v, int) { return v < 10.0f ? juce::String (v, 1) + " ms" : v < 1000.0f ? juce::String (juce::roundToInt (v)) + " ms" : juce::String (v / 1000.0f, 2) + " s"; })
                                 .withValueFromStringFunction ([] (const juce::String& t) { const auto l = t.toLowerCase(); return typedNumber (t) * (l.containsChar ('s') && ! l.contains ("ms") ? 1000.0f : 1.0f); });
        if (unit == "s")  return Attr().withLabel ("s").withStringFromValueFunction ([] (float v, int) { return juce::String (v, v < 10.0f ? 2 : 1) + " s"; })
                                 .withValueFromStringFunction ([] (const juce::String& t) { return typedNumber (t) * (t.toLowerCase().contains ("ms") ? 0.001f : 1.0f); });
        if (unit == ":1") return Attr().withLabel (":1").withStringFromValueFunction ([] (float v, int) { return juce::String (v, 1) + ":1"; })
                                 .withValueFromStringFunction ([] (const juce::String& t) { return typedNumber (t); });
        if (unit == "dB") return withLabel ("dB", 1);
        return withLabel ("", 2);
    }
}

juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout()
{
    using namespace ParamIDs;
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> p;

    auto addFloat = [&p] (const juce::String& id, const juce::String& name, Range range, float def, Attr attr)
    {
        p.push_back (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { id, 1 }, name, range, def, std::move (attr)));
    };

    // ---- Engine A: oscillators ----------------------------------------------------
    addFloat (sawLevel, "Saw Level",   Range (0.0f, 1.0f),  1.0f,  percent());
    addFloat (subLevel, "Sub Level",   Range (0.0f, 1.0f),  0.3f,  percent());
    addFloat (detune,   "Detune",      Range (0.0f, 12.0f), 6.0f,  withLabel ("cents", 1));
    addFloat (drift,    "Drift",       Range (0.0f, 1.0f),  0.5f,  percent());

    // ---- Engine A: filter ---------------------------------------------------------
    addFloat (cutoff,       "Cutoff",       skewed (40.0f, 18000.0f, 1500.0f), 3500.0f, hertz());
    addFloat (resonance,    "Resonance",    Range (0.0f, 0.2f),  0.08f, withLabel ("", 3));
    addFloat (keyTrack,     "Key Track",    Range (0.0f, 1.0f),  0.4f,  percent());
    addFloat (filterEnvAmt, "Filter Env",   Range (0.0f, 5.0f),  1.0f,  withLabel ("oct", 2));
    addFloat (fAttack,      "Filter Attack",  skewed (0.005f, 5.0f, 0.4f), 0.3f, seconds());
    addFloat (fDecay,       "Filter Decay",   skewed (0.01f,  5.0f, 0.6f), 0.8f, seconds());
    addFloat (fSustain,     "Filter Sustain", Range (0.0f, 1.0f), 0.5f, percent());
    addFloat (fRelease,     "Filter Release", skewed (0.05f,  8.0f, 1.2f), 1.2f, seconds());

    // ---- Engine A: amp ------------------------------------------------------------
    // The brief asks for attack 80-800 ms and release 0.4-2 s on string patches;
    // the knob ranges are wider so pads (4 s release) and plucks also work.
    addFloat (ampAttack,  "Attack",   skewed (0.005f, 5.0f, 0.4f), 0.25f, seconds());
    addFloat (ampDecay,   "Decay",    skewed (0.01f,  5.0f, 0.6f), 0.3f,  seconds());
    addFloat (ampSustain, "Sustain",  Range (0.0f, 1.0f), 0.8f, percent());
    addFloat (ampRelease, "Release",  skewed (0.05f,  8.0f, 1.2f), 1.0f,  seconds());
    addFloat (velSens,    "Velocity", Range (0.0f, 1.0f), 0.4f, percent());

    // ---- Engine B: BBD ensemble ---------------------------------------------------
    addFloat (ensMix,   "Ensemble Mix",   Range (0.0f, 1.0f), 0.5f, percent());
    addFloat (ensRate,  "Ensemble Rate",  skewed (0.05f, 1.2f, 0.4f), 0.4f, withLabel ("Hz", 2));
    addFloat (ensDepth, "Ensemble Depth", Range (1.0f, 4.0f), 2.5f, withLabel ("ms", 2));

    // ---- Per-note expression ------------------------------------------------------
    p.push_back (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { mpeEnabled, 1 }, "MPE", true));
    p.push_back (std::make_unique<juce::AudioParameterInt>  (juce::ParameterID { bendRange, 1 },  "Per-Note Bend Range", 1, 48, 48,
                                                             juce::AudioParameterIntAttributes().withLabel ("st")));
    p.push_back (std::make_unique<juce::AudioParameterInt>  (juce::ParameterID { masterBend, 1 }, "Master Bend Range", 0, 24, 2,
                                                             juce::AudioParameterIntAttributes().withLabel ("st")));
    addFloat (atCutoff,     "AT > Cutoff",    Range (0.0f, 4.0f),  1.5f,  withLabel ("oct", 2));
    addFloat (atVibrato,    "AT > Vibrato",   Range (0.0f, 50.0f), 15.0f, withLabel ("cents", 1));
    addFloat (timbreCutoff, "Slide > Cutoff", Range (0.0f, 3.0f),  1.0f,  withLabel ("oct", 2));
    addFloat (vibratoRate,  "Vibrato Rate",   Range (3.0f, 8.0f),  5.0f,  withLabel ("Hz", 2));

    // ---- Engine C: granular pad send ----------------------------------------------
    addFloat (granMix,     "Granular Mix",     Range (0.0f, 0.4f),   0.15f, percent());
    addFloat (grainSize,   "Grain Size",       Range (0.2f, 0.5f),   0.35f, seconds());
    addFloat (granPitch,   "Granular Pitch",   Range (-24.0f, 12.0f, 1.0f), -12.0f, withLabel ("st", 0));
    addFloat (granDensity, "Granular Density", Range (2.0f, 8.0f),   6.0f,  withLabel ("x", 1));
    addFloat (granSpread,  "Granular Drift",   Range (0.1f, 1.5f),   0.6f,  seconds());

    // ---- The players ----------------------------------------------------------------
    {
        const auto listed = [] (int count, int slots, const char* (*name) (int))
        {
            juce::StringArray names;
            for (int i = 0; i < slots; ++i) names.add (i < count ? name (i) : "-");
            return names;
        };
        // (both lists have room: new names take a place that is free, and nothing in a host's automation moves)
        const auto who = listed (dsp::kWindChoices, dsp::kWindChoices, [] (int i) { return dsp::windChoiceName (i); });
        juce::StringArray other { "None" };
        for (int i = 0; i < dsp::kWindFirstGroup - 1; ++i)
            other.add (i < dsp::kWindInstruments ? dsp::windInstruments()[i].name
                       : i >= dsp::kMachineFirst && i < dsp::kMachineFirst + dsp::kMachineTones ? dsp::kMachineToneList[i - dsp::kMachineFirst].name : "-");
        p.push_back (std::make_unique<juce::AudioParameterBool>   (juce::ParameterID { windOn, 1 },    "Players", false));
        p.push_back (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { windWho, 1 },   "Instrument", who, 0));
        p.push_back (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { windOther, 1 }, "Second Instrument", other, 0));
        addFloat (toneMorph,    "Tone Morph",     Range (0.0f, 1.0f),  0.0f, percent());
        addFloat (toneLfoRate,  "Tone LFO Rate",  Range (0.05f, 0.2f), 0.1f, withLabel ("Hz", 3));
        addFloat (toneLfoDepth, "Tone LFO Depth", Range (0.0f, 1.0f),  0.0f, percent());
        p.push_back (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { toneEnvSrc, 1 }, "Tone Envelope",
                                                                   juce::StringArray { "Off", "Filter Env", "Volume Env", "Mod Env" }, 0));
        addFloat (toneEnvAmt,   "Tone Envelope Amount", Range (-1.0f, 1.0f), 0.5f, percent());

        const auto lanes = listed ((int) dsp::WindLane::count, dsp::kWindLaneSlots, [] (int i) { return dsp::kWindLaneNames[i]; });
        for (int i = 0; i < 16; ++i)
            p.push_back (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { windLane (i), 1 }, "Color " + juce::String (i + 1), lanes, dsp::kWindLaneOfColor[i]));
        p.push_back (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { windFrill, 1 }, "Ornament",
                                                                   listed ((int) dsp::WindFrill::count, 24, [] (int i) { return dsp::kWindFrillNames[i]; }), 0));
        addFloat (windFrills,   "Ornament Amount", Range (0.0f, 1.0f), 0.5f, percent());
        p.push_back (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { windMute, 1 }, "Mute",
                                                                   listed ((int) dsp::WindMute::count, 16, [] (int i) { return dsp::kWindMuteNames[i]; }), 0));
        addFloat (windMuteOpen, "Mute Open",       Range (0.0f, 1.0f), 0.0f, percent());
        addFloat (windVibrato,  "Players Vibrato", Range (0.0f, 1.0f), 0.5f, named ({ { 0.02f, "Off" }, { 0.35f, "Slight" }, { 0.65f, "As players" }, { 1.0f, "Wide" } }));
        addFloat (windVibDelay, "Vibrato Delay",   Range (0.05f, 1.5f), 0.35f, seconds());
        addFloat (windDynamics, "Dynamics",        Range (0.0f, 1.0f), 0.6f, percent());
        addFloat (windBright,   "Brightness",      Range (0.0f, 1.0f), 0.5f, named ({ { 0.25f, "Dark" }, { 0.45f, "Warm" }, { 0.55f, "As played" }, { 0.75f, "Bright" }, { 1.0f, "Brilliant" } }));
        addFloat (windAir,      "Air",             Range (0.0f, 1.0f), 0.5f, named ({ { 0.25f, "Clean" }, { 0.65f, "As played" }, { 1.0f, "Breathy" } }));
        addFloat (windSlur,     "Slur",            Range (0.0f, 1.0f), 0.35f, named ({ { 0.1f, "At once" }, { 0.5f, "As players" }, { 0.75f, "Smooth" }, { 1.0f, "Glide" } }));
        p.push_back (std::make_unique<juce::AudioParameterBool>   (juce::ParameterID { windOverlap, 1 }, "Slur Overlaps", true));
        addFloat (windLungs,    "Breathing",       Range (0.0f, 1.0f), 0.5f, named ({ { 0.02f, "Endless" }, { 0.35f, "Deep" }, { 0.65f, "As players" }, { 1.0f, "Short" } }));
        addFloat (windHuman,    "Human",           Range (0.0f, 1.0f), 0.5f, percent());
        addFloat (windTuning,   "Intonation",      Range (0.0f, 1.0f), 0.5f, named ({ { 0.05f, "Piano" }, { 0.65f, "Listening" }, { 1.0f, "Pure" } }));
        addFloat (windPlayers,  "Section Size",    Range (0.0f, 1.0f), 0.5f, named ({ { 0.1f, "One each" }, { 0.45f, "Fewer" }, { 0.55f, "As written" }, { 1.0f, "More" } }));
        addFloat (windStage,    "Stage",           Range (0.0f, 1.0f), 0.3f, named ({ { 0.02f, "Dry" }, { 0.35f, "Close" }, { 0.7f, "In the hall" }, { 1.0f, "Far" } }));
        addFloat (windEnds,     "Note Ends",       Range (0.0f, 1.0f), 0.3f, named ({ { 0.1f, "Cut" }, { 0.45f, "As played" }, { 0.7f, "Soft" }, { 1.0f, "Long" } }));
        p.push_back (std::make_unique<juce::AudioParameterBool>   (juce::ParameterID { windEnsemble, 1 }, "Players In Ensemble", false));

        const dsp::HybridParams hybrid;
        juce::StringArray bells { "As Played" }; for (int i = 0; i < 39; ++i) bells.add (i < dsp::kWindInstruments ? dsp::windInstruments()[i].name : "-");
        addFloat (hybBreath,    "One Breath",      Range (0.0f, 1.0f),   hybrid.oneBreath, percent());
        addFloat (hybHorn,      "Synth Through Horn", Range (0.0f, 1.0f), hybrid.horn,     percent());
        p.push_back (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { hybBell, 1 }, "Horn", bells, 0));
        addFloat (hybBrass,     "Horn Edge",       Range (0.0f, 1.0f),   hybrid.brass,     percent());
        addFloat (hybStart,     "Start From",      Range (-1.0f, 1.0f),  hybrid.start,     named ({ { -0.05f, "Synth starts" }, { 0.05f, "Both" }, { 1.0f, "Players start" } }));
        addFloat (hybStartTime, "Start Time",      Range (0.02f, 3.0f, 0.0f, 0.4f), hybrid.startTime, seconds());
        p.push_back (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { granFrom, 1 }, "Grains From", juce::StringArray { "Everything", "Synth", "Players" }, 0));

        const dsp::OrganParams organ;
        for (int i = 0; i < dsp::kOrganStops; ++i)
            addFloat (orgStop (i), dsp::organStops()[i].name, Range (0.0f, 1.0f), organ.stops[(size_t) i], Attr().withLabel ("%").withStringFromValueFunction ([] (float v, int) { return v < 0.005f ? juce::String ("In") : juce::String (juce::roundToInt (100.0f * v)) + " %"; }).withValueFromStringFunction ([] (const juce::String& t) { return typedNumber (t) * 0.01f; }));
        p.push_back (std::make_unique<juce::AudioParameterInt> (juce::ParameterID { orgSplit, 1 }, "Pedal Below", 0, 84, organ.split,
                         juce::AudioParameterIntAttributes().withStringFromValueFunction ([] (int v, int) { return v == 0 ? juce::String ("Nowhere") : juce::MidiMessage::getMidiNoteName (v, true, true, 4); })));
        addFloat (orgSwell,     "Swell Box",       Range (0.0f, 1.0f), organ.swell,     percent());
        addFloat (orgTremulant, "Tremulant",       Range (0.0f, 1.0f), organ.tremulant, percent());
        addFloat (orgTremRate,  "Tremulant Rate",  Range (2.5f, 8.0f), organ.tremRate,  withLabel ("Hz", 1));
        addFloat (orgWind,      "Organ Wind",      Range (0.0f, 1.0f), organ.wind,      named ({ { 0.05f, "Steady" }, { 0.6f, "Living" }, { 1.0f, "Old bellows" } }));
        addFloat (orgChiff,     "Pipe Starts",     Range (0.0f, 1.0f), organ.chiff,     named ({ { 0.2f, "Smooth" }, { 0.65f, "As built" }, { 1.0f, "Clear" } }));
        addFloat (orgMistuned,  "Pipe Tuning",     Range (0.0f, 1.0f), organ.mistuned,  named ({ { 0.05f, "Exact" }, { 0.6f, "Tuned" }, { 1.0f, "Old church" } }));
        addFloat (orgAir,       "Pipe Air",        Range (0.0f, 1.0f), organ.air,       percent());
        addFloat (orgSpeech,    "Pipe Speech",     Range (0.0f, 1.0f), organ.speech,    named ({ { 0.25f, "Prompt" }, { 0.65f, "As built" }, { 1.0f, "Slow" } }));
    }

    // ---- XY pad -------------------------------------------------------------------
    addFloat (xyX, "XY Ensemble-Granular", Range (0.0f, 1.0f), 0.5f, percent());
    addFloat (xyY, "XY Synth-Players",     Range (0.0f, 1.0f), 1.0f, percent());

    // ---- Modulation ---------------------------------------------------------------
    juce::StringArray shapes, divisions, sources, dests;
    for (auto* n : dsp::kLfoShapeNames)  shapes.add (n);
    for (auto* n : dsp::kLfoSyncNames)   divisions.add (n);
    for (auto* n : dsp::kModSourceNames) sources.add (n);
    for (auto* n : dsp::kModDestNames)   dests.add (n);

    for (int i = 0; i < 2; ++i)
    {
        const juce::String prefix = "LFO " + juce::String (i + 1) + " ";
        p.push_back (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { lfoShape (i), 1 }, prefix + "Shape", shapes, 0));
        p.push_back (std::make_unique<juce::AudioParameterFloat>  (juce::ParameterID { lfoRate (i), 1 },  prefix + "Rate",
                                                                   skewed (0.01f, 20.0f, 1.0f), i == 0 ? 0.2f : 2.0f, withLabel ("Hz", 2)));
        p.push_back (std::make_unique<juce::AudioParameterBool>   (juce::ParameterID { lfoSync (i), 1 },  prefix + "Sync", false));
        p.push_back (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { lfoDiv (i), 1 },   prefix + "Division", divisions, 3));
    }

    addFloat (modEnvA, "Mod Env Attack",  skewed (0.001f, 8.0f, 0.5f), 0.5f, seconds());
    addFloat (modEnvD, "Mod Env Decay",   skewed (0.01f,  8.0f, 1.0f), 1.0f, seconds());
    addFloat (modEnvS, "Mod Env Sustain", Range (0.0f, 1.0f), 0.0f, percent());
    addFloat (modEnvR, "Mod Env Release", skewed (0.01f,  8.0f, 1.0f), 1.0f, seconds());

    for (int i = 0; i < dsp::kNumModSlots; ++i)
    {
        const juce::String prefix = "Mod " + juce::String (i + 1) + " ";
        p.push_back (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { modSrc (i), 1 }, prefix + "Source", sources, 0));
        p.push_back (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { modDst (i), 1 }, prefix + "Destination", dests, 0));
        addFloat (modAmt (i), prefix + "Amount", Range (-1.0f, 1.0f), 0.0f, percent());
    }

    // ---- Trance gate ---------------------------------------------------------------
    juce::StringArray gateDivs, bowRates, bowKeys, bowScales, flairPositions;
    for (auto* n : dsp::kGateDivisionNames) gateDivs.add (n);
    for (auto* n : dsp::kBowSpeedNames)     bowRates.add (n);
    for (auto* n : dsp::kBowKeyNames)       bowKeys.add (n);
    bowScales.add ("As written");
    for (auto* n : dsp::kBowScaleNames)     bowScales.add (n);
    for (auto* n : dsp::kFlairPositions)    flairPositions.add (n);

    p.push_back (std::make_unique<juce::AudioParameterBool>   (juce::ParameterID { gateOn, 1 },  "Gate", false));
    p.push_back (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { gateDiv, 1 }, "Gate Rate", gateDivs, 2));
    p.push_back (std::make_unique<juce::AudioParameterInt>    (juce::ParameterID { gateSteps, 1 }, "Gate Steps", 1, dsp::kGateMaxSteps, 16));
    addFloat (gateDepth,   "Gate Depth",   Range (0.0f, 1.0f),     1.0f,  percent());
    addFloat (gateLength,  "Gate Length",  Range (0.05f, 1.0f),    0.6f,  percent());
    addFloat (gateSwing,   "Gate Swing",   Range (0.0f, 0.5f),     0.0f,  percent());
    addFloat (gateAttack,  "Gate Attack",  skewed (0.5f, 100.0f, 8.0f),  3.0f,  withLabel ("ms", 1));
    addFloat (gateRelease, "Gate Release", skewed (1.0f, 500.0f, 50.0f), 40.0f, withLabel ("ms", 1));
    {
        const float defaults[] = { 1, 0, 1, 1, 0, 1, 0, 1, 1, 0, 1, 1, 0, 1, 1, 0 };
        for (int i = 0; i < dsp::kGateMaxSteps; ++i)
            addFloat (gateStep (i), "Gate Step " + juce::String (i + 1), Range (0.0f, 1.0f), defaults[i], percent());
    }

    // ---- Bowshots -----------------------------------------------------------------
    p.push_back (std::make_unique<juce::AudioParameterBool>   (juce::ParameterID { bowOn, 1 },     "Forgeruns", false));
    // The phrase by its number in the library. The parameter has room for 4,096, so the library
    // can grow at its end without moving a phrase's place in a host's automation.
    p.push_back (std::make_unique<juce::AudioParameterInt>    (juce::ParameterID { bowPhrase, 1 }, "Forgeruns Phrase", 0, dsp::kBowPhraseSlots - 1, 0,
                     juce::AudioParameterIntAttributes()
                         .withStringFromValueFunction ([] (int v, int) { return v >= 0 && v < dsp::kNumBowPhrases ? juce::String (dsp::kBowPhrases[v].name) : juce::String ("-"); })
                         .withValueFromStringFunction ([] (const juce::String& text)
                         {
                             for (int i = 0; i < dsp::kNumBowPhrases; ++i)
                                 if (text.trim().equalsIgnoreCase (dsp::kBowPhrases[i].name)) return i;
                             return juce::jlimit (0, dsp::kNumBowPhrases - 1, text.getIntValue());
                         })));
    p.push_back (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { bowRate, 1 },   "Forgeruns Speed", bowRates, 1));
    addFloat (bowSwell,  "Forgeruns Swell",  Range (0.0f, 1.0f),   0.6f,  percent());
    addFloat (bowLegato, "Forgeruns Length", Range (0.25f, 1.25f), 0.95f, percent());
    p.push_back (std::make_unique<juce::AudioParameterInt>    (juce::ParameterID { bowOctave, 1 }, "Forgeruns Octave", -2, 2, 0));
    p.push_back (std::make_unique<juce::AudioParameterBool>   (juce::ParameterID { bowLatch, 1 },  "Forgeruns Hold", false));
    p.push_back (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { bowKey, 1 },    "Forgeruns Key", bowKeys, 0));
    p.push_back (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { bowScale, 1 },  "Forgeruns Scale", bowScales, 0));
    p.push_back (std::make_unique<juce::AudioParameterInt>    (juce::ParameterID { bowSwing, 1 },  "Forgeruns Swing", -1, 100, -1,
                     juce::AudioParameterIntAttributes().withStringFromValueFunction ([] (int v, int) { return v < 0 ? juce::String ("As written") : juce::String (v) + " %"; })));
    p.push_back (std::make_unique<juce::AudioParameterBool>   (juce::ParameterID { bowLoose, 1 },  "Forgeruns Loose", false));
    p.push_back (std::make_unique<juce::AudioParameterBool>   (juce::ParameterID { bowFlair, 1 },  "Forgeruns Flair", false));
    p.push_back (std::make_unique<juce::AudioParameterInt>    (juce::ParameterID { bowSeed, 1 },   "Forgeruns Flair Seed", 1, 9999, 1));
    {
        const dsp::BowSettings defaults;
        for (int i = 0; i < 4; ++i)
        {
            const juce::String part = juce::String ("Forgeruns ") + dsp::kFlairParts[i];
            const auto& d = defaults.part[i];
            p.push_back (std::make_unique<juce::AudioParameterInt> (juce::ParameterID { bowFlairEvery (i), 1 }, part + " Every", 0, 8, (int) d.every,
                             juce::AudioParameterIntAttributes().withStringFromValueFunction ([] (int v, int) { return v == 0 ? juce::String ("Never") : v == 1 ? juce::String ("Every bar") : juce::String (v) + " bars"; })));
            p.push_back (std::make_unique<juce::AudioParameterInt> (juce::ParameterID { bowFlairLen (i), 1 }, part + " Length", 1, 16, (int) d.len,
                             juce::AudioParameterIntAttributes().withStringFromValueFunction ([] (int v, int) { return juce::String (v) + "/16"; })));
            p.push_back (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { bowFlairPos (i), 1 }, part + " Position", flairPositions, (int) d.pos));
            p.push_back (std::make_unique<juce::AudioParameterInt> (juce::ParameterID { bowFlairAmt (i), 1 }, part + " Amount", 0, 100, (int) d.amount,
                             juce::AudioParameterIntAttributes().withStringFromValueFunction ([] (int v, int) { return juce::String (v) + " %"; })));
        }
    }

    // ---- FX suite (ported from TapparSAW; table in DSP/FxParams.h) ----------------
    for (int f = 0; f < dsp::fx::kNumFx; ++f)
        if (f != dsp::fx::FxEq)
            p.push_back (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { dsp::fx::kFxOnIds[f], 1 },
                                                                     juce::String (dsp::fx::kFxNames[f]) + " On", false));
    auto addFx = [&] (int i)
    {
        const auto& info = dsp::fx::kFxParams[i];
        const juce::ParameterID pid { info.id, 1 };
        if (info.choices == dsp::fx::kOffOnNames)
        {
            p.push_back (std::make_unique<juce::AudioParameterBool> (pid, info.name, info.def > 0.5f));
        }
        else if (info.kind == dsp::fx::FxKind::choice)
        {
            juce::StringArray names;
            for (int c = 0; c <= (int) info.hi && info.choices[c] != nullptr; ++c) names.add (info.choices[c]);
            p.push_back (std::make_unique<juce::AudioParameterChoice> (pid, info.name, names, (int) info.def));
        }
        else
        {
            const Range range = info.kind == dsp::fx::FxKind::log ? logRange (info.lo, info.hi) : Range (info.lo, info.hi);
            addFloat (info.id, info.name, range, info.def, fxAttr (info));
        }
    };
    for (int i = 0; i < dsp::fx::kNumFxParamsV1; ++i)
        addFx (i);

    // ---- Master -------------------------------------------------------------------
    addFloat (spread,     "Stereo Spread", Range (0.0f, 1.0f),    0.3f, percent());
    addFloat (saturation, "Saturation",    Range (0.0f, 12.0f),   2.5f, withLabel ("", 1));   // an amount, 0 to 12 (it was dB of drive up to 0.3.1)
    addFloat (outputGain, "Output",        Range (-24.0f, 6.0f),  0.0f, withLabel ("dB", 1));

    // ---- More of the effects, and the synth --------------------------------
    for (int i = dsp::fx::kNumFxParamsV1; i < dsp::fx::kNumFxParams; ++i)
        addFx (i);

    // Envelope bends: 0 is the analog shape, +100 % moves early, -100 % moves late.
    {
        const char* const envName[] = { "Amp", "Filter", "Mod Env" };
        const char* const segName[] = { "Attack", "Decay", "Release" };
        for (int e = 0; e < 3; ++e)
            for (int g = 0; g < 3; ++g)
                addFloat (envCurve (e, g), juce::String (envName[e]) + " " + segName[g] + " Curve", Range (-1.0f, 1.0f), 0.0f, percent());
    }

    // ---- More of the synth ----------------------------------------------------------
    addFloat (synSection, "Synth Section", Range (0.0f, 1.0f), 0.5f, named ({ { 0.08f, "Solo" }, { 0.4f, "Duo" }, { 0.62f, "Pair" }, { 0.85f, "Section" }, { 1.0f, "Full" } }));
    addFloat (synBreath,  "Synth Breath",  Range (0.0f, 1.0f), 0.0f, named ({ { 0.05f, "Off" }, { 0.35f, "Soft" }, { 0.7f, "Firm" }, { 1.0f, "Hard" } }));
    addFloat (synVibrato, "Synth Vibrato", Range (0.0f, 1.0f), 0.0f, named ({ { 0.03f, "Off" }, { 0.35f, "Light" }, { 0.7f, "Warm" }, { 1.0f, "Wide" } }));

    // Bowshots Automation: as the phrase was written (most have none), off, or four lanes of the player's own that move something
    // of the sound along with the phrase. A lane that moves nothing leaves no trace.
    p.push_back (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { bowAuto, 1 }, "Forgeruns Automation", juce::StringArray { "As written", "Off", "Your own" }, 0));
    {
        juce::StringArray targets, shapes, times;
        for (auto* n : dsp::kBowMoveNames)  targets.add (n);
        for (auto* n : dsp::kBowShapeNames) shapes.add (n);
        for (auto* n : dsp::kBowOverNames)  times.add (n);
        for (int i = 0; i < dsp::kBowLanes; ++i)
        {
            const juce::String lane = "Forgeruns Automation " + juce::String (i + 1);
            p.push_back (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { bowLaneTo (i), 1 },    lane, targets, 0));
            p.push_back (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { bowLaneShape (i), 1 }, lane + " Shape", shapes, 0));
            p.push_back (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { bowLaneOver (i), 1 },  lane + " Over", times, 0));
            addFloat (bowLaneAmt (i), lane + " Amount", Range (-1.0f, 1.0f), 0.5f, percent());
        }
    }
    addFloat (windEndsThin, "Note Ends Low Cut", Range (0.0f, 1.0f), 0.0f, percent());
    addFloat (windChamber, "Instrument Ring", Range (0.0f, 1.0f), 0.0f, percent());

    // What kind of filter Cutoff turns (ToneFilter.h)
    {
        juce::StringArray kinds;
        for (auto* n : dsp::kFilterTypeNames) kinds.add (n);
        p.push_back (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { filterType, 1 }, "Filter Type", kinds, 0));
    }

    // What makes a hit of one key (Hits.h)
    {
        juce::StringArray chords;
        for (auto* n : dsp::kHitChordNames) chords.add (n);
        p.push_back (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { hitChord, 1 }, "Chord on a Key", chords, 0));
        p.push_back (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { hitOneShot, 1 }, "One Shot", false));
        addFloat (hitTail, "Tail", Range (0.0f, 1.0f), 0.0f, percent());
    }

    // Who strikes behind the brass (Orchestra.h)
    {
        addFloat (orcWoods,   "Orchestra Woodwinds", Range (0.0f, 1.0f), 0.0f, percent());
        addFloat (orcStrings, "Orchestra Strings",   Range (0.0f, 1.0f), 0.0f, percent());
        addFloat (orcTimpani, "Orchestra Timpani",   Range (0.0f, 1.0f), 0.0f, percent());
        addFloat (orcDrum,    "Orchestra Bass Drum", Range (0.0f, 1.0f), 0.0f, percent());
        addFloat (orcCymbals, "Orchestra Cymbals",   Range (0.0f, 1.0f), 0.0f, percent());
        addFloat (orcLength,  "Orchestra Length",    Range (0.0f, 1.0f), 0.35f, percent());
        addFloat (orcLead,    "Orchestra Lead",      Range (0.0f, 4.0f), 0.0f, seconds());
        addFloat (orcWeight,  "Orchestra Weight",    Range (0.0f, 1.0f), 0.0f, percent());
        addFloat (orcTop,     "Orchestra Top",       Range (0.0f, 1.0f), 0.0f, percent());
        addFloat (orcLeft,    "Orchestra Strings Left", Range (0.0f, 1.0f), 0.0f, percent());
        addFloat (orcPlayers, "Orchestra Players",   Range (0.0f, 1.0f), 0.7f, percent());
        addFloat (orcTremble, "Orchestra Strings Tremble", Range (0.0f, 1.0f), 0.0f, percent());
        p.push_back (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { orcOnBeat, 1 }, "Orchestra Hit on the Beat", false));
        addFloat (orcHeld, "Orchestra Held Strings", Range (0.0f, 1.0f), 0.0f, percent());
        addFloat (orcHigh, "Orchestra High Brass", Range (0.0f, 1.0f), 0.0f, percent());
    }

    return { p.begin(), p.end() };
}

//==============================================================================
ParameterReader::ParameterReader (juce::AudioProcessorValueTreeState& s)
{
    for (auto* param : s.processor.getParameters())
        if (auto* ranged = dynamic_cast<juce::RangedAudioParameter*> (param))
            if (auto* value = s.getRawParameterValue (ranged->getParameterID()))
                kept.push_back ({ value, ranged->convertFrom0to1 (ranged->getDefaultValue()) });

    sawLevel = get (s, ParamIDs::sawLevel);   subLevel = get (s, ParamIDs::subLevel);
    detune   = get (s, ParamIDs::detune);     drift    = get (s, ParamIDs::drift);
    cutoff   = get (s, ParamIDs::cutoff);     resonance = get (s, ParamIDs::resonance);   filterType = get (s, ParamIDs::filterType);
    hitChord = get (s, ParamIDs::hitChord);   hitOneShot = get (s, ParamIDs::hitOneShot);   hitTail = get (s, ParamIDs::hitTail);
    orcWoods = get (s, ParamIDs::orcWoods);
    orcStrings = get (s, ParamIDs::orcStrings);
    orcTimpani = get (s, ParamIDs::orcTimpani);
    orcDrum = get (s, ParamIDs::orcDrum);
    orcCymbals = get (s, ParamIDs::orcCymbals);
    orcLength = get (s, ParamIDs::orcLength);
    orcLead = get (s, ParamIDs::orcLead);
    orcWeight = get (s, ParamIDs::orcWeight); orcTop = get (s, ParamIDs::orcTop); orcLeft = get (s, ParamIDs::orcLeft);
    orcPlayers = get (s, ParamIDs::orcPlayers); orcTremble = get (s, ParamIDs::orcTremble); orcOnBeat = get (s, ParamIDs::orcOnBeat); orcHeld = get (s, ParamIDs::orcHeld); orcHigh = get (s, ParamIDs::orcHigh);
    keyTrack = get (s, ParamIDs::keyTrack);   filterEnvAmt = get (s, ParamIDs::filterEnvAmt);
    fAttack  = get (s, ParamIDs::fAttack);    fDecay   = get (s, ParamIDs::fDecay);
    fSustain = get (s, ParamIDs::fSustain);   fRelease = get (s, ParamIDs::fRelease);
    ampAttack = get (s, ParamIDs::ampAttack); ampDecay = get (s, ParamIDs::ampDecay);
    ampSustain = get (s, ParamIDs::ampSustain); ampRelease = get (s, ParamIDs::ampRelease);
    velSens  = get (s, ParamIDs::velSens);
    ensMix   = get (s, ParamIDs::ensMix);     ensRate  = get (s, ParamIDs::ensRate);
    ensDepth = get (s, ParamIDs::ensDepth);
    mpe      = get (s, ParamIDs::mpeEnabled); bend     = get (s, ParamIDs::bendRange);
    masterBendRaw = get (s, ParamIDs::masterBend);
    atCutoff = get (s, ParamIDs::atCutoff);   atVibrato = get (s, ParamIDs::atVibrato);
    timbreCutoff = get (s, ParamIDs::timbreCutoff); vibratoRate = get (s, ParamIDs::vibratoRate);
    spread   = get (s, ParamIDs::spread);     saturation = get (s, ParamIDs::saturation);
    outputGain = get (s, ParamIDs::outputGain);
    synSection = get (s, ParamIDs::synSection); synBreath = get (s, ParamIDs::synBreath); synVibrato = get (s, ParamIDs::synVibrato);
    for (int e = 0; e < 3; ++e)
        for (int g = 0; g < 3; ++g)
            envCurve[(size_t) e][(size_t) g] = get (s, ParamIDs::envCurve (e, g));

    using namespace ParamIDs;
    granMix = get (s, ParamIDs::granMix);       grainSize = get (s, ParamIDs::grainSize);
    granPitch = get (s, ParamIDs::granPitch);   granDensity = get (s, ParamIDs::granDensity);
    granSpread = get (s, ParamIDs::granSpread);
    windOn = get (s, ParamIDs::windOn);             windWho = get (s, ParamIDs::windWho);
    windOther = get (s, ParamIDs::windOther);       toneMorph = get (s, ParamIDs::toneMorph);
    toneLfoRate = get (s, ParamIDs::toneLfoRate);   toneLfoDepth = get (s, ParamIDs::toneLfoDepth);
    toneEnvSrc = get (s, ParamIDs::toneEnvSrc);     toneEnvAmt = get (s, ParamIDs::toneEnvAmt);
    for (int i = 0; i < 16; ++i) windLane[(size_t) i] = get (s, ParamIDs::windLane (i));
    windFrill = get (s, ParamIDs::windFrill);       windFrills = get (s, ParamIDs::windFrills);
    windMute = get (s, ParamIDs::windMute);         windMuteOpen = get (s, ParamIDs::windMuteOpen);
    windVibrato = get (s, ParamIDs::windVibrato);   windVibDelay = get (s, ParamIDs::windVibDelay);
    windDynamics = get (s, ParamIDs::windDynamics); windBright = get (s, ParamIDs::windBright);
    windAir = get (s, ParamIDs::windAir);           windSlur = get (s, ParamIDs::windSlur);
    windOverlap = get (s, ParamIDs::windOverlap);   windLungs = get (s, ParamIDs::windLungs);
    windHuman = get (s, ParamIDs::windHuman);       windTuning = get (s, ParamIDs::windTuning);
    windPlayers = get (s, ParamIDs::windPlayers);   windStage = get (s, ParamIDs::windStage);
    windEnds = get (s, ParamIDs::windEnds); windEndsThin = get (s, ParamIDs::windEndsThin); windChamber = get (s, ParamIDs::windChamber);         windEnsemble = get (s, ParamIDs::windEnsemble);
    hybBreath = get (s, ParamIDs::hybBreath); hybHorn = get (s, ParamIDs::hybHorn); hybBell = get (s, ParamIDs::hybBell); hybBrass = get (s, ParamIDs::hybBrass); hybStart = get (s, ParamIDs::hybStart); hybStartTime = get (s, ParamIDs::hybStartTime); granFrom = get (s, ParamIDs::granFrom);
    for (int i = 0; i < dsp::kOrganStops; ++i) orgStop[(size_t) i] = get (s, ParamIDs::orgStop (i));
    orgSplit = get (s, ParamIDs::orgSplit);
    orgSwell = get (s, ParamIDs::orgSwell);
    orgTremulant = get (s, ParamIDs::orgTremulant);
    orgTremRate = get (s, ParamIDs::orgTremRate);
    orgWind = get (s, ParamIDs::orgWind);
    orgChiff = get (s, ParamIDs::orgChiff);
    orgMistuned = get (s, ParamIDs::orgMistuned);
    orgAir = get (s, ParamIDs::orgAir);
    orgSpeech = get (s, ParamIDs::orgSpeech);
    xyX = get (s, ParamIDs::xyX);               xyY = get (s, ParamIDs::xyY);
    modEnvA = get (s, ParamIDs::modEnvA);       modEnvD = get (s, ParamIDs::modEnvD);
    modEnvS = get (s, ParamIDs::modEnvS);       modEnvR = get (s, ParamIDs::modEnvR);
    for (int i = 0; i < 2; ++i)
    {
        lfoShape[(size_t) i] = get (s, ParamIDs::lfoShape (i));
        lfoRate [(size_t) i] = get (s, ParamIDs::lfoRate (i));
        lfoSync [(size_t) i] = get (s, ParamIDs::lfoSync (i));
        lfoDiv  [(size_t) i] = get (s, ParamIDs::lfoDiv (i));
    }
    for (int i = 0; i < dsp::kNumModSlots; ++i)
    {
        modSrc[(size_t) i] = get (s, ParamIDs::modSrc (i));
        modDst[(size_t) i] = get (s, ParamIDs::modDst (i));
        modAmt[(size_t) i] = get (s, ParamIDs::modAmt (i));
    }

    gateOn = get (s, ParamIDs::gateOn);           gateDiv = get (s, ParamIDs::gateDiv);
    gateSteps = get (s, ParamIDs::gateSteps);     gateDepth = get (s, ParamIDs::gateDepth);
    gateLength = get (s, ParamIDs::gateLength);   gateSwing = get (s, ParamIDs::gateSwing);
    gateAttack = get (s, ParamIDs::gateAttack);   gateRelease = get (s, ParamIDs::gateRelease);
    for (int i = 0; i < dsp::kGateMaxSteps; ++i)
        gateStep[(size_t) i] = get (s, ParamIDs::gateStep (i));
    bowOn = get (s, ParamIDs::bowOn);             bowPhrase = get (s, ParamIDs::bowPhrase);
    bowRate = get (s, ParamIDs::bowRate);         bowSwell = get (s, ParamIDs::bowSwell);
    bowLegato = get (s, ParamIDs::bowLegato);     bowOctave = get (s, ParamIDs::bowOctave);
    bowLatch = get (s, ParamIDs::bowLatch);
    bowKey = get (s, ParamIDs::bowKey);           bowScale = get (s, ParamIDs::bowScale);
    bowSwing = get (s, ParamIDs::bowSwing);       bowLoose = get (s, ParamIDs::bowLoose);
    bowFlair = get (s, ParamIDs::bowFlair);       bowSeed = get (s, ParamIDs::bowSeed);
    bowAuto = get (s, ParamIDs::bowAuto);
    for (int i = 0; i < 4; ++i)
    {
        bowFEvery[(size_t) i] = get (s, ParamIDs::bowFlairEvery (i));
        bowFLen  [(size_t) i] = get (s, ParamIDs::bowFlairLen (i));
        bowFPos  [(size_t) i] = get (s, ParamIDs::bowFlairPos (i));
        bowFAmt  [(size_t) i] = get (s, ParamIDs::bowFlairAmt (i));
        bowLTo   [(size_t) i] = get (s, ParamIDs::bowLaneTo (i));
        bowLShape[(size_t) i] = get (s, ParamIDs::bowLaneShape (i));
        bowLOver [(size_t) i] = get (s, ParamIDs::bowLaneOver (i));
        bowLAmt  [(size_t) i] = get (s, ParamIDs::bowLaneAmt (i));
    }

    for (int i = 0; i < dsp::fx::kNumFxParams; ++i)
        fxValue[(size_t) i] = get (s, dsp::fx::kFxParams[i].id);
    for (int f = 0; f < dsp::fx::kNumFx; ++f)
        fxOn[(size_t) f] = get (s, dsp::fx::kFxOnIds[f]);
}

std::atomic<float>* ParameterReader::get (juce::AudioProcessorValueTreeState& s, const juce::String& id)
{
    auto* raw = s.getRawParameterValue (id);
    jassert (raw != nullptr);
    return raw;
}

void ParameterReader::read (dsp::EngineParameters& out) const noexcept
{
    for (const auto& k : kept)
        if (! std::isfinite (k.value->load (std::memory_order_relaxed)))
            k.value->store (k.usual);

    auto& a = out.engineA;
    a.sawLevel         = sawLevel->load();
    a.subLevel         = subLevel->load();
    a.detuneCents      = detune->load();
    a.driftAmount      = drift->load();
    a.cutoffHz         = cutoff->load();
    a.resonance        = resonance->load();
    a.filterType       = juce::jlimit (0, (int) dsp::FilterType::count - 1, juce::roundToInt (filterType->load()));
    a.keyTrack         = keyTrack->load();
    out.hits.chord     = juce::jlimit (0, (int) dsp::HitChord::count - 1, juce::roundToInt (hitChord->load()));
    out.hits.oneShot   = hitOneShot->load() > 0.5f;
    out.hits.tail      = hitTail->load();
    out.orchestra      = { orcWoods->load(), orcStrings->load(), orcTimpani->load(), orcDrum->load(), orcCymbals->load(), orcLength->load(), orcLead->load(), orcWeight->load(), orcTop->load(), orcLeft->load(), orcPlayers->load(), orcTremble->load(), orcOnBeat->load() > 0.5f, orcHeld->load(), orcHigh->load() };
    a.filterEnvOctaves = filterEnvAmt->load();
    a.filtAttack       = fAttack->load();
    a.filtDecay        = fDecay->load();
    a.filtSustain      = fSustain->load();
    a.filtRelease      = fRelease->load();
    a.ampAttack        = ampAttack->load();
    a.ampDecay         = ampDecay->load();
    a.ampSustain       = ampSustain->load();
    a.ampRelease       = ampRelease->load();
    a.velocitySens     = velSens->load();
    a.ampCurveA  = envCurve[0][0]->load();  a.ampCurveD  = envCurve[0][1]->load();  a.ampCurveR  = envCurve[0][2]->load();
    a.filtCurveA = envCurve[1][0]->load();  a.filtCurveD = envCurve[1][1]->load();  a.filtCurveR = envCurve[1][2]->load();
    a.section    = synSection->load();
    a.breath     = synBreath->load();

    out.ensemble.mix     = ensMix->load();
    out.ensemble.rateHz  = ensRate->load();
    out.ensemble.depthMs = ensDepth->load();

    auto& e = out.expression;
    e.pressureToCutoffOct    = atCutoff->load();
    e.pressureToVibratoCents = atVibrato->load();
    e.timbreToCutoffOct      = timbreCutoff->load();
    e.vibratoRateHz          = vibratoRate->load();
    e.voiceSpread            = spread->load();
    e.synthVibratoCents      = synVibrato->load() * 40.0f;

    out.master.driveDb      = saturation->load();
    out.master.outputGainDb = outputGain->load();

    auto choice = [] (std::atomic<float>* v) { return (int) std::lround (v->load()); };

    auto& L = out.layers;
    L.granularMix     = granMix->load();
    L.grainSeconds    = grainSize->load();
    L.granularPitch   = granPitch->load();
    L.granularDensity = granDensity->load();
    L.granularSpread  = granSpread->load();
    L.toneLfoRateHz   = toneLfoRate->load();
    L.toneLfoDepth    = toneLfoDepth->load();
    L.toneEnvSource   = choice (toneEnvSrc);
    L.toneEnvAmount   = toneEnvAmt->load();
    L.windsInEnsemble = windEnsemble->load() > 0.5f;
    L.xyX             = xyX->load();
    L.xyY             = xyY->load();

    auto& w = out.winds;
    w.on         = windOn->load() > 0.5f;
    w.choice     = juce::jlimit (0, dsp::kWindChoices - 1, choice (windWho));
    w.other      = choice (windOther) - 1;
    w.morph      = toneMorph->load();
    for (size_t i = 0; i < 16; ++i) w.lanes[i] = choice (windLane[i]);
    w.frill      = choice (windFrill);
    w.frills     = windFrills->load();
    w.mute       = choice (windMute);
    w.muteOpen   = windMuteOpen->load();
    w.vibrato    = windVibrato->load();
    w.vibDelay   = windVibDelay->load();
    w.dynamics   = windDynamics->load();
    w.bright     = windBright->load();
    w.air        = windAir->load();
    w.slur       = windSlur->load();
    w.overlap    = windOverlap->load() > 0.5f;
    w.breathing  = windLungs->load();
    w.human      = windHuman->load();
    w.intonation = windTuning->load();
    w.players    = windPlayers->load();
    w.stage      = windStage->load();
    w.ends       = windEnds->load();
    w.endsThin   = windEndsThin->load();
    w.chamber    = windChamber->load();
    out.hybrid.oneBreath = hybBreath->load();
    out.hybrid.horn      = hybHorn->load();
    out.hybrid.bell      = choice (hybBell);
    out.hybrid.brass     = hybBrass->load();
    out.hybrid.start     = hybStart->load();
    out.hybrid.startTime = hybStartTime->load();
    L.grainsFrom         = juce::jlimit (0, 2, choice (granFrom));
    for (size_t i = 0; i < (size_t) dsp::kOrganStops; ++i) w.organ.stops[i] = orgStop[i]->load();
    w.organ.split     = choice (orgSplit);
    w.organ.swell     = orgSwell->load();
    w.organ.tremulant = orgTremulant->load();
    w.organ.tremRate  = orgTremRate->load();
    w.organ.wind      = orgWind->load();
    w.organ.chiff     = orgChiff->load();
    w.organ.mistuned  = orgMistuned->load();
    w.organ.air       = orgAir->load();
    w.organ.speech    = orgSpeech->load();

    for (size_t i = 0; i < 2; ++i)
    {
        auto& lp = out.lfo[i];
        lp.shape   = (dsp::LfoShape) juce::jlimit (0, (int) dsp::LfoShape::count - 1, choice (lfoShape[i]));
        lp.rateHz  = lfoRate[i]->load();
        lp.sync    = lfoSync[i]->load() > 0.5f;
        lp.syncDiv = choice (lfoDiv[i]);
    }

    auto& m = out.modulation;
    m.modEnvAttack  = modEnvA->load();
    m.modEnvDecay   = modEnvD->load();
    m.modEnvSustain = modEnvS->load();
    m.modEnvRelease = modEnvR->load();
    m.modEnvCurveA  = envCurve[2][0]->load();
    m.modEnvCurveD  = envCurve[2][1]->load();
    m.modEnvCurveR  = envCurve[2][2]->load();
    for (size_t i = 0; i < (size_t) dsp::kNumModSlots; ++i)
    {
        m.matrix[i].source = (dsp::ModSource) juce::jlimit (0, dsp::kNumModSources - 1, choice (modSrc[i]));
        m.matrix[i].dest   = (dsp::ModDest)   juce::jlimit (0, dsp::kNumModDests - 1,   choice (modDst[i]));
        m.matrix[i].amount = modAmt[i]->load();
    }

    auto& gt = out.gate;
    gt.on        = gateOn->load() > 0.5f;
    gt.division  = choice (gateDiv);
    gt.steps     = choice (gateSteps);
    gt.depth     = gateDepth->load();
    gt.length    = gateLength->load();
    gt.swing     = gateSwing->load();
    gt.attackMs  = gateAttack->load();
    gt.releaseMs = gateRelease->load();
    for (size_t i = 0; i < (size_t) dsp::kGateMaxSteps; ++i)
        gt.levels[i] = gateStep[i]->load();

    auto& b = out.bowshots;
    b.on     = bowOn->load() > 0.5f ? 1 : 0;
    b.phrase = juce::jlimit (0, dsp::kNumBowPhrases - 1, choice (bowPhrase));
    b.speed  = juce::jlimit (0, 2, choice (bowRate));
    b.swell  = bowSwell->load();
    b.length = bowLegato->load();
    b.octave = juce::jlimit (-2, 2, choice (bowOctave));
    b.hold   = bowLatch->load() > 0.5f ? 1 : 0;
    b.key    = juce::jlimit (0, 12, choice (bowKey)) - 1;        // 0 = held key -> -1
    b.scale  = juce::jlimit (0, dsp::kBowScales, choice (bowScale));
    b.swing  = juce::jlimit (-1, 100, choice (bowSwing));
    b.loose  = bowLoose->load() > 0.5f ? 1 : 0;
    b.flair  = bowFlair->load() > 0.5f ? 1 : 0;
    b.seed   = juce::jmax (1, choice (bowSeed));
    b.automation = juce::jlimit (0, 2, choice (bowAuto));
    for (size_t i = 0; i < 4; ++i)
    {
        b.part[i].every  = juce::jlimit (0, 8, choice (bowFEvery[i]));
        b.part[i].len    = juce::jlimit (1, 16, choice (bowFLen[i]));
        b.part[i].pos    = juce::jlimit (0, 2, choice (bowFPos[i]));
        b.part[i].amount = juce::jlimit (0, 100, choice (bowFAmt[i]));
        b.lane[i].target = juce::jlimit (0, (int) dsp::BowMove::count - 1,  choice (bowLTo[i]));
        b.lane[i].shape  = juce::jlimit (0, (int) dsp::BowShape::count - 1, choice (bowLShape[i]));
        b.lane[i].over   = juce::jlimit (0, (int) dsp::BowOver::count - 1,  choice (bowLOver[i]));
        b.lane[i].amount = juce::jlimit (-1.0f, 1.0f, bowLAmt[i]->load());
    }

    // FX: values in real units; an effect that is switched off gets mix 0 (= bypassed).
    for (size_t i = 0; i < (size_t) dsp::fx::kNumFxParams; ++i)
        out.fx.v[i] = fxValue[i]->load();
    for (int f = 0; f < dsp::fx::kNumFx; ++f)
        if (dsp::fx::kFxMixParam[f] >= 0 && fxOn[(size_t) f]->load() < 0.5f)
            out.fx.v[(size_t) dsp::fx::kFxMixParam[f]] = 0.0f;
    for (int bell = 0; bell < 2; ++bell)   // a bell of the suite that is switched off does nothing
        if (out.fx.v[(size_t) dsp::fx::eqBellOn (bell)] < 0.5f)
            out.fx.v[(size_t) dsp::fx::eqBellG (bell)] = 0.0f;
}

} // namespace vaskikas
