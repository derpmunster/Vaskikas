/*
  ==============================================================================
    Vaskikas - SynthPage.cpp
  ==============================================================================
*/
#include "SynthPage.h"
#include "EnvelopeEditor.h"
#include "InstrumentPanel.h"

namespace vaskikas
{

namespace
{
    float valueOf (const juce::RangedAudioParameter& p) { return p.convertFrom0to1 (p.getValue()); }
    bool  isOn (const juce::RangedAudioParameter& p)    { return p.getValue() > 0.5f; }
}

/** The fire in the hearth. It leans to where the sound is and reaches up to it: tall and golden for the players, low and with the green
    of burning copper for the synth, broad on the side of the ensemble, and in sparks on the side of the grains. A small picture, worked
    out from a table of noise and drawn large: flames are soft, and it costs next to nothing. */
class Hearth
{
public:
    void draw (juce::Graphics& g, juce::Rectangle<float> r, float x, float y)
    {
        lean += (x - lean) * 0.12f; tall += (y - tall) * 0.12f;
        const auto t = (float) std::fmod (juce::Time::getMillisecondCounterHiRes() * 0.001, 1000.0);
        burn (t);
        const juce::Graphics::ScopedSaveState state (g);
        g.reduceClipRegion (r.toNearestInt());
        const auto foot = juce::Point<float> (r.getX() + (0.5f + (lean - 0.5f) * 0.4f) * r.getWidth(), r.getBottom() - r.getHeight() * 0.22f);
        g.setGradientFill ({ Colours::glow.withAlpha (0.16f + 0.16f * tall), foot, Colours::glow.withAlpha (0.0f), foot.translated (r.getWidth() * (0.45f + 0.3f * tall), 0.0f), true });
        g.fillRect (r);
        g.setOpacity (1.0f);
        g.setImageResamplingQuality (juce::Graphics::mediumResamplingQuality);
        g.drawImage (fire, r);
        const float swarm = 5.0f + 41.0f * juce::jmax (0.0f, lean * 1.6f - 0.6f);                             // sparks: a few always, many for the grains
        for (int k = 0; k < 46 && (float) k <= swarm; ++k)
        {
            const float own = cell (k, 3), life = std::fmod (t * (0.35f + 0.4f * cell (k, 5)) + own * 7.0f, 1.0f), size = (1.5f + 2.0f * cell (k, 11)) * (1.0f - 0.5f * life);
            const float across = (cell (k, 7) - 0.5f) * 0.55f + (lean - 0.5f) * 0.5f * life + 0.03f * std::sin (life * 9.0f + own * 20.0f), up = 0.14f + life * (0.45f + 0.5f * cell (k, 9));
            g.setColour (Colours::gold.interpolatedWith (Colours::ember, life).withAlpha (std::sin (life * juce::MathConstants<float>::pi) * 0.95f));
            g.fillEllipse (juce::Rectangle<float> (2.0f * size, 2.0f * size).withCentre ({ foot.x + across * r.getWidth(), r.getBottom() - up * r.getHeight() }));
        }
    }

private:
    static constexpr int kWide = 134, kHigh = 124, kTable = 64;

    static float cell (int i, int j) noexcept
    {
        auto h = (juce::uint32) i * 374761393u + (juce::uint32) j * 668265263u;
        h = (h ^ (h >> 13)) * 1274126177u;
        return (float) ((h ^ (h >> 16)) & 0xffff) / 65535.0f;
    }
    float noise (float a, float b) const noexcept                // 0 to 1, soft between the places of the table, which repeats
    {
        a += 4096.0f; b += 65536.0f;
        const int i = (int) a, j = (int) b;
        float u = a - (float) i, v = b - (float) j;
        u = u * u * (3.0f - 2.0f * u); v = v * v * (3.0f - 2.0f * v);
        const auto& r0 = table[(size_t) (j & (kTable - 1))]; const auto& r1 = table[(size_t) ((j + 1) & (kTable - 1))];
        const auto i0 = (size_t) (i & (kTable - 1)), i1 = (size_t) ((i + 1) & (kTable - 1));
        const float top = r0[i0] + (r0[i1] - r0[i0]) * u, low = r1[i0] + (r1[i1] - r1[i0]) * u;
        return top + (low - top) * v;
    }
    void burn (float t)
    {
        const float high = 0.36f + 0.52f * tall, wide = 0.36f - 0.12f * lean, green = juce::jlimit (0.0f, 1.0f, 1.0f - tall * 2.2f);
        const juce::Image::BitmapData data (fire, juce::Image::BitmapData::writeOnly);
        for (int j = 0; j < kHigh; ++j)
        {
            const float v = 1.0f - (float) j / kHigh, up = juce::jmax (0.0f, v - 0.05f) / high, part = juce::jmin (1.0f, up);
            const float middle = 0.5f + (lean - 0.5f) * (0.25f + 0.55f * part), half = wide * (1.05f - 0.72f * part);
            for (int i = 0; i < kWide; ++i)
            {
                const float u = (float) i / kWide;
                auto* pixel = reinterpret_cast<juce::PixelARGB*> (data.getPixelPointer (i, j));
                if (up >= 1.5f || std::abs (u - middle) > 1.6f * half + 0.13f) { pixel->setARGB (0, 0, 0, 0); continue; }
                const float sway = (noise (u * 3.0f + 7.0f, v * 3.0f - t * 1.1f) - 0.5f) * 0.16f * up, a = std::abs (u + sway - middle) / half;
                const float n = 0.55f * noise (u * 11.0f + sway * 24.0f, v * 4.2f - t * 1.9f) + 0.30f * noise (u * 24.0f + sway * 30.0f, v * 8.0f - t * 3.1f) + 0.15f * noise (u * 48.0f, v * 17.0f - t * 4.6f);
                const float heat = juce::jlimit (0.0f, 1.0f, (1.0f - a * a * 0.8f - up * 0.85f + (n - 0.5f) * (0.7f + 1.9f * part)) * 1.25f) * juce::jlimit (0.0f, 1.0f, v * 9.0f);
                const float alpha = juce::jmin (1.0f, heat * 3.0f) * 0.92f, edge = green * juce::jlimit (0.0f, 1.0f, 1.25f - heat * 1.7f);
                const float red = 0.80f + 0.2f * juce::jmin (1.0f, heat * 3.0f), yellow = 0.12f + 0.76f * heat * std::sqrt (heat), blue = 0.01f + 0.42f * heat * heat * heat * heat;
                const auto byte = [alpha] (float c) { return (juce::uint8) juce::jlimit (0.0f, 255.0f, 255.0f * c * alpha); };
                pixel->setARGB (byte (1.0f), byte (red + (0.02f - red) * edge), byte (yellow + (0.78f - yellow) * edge), byte (blue + (0.50f - blue) * edge));   // (already multiplied by its opacity)
            }
        }
    }

    juce::Image fire { juce::Image::ARGB, kWide, kHigh, true, juce::SoftwareImageType() };
    std::array<std::array<float, kTable>, kTable> table = [] { std::array<std::array<float, kTable>, kTable> n {}; for (int j = 0; j < kTable; ++j) for (int i = 0; i < kTable; ++i) n[(size_t) j][(size_t) i] = cell (i, j); return n; }();
    float lean = 0.5f, tall = 0.5f;
};

//==============================================================================
XYPad::XYPad (APVTS& s)
    : px (*s.getParameter (ParamIDs::xyX)), py (*s.getParameter (ParamIDs::xyY)), windOn (*s.getParameter (ParamIDs::windOn)), hearth (std::make_unique<Hearth>())
{
    setTitle ("Pad");
    setTooltip ("Left: the sound through the ensemble effect. Right: through the grains. Bottom: the synth. Top: the players, once they are on. Double-click for the middle");
}

XYPad::~XYPad() = default;

void XYPad::tick (float addedX, float addedY)
{
    const float sum = px.getValue() + py.getValue() * 3.0f + windOn.getValue() * 5.0f + addedX * 13.0f + addedY * 17.0f;
    if (! Looks::scenic() && std::abs (sum - lastSum) < 1.0e-4f) return;           // (the fire never stands still)
    lastSum = sum;
    addX = addedX;
    addY = addedY;
    repaint();
}

void XYPad::paint (juce::Graphics& g)
{
    const auto r = field();
    if (! Looks::scenic()) sunk (g, r);
    const auto at = [&] (float x, float y) { return juce::Point<float> (r.getX() + juce::jlimit (0.0f, 1.0f, x) * r.getWidth(), r.getBottom() - juce::jlimit (0.0f, 1.0f, y) * r.getHeight()); };
    const auto inside = [&] (juce::Point<float> p) { return r.reduced (11.0f).getConstrainedPoint (p); };
    const auto set = inside (at (px.getValue(), py.getValue())), now = inside (at (px.getValue() + addX, py.getValue() + addY));
    if (Looks::scenic()) hearth->draw (g, r, juce::jlimit (0.0f, 1.0f, px.getValue() + addX), juce::jlimit (0.0f, 1.0f, py.getValue() + addY));      // the fire is where the sound is
    g.setColour (isMouseOver() ? Colours::soft : Colours::line.withAlpha (Looks::scenic() ? 0.45f : 1.0f));
    g.fillRect (r.getCentreX() - 0.6f, r.getY(), 1.2f, r.getHeight());
    g.fillRect (r.getX(), r.getCentreY() - 0.6f, r.getWidth(), 1.2f);

    const bool players = isOn (windOn);
    const auto name = letters (Size::body, Weight::semibold), side = letters (Size::small, Weight::medium);
    print (g, "Players", r.getCentreX(), r.getY() - 22.0f, name,
           players ? Colours::print : Colours::dimmed (Colours::print), Align::centre);
    print (g, "Synth", r.getCentreX(), r.getBottom() + 19.0f, name, Colours::print, Align::centre);
    print (g, "Ensemble", r.getX() + 10.0f, r.getCentreY() - 8.0f, side, Colours::print);
    print (g, "Granular", r.getRight() - 10.0f, r.getCentreY() - 8.0f, side, Colours::print, Align::right);

    // The ring is where the pad is set, the gold point where the sound is now.
    lamp (g, now, true, false, 8.0f);
    g.setColour (Colours::print);
    g.drawEllipse (juce::Rectangle<float> (20.0f, 20.0f).withCentre (set), held || isMouseOver() ? 3.0f : 2.0f);
}

void XYPad::mouseDown (const juce::MouseEvent& e)
{
    if (e.mods.isPopupMenu()) return;
    held = true;
    px.beginChangeGesture();
    py.beginChangeGesture();
    setFromMouse (e.position);
}

void XYPad::mouseDrag (const juce::MouseEvent& e) { if (held) setFromMouse (e.position); }

void XYPad::mouseUp (const juce::MouseEvent&)
{
    if (! held) return;
    held = false;
    px.endChangeGesture();
    py.endChangeGesture();
    repaint();
}

void XYPad::mouseDoubleClick (const juce::MouseEvent&)
{
    for (auto* p : { &px, &py })
    {
        p->beginChangeGesture();
        p->setValueNotifyingHost (0.5f);
        p->endChangeGesture();
    }
}

void XYPad::setFromMouse (juce::Point<float> at)
{
    const auto r = field();
    px.setValueNotifyingHost (juce::jlimit (0.0f, 1.0f, (at.x - r.getX()) / r.getWidth()));
    py.setValueNotifyingHost (juce::jlimit (0.0f, 1.0f, (r.getBottom() - at.y) / r.getHeight()));
    repaint();
}

//==============================================================================
GateGrid::GateGrid (APVTS& s) : numSteps (*s.getParameter (ParamIDs::gateSteps)), gateOn (*s.getParameter (ParamIDs::gateOn))
{
    for (int i = 0; i < dsp::kGateMaxSteps; ++i)
        steps[(size_t) i] = s.getParameter (ParamIDs::gateStep (i));
    setTitle ("Steps of the trance gate");
    setTooltip ("How loud each step is. Drag a bar up or down, or draw across them");
}

/** Four groups of four, with a wider gap between the groups. */
juce::Rectangle<float> GateGrid::bar (int step) const
{
    constexpr float gap = 3.0f, groupGap = 9.0f;
    const float w = ((float) getWidth() - 12.0f * gap - 3.0f * groupGap) / 16.0f;
    return { (float) step * (w + gap) + (float) (step / 4) * (groupGap - gap), 0.0f, w, (float) getHeight() };
}

int GateGrid::stepAt (float x) const
{
    int nearest = 0;
    for (int i = 1; i < dsp::kGateMaxSteps; ++i)
        if (std::abs (bar (i).getCentreX() - x) < std::abs (bar (nearest).getCentreX() - x)) nearest = i;
    return nearest;
}

void GateGrid::tick (int playingStep)
{
    float sum = numSteps.getValue() * 3.0f + gateOn.getValue() * 5.0f;
    for (auto* p : steps) sum = sum * 1.1f + p->getValue();
    if (std::abs (sum - lastSum) < 1.0e-5f && playingStep == playing) return;
    lastSum = sum;
    playing = playingStep;
    repaint();
}

void GateGrid::paint (juce::Graphics& g)
{
    const int used = juce::roundToInt (valueOf (numSteps));
    for (int i = 0; i < dsp::kGateMaxSteps; ++i)
    {
        const auto cell = bar (i);
        g.setColour (i < used ? Colours::well : Colours::stripe);
        g.fillRect (cell);
        if (i >= used) continue;                               // past the end of the pattern
        const auto level = cell.withTrimmedTop ((cell.getHeight() - 3.0f) * (1.0f - steps[(size_t) i]->getValue()));
        const bool now = i == playing && isOn (gateOn);
        if (now) g.setGradientFill (heat (cell.getBottomLeft(), cell.getTopLeft())); else g.setColour (Colours::bar);
        g.fillRect (level);
        g.setColour (now ? Colours::gold : Colours::soft);
        g.fillRect (level.withHeight (3.0f));
    }
}

void GateGrid::draw (juce::Point<float> at)
{
    const int i = stepAt (at.x);
    auto& p = *steps[(size_t) i];
    if (! inGesture[(size_t) i]) { p.beginChangeGesture(); inGesture[(size_t) i] = true; }
    p.setValueNotifyingHost (juce::jlimit (0.0f, 1.0f, 1.0f - (at.y - 1.5f) / ((float) getHeight() - 3.0f)));
    label.show (*this, { bar (i).getCentreX(), -14.0f }, p.getCurrentValueAsText());
    repaint();
}

void GateGrid::mouseDown (const juce::MouseEvent& e)
{
    if (e.mods.isPopupMenu()) showParameterMenu (*this, *steps[(size_t) stepAt (e.position.x)]);
    else                      draw (e.position);
}
void GateGrid::mouseDrag (const juce::MouseEvent& e) { if (! e.mods.isPopupMenu()) draw (e.position); }
void GateGrid::mouseUp (const juce::MouseEvent&)
{
    for (size_t i = 0; i < steps.size(); ++i)
        if (inGesture[i]) { steps[i]->endChangeGesture(); inGesture[i] = false; }
    label.hide();
}

//==============================================================================
SynthPage::SynthPage (VaskikasProcessor& p) : processor (p), state (p.getState())
{
    using namespace ParamIDs;
    const auto main = Knob::Rank::main;
    const auto swing = FineSetting::Style::swing;

    // ---- The sound: instrument, pad, the main knobs, envelopes -------------------------
    instrument = &add<InstrumentPanel> (kWindow, processor);
    pad = &add<XYPad> ({ 480, 88, 320, 392 }, state);

    knob (state, 900, 146, ampAttack, "Attack", "How long a note takes to reach its full volume", main);
    knob (state, 1020, 146, ampRelease, "Release", "How long a note rings on after its key is let go", main);
    cutoff     = &knob (state, 1140, 146, ParamIDs::cutoff, "Cutoff", "How bright the sound is, players and organ too. The gold arc shows where the envelope, the key and your playing take it", main);
    ensemble   = &knob (state, 1260, 146, ensMix, "Ensemble", "How much of the ensemble effect is heard, a slow shimmer, as of many players together", main);
    granular   = &knob (state, 1380, 146, granMix, "Granular", "How much of a cloud of grains, cut from the sound itself, is heard around it. The left side of the pad fades it out", main);
    drift      = &knob (state, 1500, 146, ParamIDs::drift, "Drift", "How far the oscillators wander, each by itself, as old analog ones do", main);
    toneMorph  = &knob (state, 1620, 146, ParamIDs::toneMorph, "Tone morph", "The tone of the players: from their own instrument at the left to the second one at the right", main);
    knob (state, 1740, 146, saturation, "Saturation", "The warmth of an overdriven tape: clean up to about 3, gritty at the top", main);

    section (840, 264, 960);
    envelopes = &add<EnvelopeEditor> (kWindow, processor);

    // ---- What shapes the tone -------------------------------------------------------------
    section (40, 496, 480, "Synth");
    knob (state,  80, 564, sawLevel,   "Saws",    "The level of the two saw oscillators");
    knob (state, 160, 564, subLevel,   "Sub",     "The level of the oscillator an octave below");
    knob (state, 240, 564, detune,     "Detune",  "How far the oscillators stand apart in pitch: the width of the sound");
    knob (state, 320, 564, synSection, "Section", "How many oscillators share a note: one, a pair, or four that never quite agree");
    knob (state, 400, 564, synBreath,  "Breath",  "Air in the wave, and a start that is a little flat, bright and rough before it settles");
    knob (state, 480, 564, synVibrato, "Vibrato", "The vibrato of the synth. Each note starts it a moment late, at a speed and depth of its own");

    section (560, 496, 480, "Grains");
    choice (state, 560, 542, 144, granFrom, "Cut from", "What the grains are cut from: the whole sound, only the synth, or only the players");
    knob (state, 760, 564, grainSize, "Size", "How long a grain is");
    knob (state, 840, 564, granPitch, "Pitch", "How many semitones the grains are tuned up or down");
    knob (state, 920, 564, granDensity, "Density", "How many grains sound at the same time");
    knob (state, 1000, 564, granSpread, "Drift", "How far back in time the grains are taken from");

    section (1080, 496, 240, "Filter");
    choice (state, 1172, 500, 148, filterType, {}, "What the filter leaves: what lies below the cutoff (low-pass, steep or gentle), around it, above it, or all but a notch there");
    resonance = &knob (state, 1120, 564, ParamIDs::resonance, "Resonance", "How much the filter rings at its cutoff");
    knob (state, 1200, 564, keyTrack, "Key follow", "How much further the filter opens for higher notes");
    knob (state, 1280, 564, filterEnvAmt, "Envelope", "How many octaves the filter envelope opens the filter");

    section (1360, 496, 160, "Ensemble");
    knob (state, 1400, 564, ensRate, "Speed", "The speed of the movement in the ensemble effect");
    knob (state, 1480, 564, ensDepth, "Depth", "How deep that movement is");

    section (1560, 496, 240, "Output");
    knob (state, 1600, 564, velSens, "Velocity", "How much softer a note sounds when its key is played softly");
    knob (state, 1680, 564, spread, "Spread", "How far the notes are spread between left and right");
    volume = &knob (state, 1760, 564, outputGain, "Volume", "The level that leaves the synth");

    // ---- What moves it ----------------------------------------------------------------------
    for (int i = 0; i < 2; ++i)
    {
        const int x = 40 + 200 * i;
        section (x, 640, 160, "LFO " + juce::String (i + 1));
        choice (state, x, 676, 160, lfoShape (i), "Shape", "The shape of the movement. Smooth random drifts and never repeats itself");
        lfoSpeed[(size_t) i] = &knob (state, x + 32, 768, lfoRate (i), "Speed", "How fast it moves");
        lamp (state, x + 84, 740, lfoSync (i), "Sync", "Locks it to the song's tempo");
        lfoDivision[(size_t) i] = &choice (state, x + 84, 770, 76, lfoDiv (i), {}, "How long one cycle is, in the song's time");
    }

    section (440, 640, 400, "Modulation");
    for (int i = 0; i < dsp::kNumModSlots; ++i)
    {
        const int y = 672 + 24 * i;
        auto& from = choice (state, 440, y, 124, modSrc (i), {}, "What moves it");
        auto& to   = choice (state, 564, y, 128, modDst (i), {}, "What is moved");
        for (auto* c : { &from, &to }) { c->setSize (c->getWidth(), 24); c->setBare(); c->setFirstSoft(); }
        modAmount[(size_t) i] = &fine (state, { 700, y, 140, 24 }, modAmt (i), "Amount", "How far, and which way", swing);
    }

    section (880, 640, 240, "Touch");
    const std::tuple<juce::String, const char*, const char*> touch[] = {
        { bendRange,    "Bend range",          "How far a single note can bend, in semitones. MPE keyboards expect 48" },
        { atCutoff,     "Pressure to cutoff",  "How many octaves the filter opens as a key is pressed deeper" },
        { atVibrato,    "Pressure to vibrato", "How much vibrato a note gets as its key is pressed deeper" },
        { timbreCutoff, "Slide to cutoff",     "How many octaves the filter moves as a finger slides along its key (Mod X in FL Studio)" },
        { vibratoRate,  "Vibrato speed",       "The speed of the vibrato: from pressure, and of the synth itself" } };
    for (int i = 0; i < 5; ++i)
        fine (state, { 880, 680 + 36 * i, 240, FineSetting::rowHeight }, std::get<0> (touch[i]), std::get<1> (touch[i]), std::get<2> (touch[i]), FineSetting::Style::row);
    auto& mpe = lamp (state, 0, 644, mpeEnabled, "MPE", "Every note has a pitch bend, a pressure and a slide of its own, on the channels 2 to 16");
    mpe.setTopLeftPosition (1120 - mpe.getWidth(), 644);

    section (1160, 640, 360);
    lamp (state, 1160, 644, gateOn, "Trance gate", "Cuts the sound into steps, in time with the song", Size::title);
    gate = &add<Page> (kWindow);
    auto& patterns = gate->add<juce::ComboBox> ({ 1322, 645, 104, Grid::field });
    for (int i = 0; i < dsp::kNumGatePatterns; ++i) patterns.addItem (inWords (dsp::kGatePatterns[i].name), i + 1);
    patterns.addSeparator();
    patterns.addItem ("Random", dsp::kNumGatePatterns + 1);
    patterns.setTextWhenNothingSelected ("Patterns");
    patterns.setTooltip ("Puts a pattern into the steps, to use as it is or to draw on");
    patterns.onChange = [this, &patterns]
    {
        const int id = patterns.getSelectedId();
        if (id > 0) applyGatePattern (id - 1);
        patterns.setSelectedId (0, juce::dontSendNotification);
    };
    gate->choice (state, 1434, 645, 86, gateDiv, {}, "How long a step is");
    gateGrid = &gate->add<GateGrid> ({ 1160, 682, 360, 116 }, state);
    const auto gateField = [this] (int x, int width, const juce::String& id, const char* name, const char* tip) { gate->fine (state, { x, 812, width, Grid::named }, id, name, tip); };
    gateField (1160, 40, gateSteps,   "Steps",   "How many steps there are before the pattern starts again");
    gateField (1210, 48, gateLength,  "Length",  "How much of a step is heard");
    gateField (1268, 48, gateSwing,   "Swing",   "How late every other step comes");
    gateField (1326, 48, gateDepth,   "Depth",   "How far the sound drops between the steps");
    gateField (1384, 62, gateAttack,  "Attack",  "How softly a step opens");
    gateField (1458, 62, gateRelease, "Release", "How softly a step closes");

    section (1560, 640, 240);
    lamp (state, 1560, 644, bowOn, "Forgeruns", "On: a key you hold plays the phrase in that key's chord, and letting go stops it. Off: the keys play the synth", Size::title);
    bowshots = &add<Page> (kWindow);
    auto& hold = bowshots->lamp (state, 0, 644, bowLatch, "Hold", "The phrase plays on after you let go, until the next chord, or Stop on the Forgeruns page");
    hold.setTopLeftPosition (1800 - hold.getWidth(), 644);
    phrase = &bowshots->add<PhrasePicker> ({ 1560, 682, 240, 32 }, state);
    phrase->setTooltip ("The phrase. A click opens the library, by genre and role; the Forgeruns page has a search");
    bowshots->choice (state, 1560, 728, 240, bowRate, "Speed", "Half, normal or double time against the song");
    const std::tuple<juce::String, const char*, const char*> bowFields[] = {
        { bowSwell,  "Swell",  "How much the phrase grows and fades" },
        { bowLegato, "Length", "How long its notes are held: short and apart, or into one another" },
        { bowOctave, "Octave", "Moves the phrase by whole octaves" } };
    for (int i = 0; i < 3; ++i)
        bowshots->fine (state, { 1560 + 84 * i, 812, 72, Grid::named }, std::get<0> (bowFields[i]), std::get<1> (bowFields[i]), std::get<2> (bowFields[i]));

    timerCallback();
    startTimerHz (30);
}

SynthPage::~SynthPage() { stopTimer(); }

void SynthPage::paint (juce::Graphics& g)
{
    g.setColour (Colours::stripe);                             // every other row of the modulation table
    for (int i = 0; i < dsp::kNumModSlots; i += 2)
        g.fillRect (440, 672 + 24 * i, 400, 24);
    Page::paint (g);
}

void SynthPage::timerCallback()
{
    if (! isShowing() && getParentComponent() != nullptr) return;

    const auto on = [this] (const char* id) { return state.getRawParameterValue (id)->load() > 0.5f; };
    instrument->tick();
    grey (*toneMorph, ! on (ParamIDs::windOn));
    gate->setDimmed (! on (ParamIDs::gateOn));
    bowshots->setDimmed (! on (ParamIDs::bowOn));
    for (int i = 0; i < 2; ++i)
    {
        const bool locked = state.getRawParameterValue (ParamIDs::lfoSync (i))->load() > 0.5f;
        lfoSpeed[(size_t) i]->setDimmed (locked);
        lfoDivision[(size_t) i]->setAlpha (locked ? 1.0f : dimmedAlpha());
    }

    for (int i = 0; i < dsp::kNumModSlots; ++i)
        modAmount[(size_t) i]->setDimmed (state.getRawParameterValue (ParamIDs::modSrc (i))->load() < 0.5f || state.getRawParameterValue (ParamIDs::modDst (i))->load() < 0.5f);

    showModulation();
    envelopes->tick();
    gateGrid->tick (processor.getNumActiveVoices() > 0 ? processor.getGateStep() : -1);

    dsp::BowSettings pass;
    pass.phrase = juce::roundToInt (state.getRawParameterValue (ParamIDs::bowPhrase)->load());
    pass.speed  = juce::roundToInt (state.getRawParameterValue (ParamIDs::bowRate)->load());
    const float beats = processor.getBowshotsPosition();
    phrase->setPlayed (beats < 0.0f ? -1.0f : beats / (float) dsp::bowPassBeats (pass));
}

void SynthPage::showModulation()
{
    const auto& view = processor.getEngine().getModView();
    const bool sounding = processor.getNumActiveVoices() > 0;
    const auto added = [&] (dsp::ModDest d) { return sounding ? view.added[(size_t) d].load (std::memory_order_relaxed) : 0.0f; };
    const auto show  = [] (Knob& k, float by) { k.setNow (valueOf (k.getParameter()) + by); };

    cutoff->setNow (valueOf (cutoff->getParameter()) * std::exp2 (added (dsp::ModDest::cutoff)));
    show (*resonance, added (dsp::ModDest::resonance));
    show (*drift,     added (dsp::ModDest::drift));
    show (*granular,  added (dsp::ModDest::granularMix));
    show (*ensemble,  added (dsp::ModDest::ensembleMix));
    show (*volume,    20.0f * std::log10 (juce::jmax (1.0e-3f, 1.0f + added (dsp::ModDest::volume))));
    toneMorph->setNow (sounding ? processor.getToneMorph() : valueOf (toneMorph->getParameter()));
    pad->tick (added (dsp::ModDest::xyX), added (dsp::ModDest::xyY));
}

void SynthPage::applyGatePattern (int index)
{
    juce::Random rng;
    for (int i = 0; i < dsp::kGateMaxSteps; ++i)
    {
        float level;
        if (index < dsp::kNumGatePatterns)
            level = dsp::kGatePatterns[index].levels[i];
        else   // random, but musical: downbeats always on, levels in quarter steps
            level = (i % 4 == 0) ? 1.0f : (rng.nextFloat() < 0.55f ? (float) (1 + rng.nextInt (4)) * 0.25f : 0.0f);
        setParameterValue (state, ParamIDs::gateStep (i), level);
    }
}

} // namespace vaskikas
