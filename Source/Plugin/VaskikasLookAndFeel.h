/*
  ==============================================================================
    Vaskikas - VaskikasLookAndFeel.h

    The sheet of rules the window is drawn by. Every colour, letter size, line
    and distance is named here by the job it does, and nothing in the window sets
    one of its own.

    There are three looks, and one of them is on in every window (Looks):

      Scene   a brassworks at night: a rendered picture of a workshop for each page,
              with a fire in the hearth behind the pad. The one it comes with
      Dark    flat umber, and nothing drawn that is not read or turned
      Light   the same on paper

    Dark and Light are for clarity: every word has a contrast of 7 to 1 with what is
    behind it, a word that is switched off 4.5 to 1, and a line that means something
    3 to 1 (tools/bench/contrast.py checks it). A thing that is on is never told by its
    colour alone: a lamp is filled when it is on and hollow when it is off.

    What the colours are for:

      panel   the ground everything stands on. The header has a plate of its own
      well    under graphs, lists and choices
      print   everything that is printed: words, scales, curves
      raised  what is shown or picked, or pointed at
      heat    only what is on, or sounding at this moment: ember, glow, gold, white
      red     only what calls for care: too loud, delete, panic

    One more set of colours is not the panel's own: the sixteen note colours of
    FL Studio's piano roll (Colours::note). They appear only as the small swatches
    of the legend that says how the players play each colour, so that it can be
    read against the piano roll at a glance.

    Letters: Barlow Semi Condensed (SIL Open Font License 1.1, Resources/Fonts/
    OFL-Barlow.txt), embedded so the window looks the same on every computer, in
    four sizes and three weights, with figures of equal width. The name is set in
    Uncial Antiqua in every look; in the Scene the name of the preset is too, and the
    titles are in Almendra (both SIL Open Font License 1.1).
  ==============================================================================
*/
#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include <map>
#include "BinaryData.h"

namespace vaskikas
{

/** How the window looks. The numbers are not stored, the names are. */
enum class Look { scene = 0, dark, light };
inline constexpr const char* kLookNames[] = { "Scene", "Dark", "Light" };

/** Every colour of a look, by the job it does. */
struct Palette
{
    juce::Colour panel, plate, well, stripe, raised,            // the ground, the header, under graphs and lists, every other row, what is picked
                 print, soft, off,                              // names and curves; values and second words; what is switched off
                 line, rule, grid, area, bar,                   // hairlines, over a section, in a graph, under a curve, bars that can be dragged
                 gold, red,                                     // on, or sounding now; careful
                 ember, glow, white,                            // the heat around gold: its faint end, its middle, its hottest
                 knob, pointer,                                 // the face of a knob where it is not in the picture, and what points on it
                 ivory, disc, onIvory, onGold,                  // the white keys and the black ones, and what is printed on a white and on a lit one
                 name, nameFoot,                                // the synth's name, from its top to its foot
                 careful;                                       // behind the words of what calls for care, when it is pointed at
};
inline constexpr juce::uint32 kPalettes[][27] = {
    // panel      plate       well        stripe      raised      print       soft        off         line        rule        grid        area        bar         gold
    // red        ember       glow        white       knob        pointer     ivory       disc        onIvory     onGold      name        nameFoot    careful
    { 0xff2d1f18, 0xff713b23, 0xff150e0b, 0xff241812, 0xff7a4a1a, 0xfff8ecdb, 0xffd8bd9e, 0xff9c8873, 0xff94694a, 0xffd79a5a, 0xff33231a, 0xff5a2c14, 0xff8a5330, 0xffffbc42,
      0xfff0341f, 0xffb8330f, 0xffff7d1f, 0xffffedb5, 0xff8a5a30, 0xff1a0e08, 0xfff8ecdb, 0xff1d130e, 0xff2d1f18, 0xff2d1f18, 0xffffe0a0, 0xffd99a3c, 0xffb3230f },
    { 0xff1d1714, 0xff2b221d, 0xff100c0a, 0xff181310, 0xff1d574a, 0xfffbf5ec, 0xffdccdbd, 0xffa39383, 0xff93806f, 0xffc08a55, 0xff372d27, 0xff4a2a16, 0xffa36c45, 0xffffb938,
      0xffe8503a, 0xffc25a1c, 0xffff8c2e, 0xffffe9ad, 0xff40342c, 0xfffbf5ec, 0xfff3ebdf, 0xff0c0908, 0xff1d1714, 0xff1d1714, 0xffffdc96, 0xffe6a84a, 0xff8f1d13 },
    { 0xfff3eee6, 0xffe4dacb, 0xfffffdf9, 0xffebe3d8, 0xffb9ddd0, 0xff1b1410, 0xff463a31, 0xff6a5d52, 0xff83715f, 0xff8a5524, 0xffdcd2c5, 0xffefcfa9, 0xffa8683a, 0xff9e4300,
      0xffc4201a, 0xffb8691a, 0xffa85200, 0xff7a2c00, 0xfffffdf9, 0xff1b1410, 0xfffffdf9, 0xff2b221c, 0xff1b1410, 0xfffffdf9, 0xff8a4a12, 0xff5e2f0a, 0xffffc2b8 } };

inline Palette paletteOf (Look look)
{
    const auto& c = kPalettes[(int) look]; const auto at = [&c] (int i) { return juce::Colour (c[i]); };
    return { at (0), at (1), at (2), at (3), at (4), at (5), at (6), at (7), at (8), at (9), at (10), at (11), at (12), at (13), at (14), at (15), at (16), at (17),
             at (18), at (19), at (20), at (21), at (22), at (23), at (24), at (25), at (26) };
}

/** Which look is on: one for the whole computer, kept beside the user's presets, and in no preset or project. Every window
    listens and builds itself anew when it changes. */
class Looks : public juce::ChangeBroadcaster
{
public:
    Looks()                                                    { const auto kept = file().loadFileAsString().trim(); for (int i = 0; i < 3; ++i) if (kept == kLookNames[i]) use ((Look) i); }
    static Look now() noexcept                                 { return look; }
    static bool scenic() noexcept                              { return look == Look::scene; }
    void set (Look wanted)
    {
        if (wanted == look) return;
        use (wanted);
        if (file().getParentDirectory().createDirectory()) file().replaceWithText (kLookNames[(int) wanted]);
        sendChangeMessage();
    }
    static const Palette& colours() noexcept                   { return palette; }

private:
    static void use (Look l)                                   { look = l; palette = paletteOf (l); }
    static juce::File file()                                   { return juce::File::getSpecialLocation (juce::File::userDocumentsDirectory).getChildFile ("Vaskikas/Look.txt"); }
    inline static Look look = Look::scene;
    inline static Palette palette = paletteOf (Look::scene);   // (message thread only, as all drawing is)
};

/** The colours of the look that is on. */
namespace Colours
{
    #define VASKIKAS_COLOUR(name) inline const juce::Colour& name = Looks::colours().name;
    VASKIKAS_COLOUR (panel)  VASKIKAS_COLOUR (plate)  VASKIKAS_COLOUR (well)   VASKIKAS_COLOUR (stripe) VASKIKAS_COLOUR (raised)
    VASKIKAS_COLOUR (print)  VASKIKAS_COLOUR (soft)   VASKIKAS_COLOUR (off)    VASKIKAS_COLOUR (line)   VASKIKAS_COLOUR (rule)
    VASKIKAS_COLOUR (grid)   VASKIKAS_COLOUR (area)   VASKIKAS_COLOUR (bar)    VASKIKAS_COLOUR (gold)   VASKIKAS_COLOUR (red)
    VASKIKAS_COLOUR (ember)  VASKIKAS_COLOUR (glow)   VASKIKAS_COLOUR (white)  VASKIKAS_COLOUR (knob)   VASKIKAS_COLOUR (pointer)
    VASKIKAS_COLOUR (ivory)  VASKIKAS_COLOUR (disc)   VASKIKAS_COLOUR (onIvory) VASKIKAS_COLOUR (onGold) VASKIKAS_COLOUR (name)
    VASKIKAS_COLOUR (nameFoot) VASKIKAS_COLOUR (careful)
    #undef VASKIKAS_COLOUR

    /** What is not heard at the moment. In the Scene it fades into the picture; the other two keep it readable. */
    inline juce::Colour dimmed (juce::Colour c)                { return Looks::scenic() ? c.withMultipliedAlpha (0.5f) : off; }

    /** The note colors of FL Studio's piano roll, first to sixteenth, for the swatches of a legend. FL Studio hands no table
        of them to a plugin, and its user can change them (they are kept with its theme), so these are a likeness of the ones
        it comes with: sixteen pale hues, a sixteenth of the wheel apart, from its green through blue, violet, red and yellow
        back towards green. What counts is the number that is printed beside a swatch. */
    inline juce::Colour note (int index)
    {
        static constexpr juce::uint32 wheel[16] = { 0xff9adba0, 0xff9adbb9, 0xff9adbd1, 0xff9accdb, 0xff9ab4db, 0xff9a9bdb, 0xffb19adb, 0xffc99adb,
                                                    0xffdb9ad5, 0xffdb9abc, 0xffdb9aa3, 0xffdba89a, 0xffdbc19a, 0xffdbda9a, 0xffc4db9a, 0xffacdb9a };
        return juce::Colour (wheel[index & 15]);
    }
}

/** Distances, in units of the 1840 x 880 design. Everything stands on multiples of eight. */
namespace Grid
{
    inline constexpr int margin = 40, gap = 40, column = 80;
    inline constexpr int header = 72;                   // height of the header
    inline constexpr int field = 26, named = 44;        // a choice, and one with its name above it
    inline constexpr float hair = 1.5f;                 // the lines that are printed
}

//==============================================================================
/** The rooms of the Scene, one for each page, shared while any window is open. Knobs, frames and the hearth are in the picture,
    at the places the pages give them (tools/look/hall.py). Only what the screen needs is kept: the pictures are twice as large. */
class Rooms
{
public:
    enum Which { synth = 0, fx, runs, presets, bareBoards, blendBoards, windBoards, count };       // the boards: behind the other tabs of the players
    inline static const juce::Rectangle<int> boards { 24, 156, 432, 320 };                           // where they lie on the Synth page

    /** Draws one, so that its left upper corner is that of the design, or of the boards. Drawing it is copying, but for the first time at a size. */
    void draw (juce::Graphics& g, int which)
    {
        const float scale = g.getInternalContext().getPhysicalPixelScaleFactor();
        auto& room = rooms[(size_t) juce::jlimit (0, (int) count - 1, which)];
        const bool whole = which < bareBoards;
        const int w = juce::roundToInt ((whole ? 1840.0f : (float) boards.getWidth()) * scale), h = juce::roundToInt ((whole ? 880.0f : (float) boards.getHeight()) * scale);
        if (room.getWidth() != w || room.getHeight() != h) room = unpacked (which).rescaled (w, h, juce::Graphics::highResamplingQuality);
        g.setOpacity (1.0f);
        g.drawImageTransformed (room, juce::AffineTransform::scale (1.0f / scale).translated (whole ? 0.0f : (float) boards.getX(), whole ? 0.0f : (float) boards.getY()));
    }

private:
    const juce::Image& unpacked (int which)                     // (the last one stays, for a window that is being pulled larger)
    {
        if (which == last && ! picture.isNull()) return picture;
        const std::pair<const char*, int> files[count] = {
            { BinaryData::synth_jpg, BinaryData::synth_jpgSize },           { BinaryData::fx_jpg, BinaryData::fx_jpgSize },
            { BinaryData::runs_jpg, BinaryData::runs_jpgSize },             { BinaryData::presets_jpg, BinaryData::presets_jpgSize },
            { BinaryData::panel_bare_jpg, BinaryData::panel_bare_jpgSize }, { BinaryData::panel_blend_jpg, BinaryData::panel_blend_jpgSize },
            { BinaryData::panel_wind_jpg, BinaryData::panel_wind_jpgSize } };
        last = which;
        return picture = juce::ImageFileFormat::loadFrom (files[which].first, (size_t) files[which].second);
    }
    std::array<juce::Image, count> rooms;
    juce::Image picture;
    int last = -1;
};

/** A place sunk into the ground, for graphs and choices: in the Scene with its upper edge in the shade, in the others with a line round it. */
inline void sunk (juce::Graphics& g, juce::Rectangle<float> r, juce::Colour colour)
{
    g.setColour (colour.withMultipliedAlpha (Looks::scenic() ? 0.72f : 1.0f));
    g.fillRect (r);
    if (! Looks::scenic()) { g.setColour (Colours::line); g.drawRect (r, 1.0f); return; }
    g.setColour (juce::Colours::black.withAlpha (0.55f));
    g.fillRect (r.withHeight (2.0f));
    g.setColour (Colours::line.withAlpha (0.45f));
    g.fillRect (r.withTop (r.getBottom() - 1.0f));
}

inline void sunk (juce::Graphics& g, juce::Rectangle<float> r) { sunk (g, r, Colours::well); }

/** Metal out of the fire, from its faint end to its hottest. */
inline juce::ColourGradient heat (juce::Point<float> faint, juce::Point<float> hottest, float alpha = 1.0f)
{
    juce::ColourGradient c (Colours::ember.withAlpha (alpha), faint, Colours::white.withAlpha (alpha), hottest, false);
    c.addColour (0.5, Colours::glow.withAlpha (alpha));
    c.addColour (0.8, Colours::gold.withAlpha (alpha));
    return c;
}
/** The same under a curve: hot along the top, gone at the bottom. */
inline juce::ColourGradient heatUnder (float top, float bottom)
{
    juce::ColourGradient c (Colours::glow.withAlpha (0.62f), 0.0f, top, Colours::area.withAlpha (0.10f), 0.0f, bottom, false);
    c.addColour (0.45, Colours::ember.withAlpha (0.42f));
    return c;
}

enum class Size   { small = 0, body, title, name };     // 15, 17, 22 and 40 units
enum class Weight { regular = 0, medium, semibold };

/** The embedded typefaces and the twelve fonts made of them, loaded once and shared while any window is open. */
struct Typefaces
{
    static juce::Typeface::Ptr load (const char* data, int size) { return juce::Typeface::createSystemTypefaceFor (data, (size_t) size); }

    std::array<juce::Typeface::Ptr, 3> faces { load (BinaryData::BarlowSemiCondensedRegular_ttf,  BinaryData::BarlowSemiCondensedRegular_ttfSize),
                                               load (BinaryData::BarlowSemiCondensedMedium_ttf,   BinaryData::BarlowSemiCondensedMedium_ttfSize),
                                               load (BinaryData::BarlowSemiCondensedSemiBold_ttf, BinaryData::BarlowSemiCondensedSemiBold_ttfSize) };
    juce::Typeface::Ptr title { load (BinaryData::AlmendraBold_ttf, BinaryData::AlmendraBold_ttfSize) }, name { load (BinaryData::UncialAntiquaRegular_ttf, BinaryData::UncialAntiquaRegular_ttfSize) };
    std::vector<juce::Font> plain, scenic;      // size by size, three weights each

    Typefaces()
    {
        for (const float em : { 15.0f, 17.0f, 22.0f, 40.0f })
            for (auto& f : faces)
            {
                const auto make = [em] (const juce::Typeface::Ptr& face) { return juce::Font (juce::FontOptions (face).withPointHeight (em).withFeatureEnabled (juce::FontFeatureTag ("tnum"))); };   // (figures of equal width)
                plain.push_back (make (f));
                scenic.push_back (make (em > 20.0f ? title : f));
            }
    }
};

inline juce::Font letters (Size size, Weight weight = Weight::regular)
{
    juce::SharedResourcePointer<Typefaces> t;
    return (Looks::scenic() ? t->scenic : t->plain)[(size_t) size * 3 + (size_t) weight];
}
/** The face of the name, for the few words that are written as it is. */
inline juce::Font nameLetters (float height)
{
    juce::SharedResourcePointer<Typefaces> t;
    return juce::Font (juce::FontOptions (t->name).withPointHeight (height));
}

inline float widthOf (const juce::String& text, const juce::Font& font) { return juce::GlyphArrangement::getStringWidth (font, text); }

/** A value as it is printed: with a real minus sign, a real times sign, and the sides of a pan as words. */
inline juce::String printed (const juce::String& value)
{
    if (value == "C") return "Center";
    if (value.startsWith ("L ") || value.startsWith ("R ")) return (value[0] == 'L' ? "Left " : "Right ") + value.substring (2);
    auto t = value.startsWithChar ('-') ? juce::String::charToString (0x2212) + value.substring (1) : value;
    return t.endsWith (" x") ? t.dropLastCharacters (1) + juce::String::charToString (0xd7) : t;
}

/** A number of things: 1,080. */
inline juce::String counted (int n) { return n < 1000 ? juce::String (n) : juce::String (n / 1000) + "," + juce::String (n % 1000).paddedLeft ('0', 3); }

enum class Align { left, centre, right };

/** Prints one line of text. x is where it starts, has its middle or ends, on its baseline. What is wider than room ends in dots. */
inline void print (juce::Graphics& g, const juce::String& text, float x, float baseline, const juce::Font& font, juce::Colour colour,
                   Align align = Align::left, float room = 4000.0f)
{
    if (text.isEmpty()) return;
    const float left = align == Align::left ? x : align == Align::right ? x - room : x - room * 0.5f;
    g.setFont (font);
    g.setColour (colour);
    g.drawText (text, juce::Rectangle<float> (left, baseline - font.getAscent(), room, font.getHeight()),
                align == Align::left ? juce::Justification::topLeft : align == Align::right ? juce::Justification::topRight : juce::Justification::centredTop, true);
}

inline void hairline (juce::Graphics& g, float x0, float x1, float y, juce::Colour colour = Colours::line)
{
    g.setColour (colour);
    g.fillRect (x0, y - Grid::hair * 0.5f, x1 - x0, Grid::hair);
}

/** An open angle: a list that opens (pointing down), a step back (left) or on (right). */
enum class Towards { down, left, right, up };
inline void chevron (juce::Graphics& g, juce::Point<float> at, float half, Towards towards, juce::Colour colour, float thickness = 1.8f)
{
    juce::Path p;
    p.startNewSubPath (-half, -half * 0.5f);
    p.lineTo (0.0f, half * 0.5f);
    p.lineTo (half, -half * 0.5f);
    const float turn = towards == Towards::down ? 0.0f : towards == Towards::left ? 0.25f : towards == Towards::up ? 0.5f : 0.75f;
    g.setColour (colour);
    g.strokePath (p, juce::PathStrokeType (thickness), juce::AffineTransform::rotation (turn * juce::MathConstants<float>::twoPi).translated (at));
}

/** The lamp of a switch: hot when it is on, an empty ring when it is off. */
inline void lamp (juce::Graphics& g, juce::Point<float> at, bool on, bool pointedAt, float radius = 7.0f)
{
    const auto r = juce::Rectangle<float> (radius * 2.0f, radius * 2.0f).withCentre (at);
    if (on && Looks::scenic())                                 // a drop of hot metal
    {
        juce::ColourGradient drop (Colours::white, at, Colours::glow, at.translated (radius, 0.0f), true);
        drop.addColour (0.55, Colours::gold);
        g.setGradientFill (drop);
        g.fillEllipse (r);
        return;
    }
    if (on) { g.setColour (Colours::gold); g.fillEllipse (r); }
    g.setColour (on || pointedAt ? Colours::print : Colours::soft);
    g.drawEllipse (r.reduced (0.9f), 1.8f);
}

/** The sign: a horn seen from the side, pointing up and right: mouthpiece, tube and bell. */
inline void drawSign (juce::Graphics& g, juce::Rectangle<float> r, juce::Colour colour)
{
    // Places along the horn, and how wide it is there to either side (tools/make_brand.py has the same).
    static constexpr float shape[][2] { { 0.0f, 0.105f }, { 0.055f, 0.105f }, { 0.13f, 0.052f }, { 0.52f, 0.052f }, { 0.66f, 0.072f }, { 0.77f, 0.108f }, { 0.86f, 0.165f }, { 0.93f, 0.24f }, { 1.0f, 0.36f } };
    const auto at = [r] (float along, float side)
    {
        const float d = side * 0.7071f;
        return juce::Point<float> (r.getX() + (0.08f + 0.64f * along + d) * r.getWidth(), r.getY() + (0.92f - 0.64f * along + d) * r.getHeight());
    };
    juce::Path p;
    p.startNewSubPath (at (0.0f, -shape[0][1]));
    for (const auto& s : shape) p.lineTo (at (s[0], -s[1]));
    for (int i = (int) std::size (shape); --i >= 0;) p.lineTo (at (shape[i][0], shape[i][1]));
    p.closeSubPath();
    g.setColour (colour);
    g.fillPath (p);
}

/** The name, 182 units wide and 39 high at scale 1, standing on its baseline. */
inline void drawName (juce::Graphics& g, juce::Point<float> baselineLeft, float scale)
{
    static const juce::Path name = []
    {
        juce::GlyphArrangement line; line.addLineOfText (nameLetters (40.0f), "Vaskikas", 0.0f, 0.0f);
        juce::Path p; line.createPath (p);
        p.applyTransform (juce::AffineTransform::scale (juce::jmin (184.0f / p.getBounds().getWidth(), 38.0f / p.getBounds().getHeight())));
        return p;
    }();
    const auto place = juce::AffineTransform::scale (scale).translated (baselineLeft);
    if (Looks::scenic()) { g.setColour (juce::Colours::black.withAlpha (0.55f)); g.fillPath (name, place.translated (0.0f, 1.6f)); }
    g.setGradientFill ({ Colours::name, baselineLeft.translated (0.0f, -30.0f * scale), Colours::nameFoot, baselineLeft, false });
    g.fillPath (name, place);
}

//==============================================================================
/** JUCE's own parts (menus, lists, text fields, tool tips, dialogs, the standalone's window) drawn by the same rules. */
class VaskikasLookAndFeel : public juce::LookAndFeel_V4
{
public:
    VaskikasLookAndFeel()                                              { takeColours(); }

    /** Takes the colours of the look that is on. */
    void takeColours()
    {
        setColourScheme ({ Colours::panel, Colours::well, Colours::well, Colours::line, Colours::print, Colours::raised, Colours::print, Colours::raised, Colours::print });
        const auto none = juce::Colours::transparentBlack;
        const std::pair<int, juce::Colour> colours[] = {
            { juce::ResizableWindow::backgroundColourId, Colours::panel },         { juce::Label::textColourId, Colours::print },
            { juce::ComboBox::backgroundColourId, Colours::well },                 { juce::ComboBox::outlineColourId, none },
            { juce::ComboBox::focusedOutlineColourId, none },                      { juce::ComboBox::textColourId, Colours::print },
            { juce::ComboBox::arrowColourId, Colours::soft },                      { juce::PopupMenu::backgroundColourId, Colours::well },
            { juce::PopupMenu::textColourId, Colours::print },                     { juce::PopupMenu::headerTextColourId, Colours::soft },
            { juce::PopupMenu::highlightedBackgroundColourId, Colours::raised },   { juce::PopupMenu::highlightedTextColourId, Colours::print },
            { juce::TextButton::buttonColourId, Colours::well },                   { juce::TextButton::buttonOnColourId, Colours::raised },
            { juce::TextButton::textColourOffId, Colours::print },                 { juce::TextButton::textColourOnId, Colours::print },
            { juce::ToggleButton::textColourId, Colours::print },                  { juce::ToggleButton::tickColourId, Colours::gold },
            { juce::ToggleButton::tickDisabledColourId, Colours::soft },           { juce::AlertWindow::backgroundColourId, Colours::panel },
            { juce::AlertWindow::textColourId, Colours::print },                   { juce::AlertWindow::outlineColourId, Colours::line },
            { juce::TextEditor::backgroundColourId, Colours::well },               { juce::TextEditor::textColourId, Colours::print },
            { juce::TextEditor::highlightColourId, Colours::raised },              { juce::TextEditor::highlightedTextColourId, Colours::print },
            { juce::TextEditor::outlineColourId, Colours::line },                  { juce::TextEditor::focusedOutlineColourId, Colours::print },
            { juce::CaretComponent::caretColourId, Colours::print },               { juce::ListBox::backgroundColourId, Colours::well },
            { juce::ListBox::outlineColourId, none },                              { juce::ListBox::textColourId, Colours::print },
            { juce::ScrollBar::thumbColourId, Colours::line },                     { juce::ScrollBar::trackColourId, none },
            { juce::Slider::thumbColourId, Colours::print },                       { juce::Slider::trackColourId, Colours::soft },
            { juce::Slider::backgroundColourId, Colours::line },                   { juce::Slider::textBoxTextColourId, Colours::print },
            { juce::Slider::textBoxOutlineColourId, none },                        { juce::Slider::textBoxBackgroundColourId, none },
            { juce::TooltipWindow::backgroundColourId, Colours::print },           { juce::TooltipWindow::textColourId, Colours::panel } };
        for (auto& [id, colour] : colours) setColour (id, colour);
    }

    /** Every font that names no typeface of its own (menus, dialogs) gets the embedded one. */
    juce::Typeface::Ptr getTypefaceForFont (const juce::Font& f) override
    {
        if (f.getTypefaceName() == juce::Font::getDefaultSansSerifFontName())
            if (auto t = faces->faces[f.isBold() ? 2 : 0])
                return t;
        return LookAndFeel_V4::getTypefaceForFont (f);
    }

    std::unique_ptr<juce::DropShadower> createDropShadowerForComponent (juce::Component&) override { return nullptr; }

    //==============================================================================
    void drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour& base, bool over, bool down) override
    {
        g.setColour (over || down || b.getToggleState() ? Colours::raised : base);
        g.fillRect (b.getLocalBounds());
    }
    juce::Font getTextButtonFont (juce::TextButton&, int) override     { return letters (Size::body, Weight::medium); }

    void drawToggleButton (juce::Graphics& g, juce::ToggleButton& b, bool over, bool) override
    {
        const float middle = (float) b.getHeight() * 0.5f;
        lamp (g, { 7.0f, middle }, b.getToggleState(), over);
        const auto font = letters (Size::body, Weight::regular);
        print (g, b.getButtonText(), 22.0f, middle + 6.0f, font, b.isEnabled() ? Colours::print : Colours::soft, Align::left, (float) b.getWidth() - 22.0f);
    }

    //==============================================================================
    void drawComboBox (juce::Graphics& g, int width, int height, bool, int, int, int, int, juce::ComboBox& box) override
    {
        const bool lit = box.isEnabled() && (box.isMouseOver (true) || box.isPopupActive());
        const bool inTable = isBare (box);
        const auto place = juce::Rectangle<int> (width, height).toFloat();
        if (! inTable) sunk (g, place, lit ? Colours::raised : Colours::well);
        else if (lit) { g.setColour (Colours::raised); g.fillRect (place); }
        if (lit || ! inTable)
            chevron (g, { (float) width - (inTable ? 10.0f : 14.0f), (float) height * 0.5f }, inTable ? 4.0f : 5.0f, Towards::down, lit ? Colours::print : Colours::soft);
    }
    juce::Font getComboBoxFont (juce::ComboBox& box) override          { return letters (isBare (box) ? Size::small : Size::body); }
    void positionComboBoxText (juce::ComboBox& box, juce::Label& label) override
    {
        label.setBorderSize ({ 0, 8, 0, 0 });
        label.setBounds (0, 0, box.getWidth() - (isBare (box) ? 16 : 24), box.getHeight());
        label.setFont (getComboBoxFont (box));
        label.setMinimumHorizontalScale (1.0f);
    }
    void drawLabel (juce::Graphics& g, juce::Label& label) override
    {
        g.fillAll (label.findColour (juce::Label::backgroundColourId));
        if (label.isBeingEdited()) return;
        const auto area = label.getBorderSize().subtractedFrom (label.getLocalBounds());
        g.setColour (label.findColour (juce::Label::textColourId).withMultipliedAlpha (label.isEnabled() ? 1.0f : 0.6f));
        g.setFont (getLabelFont (label));
        g.drawText (label.getText(), area, label.getJustificationType(), true);       // (one size: what is too long ends in dots)
    }

    //==============================================================================
    juce::Font getPopupMenuFont() override                             { return letters (Size::body); }
    int  getPopupMenuBorderSize() override                             { return 8; }
    void drawPopupMenuBackground (juce::Graphics& g, int width, int height) override
    {
        g.fillAll (Colours::well);
        g.setColour (Colours::line);
        g.drawRect (0, 0, width, height, 1);
    }
    void drawPopupMenuItem (juce::Graphics& g, const juce::Rectangle<int>& area, bool isSeparator, bool isActive, bool isHighlighted, bool isTicked,
                            bool hasSubMenu, const juce::String& text, const juce::String& shortcut, const juce::Drawable*, const juce::Colour*) override
    {
        const auto r = area.toFloat();
        if (isSeparator) { hairline (g, r.getX() + 8.0f, r.getRight() - 8.0f, r.getCentreY()); return; }
        if (isHighlighted && isActive) { g.setColour (Colours::raised); g.fillRect (area.reduced (1, 0)); }
        if (isTicked) lamp (g, { r.getX() + 16.0f, r.getCentreY() }, true, false, 5.0f);
        const auto colour = isActive ? Colours::print : Colours::line;
        print (g, text, r.getX() + 30.0f, r.getCentreY() + 6.0f, getPopupMenuFont(), colour, Align::left, r.getWidth() - 46.0f);
        if (hasSubMenu) chevron (g, { r.getRight() - 14.0f, r.getCentreY() }, 5.0f, Towards::right, isHighlighted ? Colours::print : Colours::soft);
        if (shortcut.isNotEmpty()) print (g, shortcut, r.getRight() - 12.0f, r.getCentreY() + 6.0f, letters (Size::small), Colours::soft, Align::right);
    }
    void drawPopupMenuSectionHeader (juce::Graphics& g, const juce::Rectangle<int>& area, const juce::String& name) override
    {
        print (g, name, (float) area.getX() + 12.0f, (float) area.getBottom() - 8.0f, letters (Size::small), Colours::soft);
    }
    void getIdealPopupMenuItemSize (const juce::String& text, bool isSeparator, int, int& width, int& height) override
    {
        height = isSeparator ? 9 : 28;
        width  = isSeparator ? 60 : juce::roundToInt (widthOf (text, getPopupMenuFont())) + 58;
    }
    void drawPopupMenuUpDownArrow (juce::Graphics& g, int width, int height, bool up) override
    {
        g.setColour (Colours::well);
        g.fillRect (1, 0, width - 2, height);
        chevron (g, { (float) width * 0.5f, (float) height * 0.5f }, 5.0f, up ? Towards::up : Towards::down, Colours::print);
    }

    //==============================================================================
    void fillTextEditorBackground (juce::Graphics& g, int, int, juce::TextEditor& e) override { g.fillAll (e.findColour (juce::TextEditor::backgroundColourId)); }
    void drawTextEditorOutline (juce::Graphics& g, int width, int height, juce::TextEditor& e) override
    {
        hairline (g, 0.0f, (float) width, (float) height - 1.0f, e.hasKeyboardFocus (true) && ! e.isReadOnly() ? Colours::print : e.isMouseOver (true) ? Colours::soft : Colours::line);
    }

    int  getDefaultScrollbarWidth() override                           { return 14; }
    int  getMinimumScrollbarThumbSize (juce::ScrollBar&) override      { return 32; }
    void drawScrollbar (juce::Graphics& g, juce::ScrollBar&, int x, int y, int width, int height, bool vertical, int start, int size, bool over, bool down) override
    {
        if (size <= 0) return;
        const auto thumb = vertical ? juce::Rectangle<int> (x + width / 2 - 3, y + start, 6, size) : juce::Rectangle<int> (x + start, y + height / 2 - 3, size, 6);
        g.setColour (over || down ? Colours::soft : Colours::line);
        g.fillRect (thumb);
    }

    void drawCornerResizer (juce::Graphics& g, int w, int h, bool over, bool dragging) override
    {
        g.setColour (over || dragging ? Colours::print : Colours::line);
        for (const float at : { 0.2f, 0.5f, 0.8f }) g.drawLine ((float) w * at, (float) h, (float) w, (float) h * at, 1.5f);
    }

    //==============================================================================
    /** Tool tips are paper labels: dark on cream. */
    juce::Rectangle<int> getTooltipBounds (const juce::String& tip, juce::Point<int> at, juce::Rectangle<int> parentArea) override
    {
        const auto layout = tipLayout (tip);
        const int w = (int) std::ceil (layout.getWidth()) + 20, h = (int) std::ceil (layout.getHeight()) + 14;
        return juce::Rectangle<int> (at.x > parentArea.getCentreX() ? at.x - (w + 12) : at.x + 20, at.y > parentArea.getCentreY() ? at.y - (h + 8) : at.y + 16, w, h)
                   .constrainedWithin (parentArea);
    }
    void drawTooltip (juce::Graphics& g, const juce::String& tip, int width, int height) override
    {
        g.fillAll (Colours::print);
        tipLayout (tip).draw (g, juce::Rectangle<int> (width, height).toFloat().reduced (10.0f, 6.0f));
    }

    //==============================================================================
    juce::Font getLabelFont (juce::Label& label) override
    {
        return label.getFont().getTypefaceName() == juce::Font::getDefaultSansSerifFontName() ? letters (Size::body) : label.getFont();
    }
    juce::Font getAlertWindowTitleFont() override                      { return letters (Size::title, Weight::semibold); }
    juce::Font getAlertWindowMessageFont() override                    { return letters (Size::body); }
    juce::Font getAlertWindowFont() override                           { return letters (Size::body); }

    //==============================================================================
    // The window of the standalone app and of its audio settings.
    void drawDocumentWindowTitleBar (juce::DocumentWindow& window, juce::Graphics& g, int w, int h, int, int, const juce::Image*, bool) override
    {
        g.fillAll (Colours::well);
        print (g, window.getName(), (float) w * 0.5f, (float) h * 0.5f + 5.0f, letters (Size::small, Weight::medium), window.isActiveWindow() ? Colours::print : Colours::soft, Align::centre);
    }
    void fillResizableWindowBackground (juce::Graphics& g, int, int, const juce::BorderSize<int>&, juce::ResizableWindow&) override { g.fillAll (Colours::well); }
    void drawResizableFrame (juce::Graphics&, int, int, const juce::BorderSize<int>&) override {}

    juce::Button* createDocumentWindowButton (int type) override
    {
        struct WindowButton : juce::Button
        {
            WindowButton (const juce::String& name, int t) : juce::Button (name), type (t) {}
            void paintButton (juce::Graphics& g, bool over, bool down) override
            {
                const bool closes = type == juce::DocumentWindow::closeButton;
                g.fillAll (! (over || down) ? Colours::well : closes ? Colours::red : Colours::raised);
                g.setColour (Colours::print);
                const auto r = getLocalBounds().toFloat().withSizeKeepingCentre (10.0f, 10.0f);
                if (type == juce::DocumentWindow::minimiseButton) g.drawLine (r.getX(), r.getCentreY(), r.getRight(), r.getCentreY(), Grid::hair);
                else if (! closes) g.drawRect (r, Grid::hair);
                else
                {
                    g.drawLine ({ r.getTopLeft(), r.getBottomRight() }, Grid::hair);
                    g.drawLine ({ r.getBottomLeft(), r.getTopRight() }, Grid::hair);
                }
            }
            const int type;
        };
        return new WindowButton (type == juce::DocumentWindow::closeButton ? "Close" : type == juce::DocumentWindow::minimiseButton ? "Minimize" : "Maximize", type);
    }

private:
    /** A choice in the rows of a table: no field, smaller letters. */
    static bool isBare (juce::ComboBox& box)                           { return box.findColour (juce::ComboBox::backgroundColourId).isTransparent(); }

    static juce::TextLayout tipLayout (const juce::String& tip)
    {
        juce::AttributedString s;
        s.setJustification (juce::Justification::topLeft);
        s.append (tip, letters (Size::small, Weight::medium), Colours::panel);
        juce::TextLayout layout;
        layout.createLayoutWithBalancedLineLengths (s, 360.0f);
        return layout;
    }

    juce::SharedResourcePointer<Typefaces> faces;
};

} // namespace vaskikas
