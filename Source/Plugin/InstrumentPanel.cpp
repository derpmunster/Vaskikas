/*
  ==============================================================================
    Vaskikas - InstrumentPanel.cpp
  ==============================================================================
*/
#include "InstrumentPanel.h"

namespace vaskikas
{

//==============================================================================
/** One of the sixteen note colors: its swatch, its number, and how its notes are played. A click opens the list, the wheel goes through it. */
class InstrumentPanel::ColorPlace : public juce::Component, public juce::SettableTooltipClient
{
public:
    ColorPlace (VaskikasProcessor& p, int index)
        : processor (p), state (p.getState()), color (index), param (*state.getParameter (ParamIDs::windLane (index))),
          attachment (param, [this] (float v) { lane = juce::jlimit (0, last, juce::roundToInt (v)); describe(); repaint(); })
    {
        attachment.sendInitialUpdate();
        setTitle ((processor.hasNoteColours() ? "Color " : "MIDI channel ") + juce::String (color + 1));
    }

    void mouseEnter (const juce::MouseEvent&) override      { repaint(); }
    void mouseExit (const juce::MouseEvent&) override       { repaint(); }
    void mouseDown (const juce::MouseEvent& e) override     { if (e.mods.isPopupMenu()) showParameterMenu (*this, param); else showMenu(); }
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails& wheel) override
    {
        if (std::abs (wheel.deltaY) > 0.0f) setParameterValue (state, ParamIDs::windLane (color), (float) ((lane + (wheel.deltaY > 0.0f ? last : 1)) % (last + 1)));
    }

    void paint (juce::Graphics& g) override
    {
        g.fillAll (isMouseOver() ? Colours::raised : Colours::well);
        g.setColour (Colours::note (color));
        g.fillRect (0, 0, 6, getHeight());
        if (! Looks::scenic()) { g.setColour (Colours::line); g.drawRect (0, 0, 6, getHeight(), 1); }
        const float baseline = (float) getHeight() * 0.5f + 5.5f;
        print (g, juce::String (color + 1), 12.0f, baseline, letters (Size::small), Colours::soft);
        print (g, dsp::kWindLaneNames[lane], 36.0f, baseline, letters (Size::small, Weight::medium), Colours::print, Align::left, (float) getWidth() - 38.0f);
    }

    std::unique_ptr<juce::AccessibilityHandler> createAccessibilityHandler() override
    {
        struct Value : public juce::AccessibilityTextValueInterface
        {
            explicit Value (ColorPlace& p) : place (p) {}
            bool isReadOnly() const override                             { return true; }
            juce::String getCurrentValueAsString() const override        { return place.param.getCurrentValueAsText(); }
            void setValueAsString (const juce::String&) override         {}
            ColorPlace& place;
        };
        return std::make_unique<juce::AccessibilityHandler> (*this, juce::AccessibilityRole::comboBox,
            juce::AccessibilityActions().addAction (juce::AccessibilityActionType::press,    [this] { showMenu(); })
                                        .addAction (juce::AccessibilityActionType::showMenu, [this] { showMenu(); }),
            juce::AccessibilityHandler::Interfaces { std::make_unique<Value> (*this) });
    }

private:
    static constexpr int last = (int) dsp::WindLane::count - 1;

    void describe()
    {
        const auto who = (processor.hasNoteColours() ? "Notes in color " : "Notes on MIDI channel ") + juce::String (color + 1);
        setTooltip (lane == 0 ? who + " are read one by one: short ones are staccato, soft long ones begin softly, a note repeated fast is double-tongued. Click to give the color one way of playing"
                              : who + ": " + juce::String (dsp::kWindLaneNames[lane]).toLowerCase() + ". Their velocity and length still shape them. Click to choose another");
    }

    void showMenu()
    {
        juce::PopupMenu menu;
        for (int l = 0; l <= last; ++l)
        {
            menu.addItem (l + 1, dsp::kWindLaneNames[l], true, l == lane);
            if (l == 0 || l == (int) dsp::WindLane::scoop - 1) menu.addSeparator();
        }
        menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this),
                            [safe = juce::Component::SafePointer<ColorPlace> (this)] (int id)
                            {
                                if (safe != nullptr && id > 0) setParameterValue (safe->state, ParamIDs::windLane (safe->color), (float) (id - 1));
                            });
    }

    VaskikasProcessor& processor;
    APVTS& state;
    const int color;
    juce::RangedAudioParameter& param;
    int lane = 0;
    juce::ParameterAttachment attachment;
};

//==============================================================================
InstrumentPanel::InstrumentPanel (VaskikasProcessor& p) : state (p.getState())
{
    using namespace ParamIDs;
    using Row = std::tuple<const char*, const char*, const char*>;
    const auto place = [this] (Page& page, int x, int y, const Row& k) -> Knob& { return page.knob (state, x, y, std::get<0> (k), std::get<1> (k), std::get<2> (k)); };

    lamp (state, 40, 92, windOn, "Players", "Somebody who blows, for every note. The pad goes from the synth (bottom) to them (top)", Size::title);
    section (40, 88, 400);
    choice (state, 40, 126, 256, windWho, {}, "Who plays: a soloist, a group whose players share the notes, or a pipe organ");
    mute = &choice (state, 312, 126, 128, windMute, {}, "What is put into the bell of a brass instrument. A synth that is blown through a horn gets it too");
    for (auto& page : leaf) page = &add<Page> (kWindow);

    // ---- Tone ------------------------------------------------------------------------------
    const Row knobs[] = {
        { windDynamics, "Dynamics",  "How far a soft key is from a hard one. The tone follows the loudness, as it does with players" },
        { windVibrato,  "Vibrato",   "In the middle: as players of this instrument have it, late and growing. Horns and clarinets have none" },
        { windVibDelay, "Vib delay", "How long after its start a note begins to vibrate" },
        { windBright,   "Bright",    "A darker or a brighter instrument, at the same loudness" },
        { windAir,      "Air",       "How much breath is heard beside the tone" },
        { windSlur,     "Slur",      "How two joined notes go over into each other: at once, as players do, or gliding" },
        { windEnds,     "Ends",      "How a note ends when its key is let go: cut off, let go, or ringing out" },
        { windLungs,    "Breathing", "How soon players need air: they end a long phrase a little early, and take turns in a held chord. At nothing the breath is endless" },
        { windHuman,    "Human",     "How restless the players are, and how far apart they begin. At nothing they are a machine" },
        { windTuning,   "Tuning",    "How far players tune their thirds and sixths to the lowest note, as an ensemble does by ear" },
        { windPlayers,  "Players",   "How many share a note: one of each, as the group is written, or more" },
        { windStage,    "Stage",     "How far away they sit: dry and close, or back in the hall" } };
    for (int i = 0; i < 12; ++i) place (*leaf[tone], 80 + 80 * (i % 5), 202 + 101 * (i / 5), knobs[i]);
    open = &place (*leaf[tone], 240, 404, { windMuteOpen, "Mute open", "How far a plunger is away from the bell, or a hand from the harmon mute" });
    leaf[tone]->lamp (state, 304, 392, windOverlap, "Slur overlaps", "On: a note that begins before the last one ends is slurred to it. Off: every note is tongued");

    // ---- Colors ----------------------------------------------------------------------------
    leaf[colors]->choice (state, 40, 160, 192, windFrill, "Ornament on every note", "What every note gets, whatever its color. By feel: now and then, where a player would");
    leaf[colors]->fine (state, { 248, 160, 192, Grid::named }, windFrills, "Amount", "How much of an ornament there is, and how often, where they play it by feel");
    for (int i = 0; i < 16; ++i) leaf[colors]->add<ColorPlace> ({ 40 + 208 * (i / 8), 220 + 33 * (i % 8), 192, 28 }, p, i);

    // ---- Blend -----------------------------------------------------------------------------
    leaf[blend]->choice (state, 40, 160, 192, windOther, "Second tone", "What the tone of the players goes over to, by the knob Tone morph: another instrument, or a wave of the synth that they blow");
    leaf[blend]->choice (state, 248, 160, 192, hybBell, "Horn for the synth", "The bell that the synth is blown through: of the instrument that plays, or of any other");
    const Row together[] = {
        { hybBreath,    "One breath",   "The synth takes its loudness, vibrato, scoops and falls from the player who has the same key. Works even when the pad lets only the synth be heard" },
        { hybHorn,      "Horn",         "How much the synth is blown through the bell" },
        { hybBrass,     "Horn edge",    "How sharp loud waves get on their way through it, as in brass" },
        { hybStart,     "Start from",   "To the right the players start a note and the synth goes on with it. To the left the other way round" },
        { hybStartTime, "Start time",   "How long that start is" } };
    for (int i = 0; i < 5; ++i) place (*leaf[blend], 80 + 80 * i, 256, together[i]);
    leaf[blend]->lamp (state, 40, 344, windEnsemble, "Players through the ensemble effect", "On: the slow shimmer of the ensemble effect is on the players too, not only on the synth");
    leaf[blend]->fine (state, { 40, 384, 192, FineSetting::rowHeight }, windEndsThin, "Ends without lows", "A note that rings out (Ends, on the Tone tab) loses its low end first, so that a bass stays clear while it rings", FineSetting::Style::row);
    leaf[blend]->fine (state, { 248, 384, 192, FineSetting::rowHeight }, windChamber, "Instrument ring", "The air in the tube and the bell, and the floor beside the player: large instruments have a lot of it", FineSetting::Style::row);

    // ---- The organ ---------------------------------------------------------------------------
    for (int i = 0; i < dsp::kOrganStops; ++i)
        leaf[stops]->fine (state, { 40 + 208 * (i / 8), 162 + 37 * (i % 8), 192, FineSetting::rowHeight }, orgStop (i), dsp::organStops()[i].name, dsp::organStops()[i].about, FineSetting::Style::row);
    const Row air[] = {
        { orgSwell,     "Swell box",  "The shutters in front of the pipes: closed they take the high tones first. A breath controller moves them too" },
        { orgTremulant, "Tremulant",  "Shakes the wind of the whole organ. The mod wheel adds to it" },
        { orgTremRate,  "Trem speed", "How fast the tremulant shakes" },
        { orgWind,      "Wind",       "How much the pressure gives way under a full chord, and swings back" },
        { windBright,   "Bright",     "A darker or a brighter organ" },
        { orgChiff,     "Starts",     "How clearly the pipes start: the short breath of high overtones before the tone" },
        { orgSpeech,    "Speech",     "How soon the pipes speak. Big ones always need longer" },
        { orgMistuned,  "Tuning",     "How far each pipe is from where the tuner left it" },
        { orgAir,       "Air",        "How much wind is heard in the pipes" },
        { windStage,    "Stage",      "How far away the organ stands in the church" } };
    for (int i = 0; i < 10; ++i) place (*leaf[wind], 80 + 80 * (i % 5), 202 + 101 * (i / 5), air[i]);
    leaf[wind]->fine (state, { 40, 372, 192, FineSetting::rowHeight }, orgSplit, "Pedal below", "Keys under this one get the pedal's stops as well", FineSetting::Style::row);

    for (int i = 0; i < 3; ++i)
    {
        tabs[(size_t) i] = &add<WordButton> ({ 0, 92, 10, 28 }, "", WordButton::Kind::page);
        tabs[(size_t) i]->setRadioGroupId (0x7AB7);
        tabs[(size_t) i]->onClick = [this, i] { show (i); };
    }
    tick();
}

/** In the Scene the knobs of the Tone tab are in the picture of the room. The other tabs have boards of their own over it. */
void InstrumentPanel::paint (juce::Graphics& g)
{
    if (Looks::scenic() && ! leaf[tone]->isVisible() && g.clipRegionIntersects (Rooms::boards))
    {
        rooms->draw (g, leaf[blend]->isVisible() ? Rooms::blendBoards : leaf[wind]->isVisible() ? Rooms::windBoards : Rooms::bareBoards);
        if (leaf[stops]->isVisible()) { g.setColour (Colours::well.withAlpha (0.5f)); g.fillRect (Rooms::boards.reduced (4, 0)); }      // (many small words: on darker wood)
    }
    Page::paint (g);
}

void InstrumentPanel::show (int which)
{
    tab = which;
    repaint (Rooms::boards);
    const int shown = organ > 0 ? (tab == 0 ? stops : tab == 1 ? wind : blend) : tab;
    for (int i = 0; i < leaves; ++i) leaf[(size_t) i]->setVisible (i == shown);
    for (int i = 0; i < 3; ++i) tabs[(size_t) i]->setToggleState (i == tab, juce::dontSendNotification);
}

void InstrumentPanel::tick()
{
    const auto value = [this] (const char* id) { return state.getRawParameterValue (id)->load(); };
    const int isOrgan = juce::roundToInt (value (ParamIDs::windWho)) == dsp::kWindOrgan ? 1 : 0;
    if (isOrgan != organ)
    {
        organ = isOrgan;
        const std::pair<const char*, const char*> words[2][3] = {
            { { "Tone", "What the players do" }, { "Colors", "How the notes of each color are played, and ornaments" }, { "Blend", "Where players and synth become one instrument" } },
            { { "Stops", "The rows of pipes that sound" }, { "Wind", "The bellows, the tremulant, the swell box, and how the pipes speak" }, { "Blend", "Where organ and synth become one instrument" } } };
        int right = 440;
        for (int i = 2; i >= 0; --i)
        {
            auto& t = *tabs[(size_t) i];
            t.setButtonText (words[organ][i].first); t.setTooltip (words[organ][i].second);
            const int width = t.bestWidth(); t.setBounds (right - width, 92, width, 28); right -= width + 4;
        }
        show (tab);
    }
    const bool on = value (ParamIDs::windOn) > 0.5f; const int m = juce::roundToInt (value (ParamIDs::windMute));
    for (auto* page : leaf) page->setDimmed (! on);
    grey (*mute, ! on || organ > 0);
    open->setDimmed (! on || (m != (int) dsp::WindMute::plunger && m != (int) dsp::WindMute::harmon));
}

} // namespace vaskikas
