/*
  ==============================================================================
    Vaskikas - PresetLoader.h

    Reads the factory bank (Presets/Factory.jbank) without JUCE, for the render
    tests and the command-line tools: the same mapping from preset values to
    engine parameters as Source/Plugin/Parameters.cpp (ParameterReader::read),
    with a tiny ad-hoc parser so that nothing here needs an XML library.
  ==============================================================================
*/
#pragma once

#include "../Source/DSP/VaskikasEngine.h"
#include <algorithm>
#include <cmath>
#include <fstream>
#include <iterator>
#include <map>
#include <string>
#include <vector>

namespace vaskikas::presets
{
using namespace vaskikas::dsp;

struct BankPreset
{
    std::string name, category, genre, character, description;
    std::string text;      // the whole <VaskikasPreset> ... </VaskikasPreset>
};

/** The value of an attribute in an opening tag, with the XML entities undone. */
inline std::string attributeOf (const std::string& tag, const std::string& name)
{
    const auto at = tag.find (" " + name + "=\"");
    if (at == std::string::npos) return {};
    const size_t from = at + name.size() + 3, to = tag.find ('"', from);
    std::string v = tag.substr (from, to - from);
    const std::pair<const char*, const char*> entities[] = { { "&quot;", "\"" }, { "&apos;", "'" }, { "&lt;", "<" }, { "&gt;", ">" }, { "&amp;", "&" } };
    for (auto& e : entities)
        for (size_t i = v.find (e.first); i != std::string::npos; i = v.find (e.first, i + 1))
            v.replace (i, std::string (e.first).size(), e.second);
    return v;
}

/** Every preset of a bank file, in the file's order. Empty if the file cannot be read. */
inline std::vector<BankPreset> readBank (const std::string& path)
{
    std::vector<BankPreset> out;
    std::ifstream f (path);
    if (! f) return out;
    const std::string text ((std::istreambuf_iterator<char> (f)), std::istreambuf_iterator<char>());
    const std::string open = "<VaskikasPreset ", close = "</VaskikasPreset>";
    for (size_t pos = text.find (open); pos != std::string::npos; pos = text.find (open, pos + 1))
    {
        const size_t end = text.find (close, pos);
        if (end == std::string::npos) break;
        BankPreset p;
        p.text = text.substr (pos, end + close.size() - pos);
        const std::string tag = p.text.substr (0, p.text.find ('>'));
        p.name = attributeOf (tag, "name");          p.category = attributeOf (tag, "category");
        p.genre = attributeOf (tag, "genre");        p.character = attributeOf (tag, "character");
        p.description = attributeOf (tag, "description");
        out.push_back (std::move (p));
    }
    return out;
}

/** One preset's values by parameter id (real units), as written in its text. */
inline std::map<std::string, float> valuesOf (const std::string& text)
{
    std::map<std::string, float> values;
    for (size_t pos = text.find ("<Param id=\""); pos != std::string::npos; pos = text.find ("<Param id=\"", pos + 1))
    {
        const size_t idStart = pos + 11, idEnd = text.find ('"', idStart);
        const size_t v = text.find ("value=\"", idEnd);
        values[text.substr (idStart, idEnd - idStart)] = std::stof (text.substr (v + 7));
    }
    return values;
}

/** The effect order a preset stores (the default when it stores none). */
inline uint32_t fxOrderOf (const std::string& text)
{
    const std::string tag = text.substr (0, text.find ('>'));
    const auto at = tag.find ("fxOrder=\"");
    return at != std::string::npos ? (uint32_t) std::stoul (tag.substr (at + 9)) : fx::packOrder (fx::kFxDefault);
}

/** Values by parameter id -> engine parameters. A parameter that is missing keeps its default. */
inline EngineParameters parametersFromValues (const std::map<std::string, float>& values, uint32_t fxOrder)
{
    auto value = [&] (const std::string& id, float fallback) { auto it = values.find (id); return it != values.end() ? it->second : fallback; };
    auto ivalue = [&] (const std::string& id, int fallback) { return (int) std::lround (value (id, (float) fallback)); };

    EngineParameters p;
    auto& a = p.engineA;
    a.sawLevel = value ("sawLevel", a.sawLevel);         a.subLevel = value ("subLevel", a.subLevel);
    a.detuneCents = value ("detune", a.detuneCents);     a.driftAmount = value ("drift", a.driftAmount);
    a.cutoffHz = value ("cutoff", a.cutoffHz);           a.resonance = value ("resonance", a.resonance);
    a.cutoffHomeHz = value ("cutoffHome", a.cutoffHz);   a.filterType = std::clamp (ivalue ("filterType", 0), 0, (int) FilterType::count - 1);
    p.hits.chord = std::clamp (ivalue ("hitChord", 0), 0, (int) HitChord::count - 1);   p.hits.oneShot = value ("hitOneShot", 0.0f) > 0.5f;   p.hits.tail = value ("hitTail", 0.0f);
    p.orchestra = { value ("orcWoods", 0.0f), value ("orcStrings", 0.0f), value ("orcTimpani", 0.0f), value ("orcDrum", 0.0f), value ("orcCymbals", 0.0f), value ("orcLength", 0.35f), value ("orcLead", 0.0f), value ("orcWeight", 0.0f), value ("orcTop", 0.0f), value ("orcLeft", 0.0f), value ("orcPlayers", 0.7f), value ("orcTremble", 0.0f), value ("orcOnBeat", 0.0f) > 0.5f, value ("orcHeld", 0.0f), value ("orcHigh", 0.0f) };
    a.keyTrack = value ("keyTrack", a.keyTrack);         a.filterEnvOctaves = value ("filterEnvAmt", a.filterEnvOctaves);
    a.filtAttack = value ("fAttack", a.filtAttack);      a.filtDecay = value ("fDecay", a.filtDecay);
    a.filtSustain = value ("fSustain", a.filtSustain);   a.filtRelease = value ("fRelease", a.filtRelease);
    a.ampAttack = value ("ampAttack", a.ampAttack);      a.ampDecay = value ("ampDecay", a.ampDecay);
    a.ampSustain = value ("ampSustain", a.ampSustain);   a.ampRelease = value ("ampRelease", a.ampRelease);
    a.velocitySens = value ("velSens", a.velocitySens);
    a.ampCurveA = value ("ampCurveA", 0.0f);   a.ampCurveD = value ("ampCurveD", 0.0f);   a.ampCurveR = value ("ampCurveR", 0.0f);
    a.filtCurveA = value ("fCurveA", 0.0f);    a.filtCurveD = value ("fCurveD", 0.0f);    a.filtCurveR = value ("fCurveR", 0.0f);
    a.section = value ("synSection", a.section);          a.breath = value ("synBreath", a.breath);
    p.ensemble.mix = value ("ensMix", p.ensemble.mix);   p.ensemble.rateHz = value ("ensRate", p.ensemble.rateHz);
    p.ensemble.depthMs = value ("ensDepth", p.ensemble.depthMs);
    auto& e = p.expression;
    e.pressureToCutoffOct = value ("atCutoff", e.pressureToCutoffOct);
    e.pressureToVibratoCents = value ("atVibrato", e.pressureToVibratoCents);
    e.timbreToCutoffOct = value ("timbreCutoff", e.timbreToCutoffOct);
    e.vibratoRateHz = value ("vibratoRate", e.vibratoRateHz);
    e.voiceSpread = value ("spread", e.voiceSpread);
    e.synthVibratoCents = value ("synVibrato", 0.0f) * 40.0f;
    p.master.driveDb = value ("saturation", p.master.driveDb);
    p.master.outputGainDb = value ("outputGain", p.master.outputGainDb);

    auto& L = p.layers;
    L.granularMix = value ("granMix", L.granularMix);         L.grainSeconds = value ("grainSize", L.grainSeconds);
    L.granularPitch = value ("granPitch", L.granularPitch);   L.granularDensity = value ("granDensity", L.granularDensity);
    L.granularSpread = value ("granSpread", L.granularSpread);
    L.toneEnvSource = std::clamp (ivalue ("toneEnvSrc", 0), 0, 3);   L.toneEnvAmount = value ("toneEnvAmt", 0.5f);
    L.toneLfoRateHz = value ("toneLfoRate", L.toneLfoRateHz); L.toneLfoDepth = value ("toneLfoDepth", L.toneLfoDepth);
    L.windsInEnsemble = value ("windEnsemble", 0) > 0.5f;
    {
        auto& w = p.winds;
        w.on = value ("windOn", 0) > 0.5f; w.choice = ivalue ("windWho", 0); w.other = ivalue ("windOther", 0) - 1; w.morph = value ("toneMorph", 0.0f);
        for (int i = 0; i < 16; ++i) w.lanes[(size_t) i] = ivalue (("windLane" + std::to_string (i + 1)).c_str(), kWindLaneOfColor[i]);
        w.frill = ivalue ("windFrill", 0); w.frills = value ("windFrills", w.frills); w.mute = ivalue ("windMute", 0); w.muteOpen = value ("windMuteOpen", w.muteOpen);
        w.vibrato = value ("windVibrato", w.vibrato); w.vibDelay = value ("windVibDelay", w.vibDelay); w.dynamics = value ("windDynamics", w.dynamics); w.bright = value ("windBright", w.bright);
        w.air = value ("windAir", w.air); w.slur = value ("windSlur", w.slur); w.overlap = value ("windOverlap", 1) > 0.5f; w.breathing = value ("windLungs", w.breathing);
        w.human = value ("windHuman", w.human); w.intonation = value ("windTuning", w.intonation); w.players = value ("windPlayers", w.players); w.stage = value ("windStage", w.stage); w.ends = value ("windEnds", w.ends); w.endsThin = value ("windEndsThin", w.endsThin); w.chamber = value ("windChamber", w.chamber);
        auto& o = w.organ;
        for (int i = 0; i < kOrganStops; ++i) o.stops[(size_t) i] = value ("orgStop" + std::to_string (i + 1), o.stops[(size_t) i]);
        o.split = ivalue ("orgSplit", o.split); o.swell = value ("orgSwell", o.swell); o.tremulant = value ("orgTremulant", o.tremulant); o.tremRate = value ("orgTremRate", o.tremRate); o.wind = value ("orgWind", o.wind);
        o.chiff = value ("orgChiff", o.chiff); o.mistuned = value ("orgMistuned", o.mistuned); o.air = value ("orgAir", o.air); o.speech = value ("orgSpeech", o.speech);
    }
    L.grainsFrom = std::clamp (ivalue ("granFrom", 0), 0, 2);
    {
        auto& h = p.hybrid;
        h.oneBreath = value ("hybBreath", h.oneBreath); h.horn = value ("hybHorn", h.horn); h.bell = ivalue ("hybBell", 0); h.brass = value ("hybBrass", h.brass);
        h.start = value ("hybStart", h.start); h.startTime = value ("hybStartTime", h.startTime);
    }
    L.xyX = value ("xyX", L.xyX);  L.xyY = value ("xyY", L.xyY);

    for (int i = 0; i < 2; ++i)
    {
        const std::string n = "lfo" + std::to_string (i + 1);
        auto& lp = p.lfo[(size_t) i];
        lp.shape = (LfoShape) std::clamp (ivalue (n + "Shape", (int) lp.shape), 0, (int) LfoShape::count - 1);
        lp.rateHz = value (n + "Rate", lp.rateHz);
        lp.sync = value (n + "Sync", 0) > 0.5f;
        lp.syncDiv = ivalue (n + "Div", lp.syncDiv);
    }
    auto& m = p.modulation;
    m.modEnvAttack = value ("modEnvA", m.modEnvAttack);   m.modEnvDecay = value ("modEnvD", m.modEnvDecay);
    m.modEnvSustain = value ("modEnvS", m.modEnvSustain); m.modEnvRelease = value ("modEnvR", m.modEnvRelease);
    m.modEnvCurveA = value ("modCurveA", 0.0f); m.modEnvCurveD = value ("modCurveD", 0.0f); m.modEnvCurveR = value ("modCurveR", 0.0f);
    for (int i = 0; i < kNumModSlots; ++i)
    {
        const std::string n = "mod" + std::to_string (i + 1);
        m.matrix[(size_t) i].source = (ModSource) std::clamp (ivalue (n + "Src", 0), 0, kNumModSources - 1);
        m.matrix[(size_t) i].dest   = (ModDest)   std::clamp (ivalue (n + "Dst", 0), 0, kNumModDests - 1);
        m.matrix[(size_t) i].amount = value (n + "Amt", 0.0f);
    }

    auto& gt = p.gate;
    gt.on = value ("gateOn", 0) > 0.5f;            gt.division = ivalue ("gateDiv", gt.division);
    gt.steps = ivalue ("gateSteps", gt.steps);     gt.depth = value ("gateDepth", gt.depth);
    gt.length = value ("gateLength", gt.length);   gt.swing = value ("gateSwing", gt.swing);
    gt.attackMs = value ("gateAttack", gt.attackMs); gt.releaseMs = value ("gateRelease", gt.releaseMs);
    for (int i = 0; i < kGateMaxSteps; ++i) gt.levels[(size_t) i] = value ("gateStep" + std::to_string (i + 1), gt.levels[(size_t) i]);

    auto& b = p.bowshots;
    b.on = value ("bowOn", 0) > 0.5f ? 1 : 0;      b.phrase = ivalue ("bowPhrase", 0);
    b.speed = ivalue ("bowRate", 1);               b.swell = value ("bowSwell", 0.6f);
    b.length = value ("bowLegato", 0.95f);         b.octave = ivalue ("bowOctave", 0);
    b.hold = value ("bowLatch", 0) > 0.5f ? 1 : 0; b.key = ivalue ("bowKey", 0) - 1;
    b.scale = ivalue ("bowScale", 0);              b.swing = ivalue ("bowSwing", -1);
    b.loose = value ("bowLoose", 0) > 0.5f ? 1 : 0; b.flair = value ("bowFlair", 0) > 0.5f ? 1 : 0;
    b.seed = std::max (1, ivalue ("bowSeed", 1));
    b.automation = ivalue ("bowAuto", 0);
    for (int i = 0; i < kBowLanes; ++i)
    {
        const auto id = "bowL" + std::to_string (i + 1);
        b.lane[i] = { ivalue (id + "To", 0), ivalue (id + "Shape", 0), ivalue (id + "Over", 0), value (id + "Amt", 0.5f) };
    }

    for (int i = 0; i < fx::kNumFxParams; ++i) p.fx.v[(size_t) i] = value (fx::kFxParams[i].id, fx::kFxParams[i].def);
    for (int fxi = 0; fxi < fx::kNumFx; ++fxi)
        if (fx::kFxMixParam[fxi] >= 0 && value (fx::kFxOnIds[fxi], 0.0f) < 0.5f)
            p.fx.v[(size_t) fx::kFxMixParam[fxi]] = 0.0f;
    for (int bell = 0; bell < 2; ++bell)
        if (p.fx.v[(size_t) fx::eqBellOn (bell)] < 0.5f) p.fx.v[(size_t) fx::eqBellG (bell)] = 0.0f;
    p.fx.order = fxOrder;
    return p;
}

/** One preset's text -> engine parameters. */
inline EngineParameters parametersFrom (const std::string& text, uint32_t* fxOrderOut = nullptr)
{
    const uint32_t order = fxOrderOf (text);
    if (fxOrderOut != nullptr) *fxOrderOut = order;
    return parametersFromValues (valuesOf (text), order);
}

} // namespace vaskikas::presets
