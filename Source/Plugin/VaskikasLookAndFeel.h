/*
  ==============================================================================
    Vaskikas - VaskikasLookAndFeel.h

    The sheet of rules the window is drawn by. Every colour, letter size, line
    and distance is named here by the job it does, and nothing in the window sets
    one of its own.

    The idea is a forge for copper, bronze and brass: vaski is an old Finnish word
    for them. The window is a sheet of bronze that was hammered by hand, and it
    keeps still: marks and sheen lie low enough that every word stands clear.

      bronze  the panel, hammered. The header is a plate of copper
      soot    under graphs, lists and choices: sunk into the sheet
      brass   what is turned by hand: the faces of the knobs, the name
      cream   everything that is printed: words, scales, curves
      patina  the green of old copper: what is shown or picked, or pointed at
      heat    only what is on, or sounding at this moment: metal out of the fire,
              dark red when it is faint, orange, then yellow
      red     only what calls for care: too loud, delete, panic

    The surfaces (Metal) are worked out once, when the first window opens, and are
    pictures from then on: they cost nothing while the synth plays.

    One more set of colours is not the panel's own: the sixteen note colours of
    FL Studio's piano roll (Colours::note). They appear only as the small swatches
    of the legend that says how the players play each colour, so that it can be
    read against the piano roll at a glance.

    Letters: Barlow Semi Condensed (SIL Open Font License 1.1, Resources/Fonts/
    OFL-Barlow.txt), embedded so the window looks the same on every computer, in
    four sizes and three weights, with figures of equal width. The name is drawn
    lettering of its own: one stroke width, every open end cut at 45 degrees.
  ==============================================================================
*/
#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include <map>
#include "BinaryData.h"

namespace vaskikas
{

/** Trial of the brassworks: a folder with sheet.png and title.ttf. */
inline const juce::String& art() { static const juce::String a = juce::SystemStats::getEnvironmentVariable ("VASKIKAS_ART", {}); return a; }

namespace Colours
{
    // The sheet
    inline const juce::Colour panel   { 0xff2d1f18 };   // the front panel, where it is flat
    inline const juce::Colour well    { 0xff150e0b };   // under graphs, lists and choices
    inline const juce::Colour stripe  { 0xff241812 };   // every other row of a table
    inline const juce::Colour raised  { 0xff7a4a1a };   // what is shown or picked, and what the mouse points at
    inline const juce::Colour disc    { 0xff1d130e };   // the black keys
    // The print
    inline const juce::Colour print   { 0xfff8ecdb };   // names, curves
    inline const juce::Colour soft    { 0xffd8bd9e };   // values and second words
    inline const juce::Colour line    { 0xff94694a };   // hairlines
    inline const juce::Colour grid    { 0xff33231a };   // the lines of a graph
    inline const juce::Colour area    { 0xff5a2c14 };   // under a curve
    inline const juce::Colour bar     { 0xff8a5330 };   // bars that can be dragged
    // The signals
    inline const juce::Colour gold    { 0xffffbc42 };   // on, or sounding now
    inline const juce::Colour red     { 0xfff0341f };   // careful

    // The metal
    inline const juce::Colour copper  { 0xff713b23 };   // the plate of the header
    inline const juce::Colour brass   { 0xffd79a5a };   // the face of a knob, in the middle of its sheen
    inline const juce::Colour groove  { 0xff1a0e08 };   // what is cut into metal: the pointer of a knob
    inline const juce::Colour ember   { 0xffb8330f };   // the faint end of the heat
    inline const juce::Colour glow    { 0xffff7d1f };   // its middle
    inline const juce::Colour white   { 0xffffedb5 };   // its hottest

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
/** The surfaces: the hammered sheet and the turned faces of the knobs. Worked out once and shared while any window is open. */
class Metal
{
public:
    static constexpr int width = 1840, height = 1040;

    /** The sheet at the size it has on the screen, so that drawing it is copying. */
    const juce::Image& sheetFor (float scale)
    {
        const int w = juce::roundToInt ((float) width * scale), h = juce::roundToInt ((float) height * scale);
        if (w == width && h == height) return sheet;
        if (scaled.getWidth() != w) scaled = sheet.rescaled (w, h, juce::Graphics::highResamplingQuality);
        return scaled;
    }

    /** The face of a knob, turned on a lathe: rings, and the sheen that stands still while the pointer moves. */
    const juce::Image& faceFor (float radius, bool lit)
    {
        auto& face = faces[{ juce::roundToInt (radius * 4.0f), lit }];
        if (face.isNull()) face = turned (radius, lit);
        return face;
    }

    Metal() : sheet (juce::Image::RGB, width, height, false)
    {
        hammer();
        if (art().isEmpty()) return;
        const auto painted = juce::ImageFileFormat::loadFrom (juce::File (art()).getChildFile ("sheet.png"));
        juce::Graphics (sheet).drawImage (painted, juce::Rectangle<float> (1840.0f, 880.0f));
        fine = painted;
    }
    juce::Image fine;

private:
    static float noise (int x, int y, juce::uint32 seed = 0) noexcept                   // 0 to 1, the same every time
    {
        auto h = (juce::uint32) x * 374761393u + (juce::uint32) y * 668265263u + seed * 2246822519u;
        h = (h ^ (h >> 13)) * 1274126177u;
        return (float) ((h ^ (h >> 16)) & 0xffff) / 65535.0f;
    }
    static float cloud (float x, float y, juce::uint32 seed) noexcept
    {
        const int i = (int) std::floor (x), j = (int) std::floor (y);
        float u = x - (float) i, v = y - (float) j;
        u = u * u * (3.0f - 2.0f * u); v = v * v * (3.0f - 2.0f * v);
        return (noise (i, j, seed) * (1.0f - u) + noise (i + 1, j, seed) * u) * (1.0f - v) + (noise (i, j + 1, seed) * (1.0f - u) + noise (i + 1, j + 1, seed) * u) * v;
    }
    static juce::uint8 byte (float v) noexcept { return (juce::uint8) juce::jlimit (0.0f, 255.0f, v); }

    /** Every blow of the hammer leaves a shallow bowl; where two meet there is an edge. The light comes from above, a little from the left. */
    void hammer()
    {
        constexpr float cell = 36.0f;
        const juce::Image::BitmapData out (sheet, juce::Image::BitmapData::writeOnly);
        for (int y = 0; y < height; ++y)
        {
            const bool plate = y < Grid::header;
            const auto base = plate ? Colours::copper : Colours::panel;
            const float r = (float) base.getRed(), g = (float) base.getGreen(), b = (float) base.getBlue(), depth = plate ? 0.17f : 0.15f;
            const float edge = plate ? 0.10f * std::exp (-(float) y / 3.0f) - 0.22f * std::exp (-(float) (Grid::header - y) / 5.0f) : -0.55f * std::exp (-(float) (y - Grid::header) / 5.0f);
            for (int x = 0; x < width; ++x)
            {
                const int i = (int) ((float) x / cell), j = (int) ((float) y / cell);
                float far[9], bowls[9], nearest = 1.0e9f;
                for (int k = 0; k < 9; ++k)
                {
                    const int ci = i + k % 3 - 1, cj = j + k / 3 - 1;
                    const float ex = (float) x - ((float) ci + 0.1f + 0.8f * noise (ci, cj, 1)) * cell, ey = (float) y - ((float) cj + 0.1f + 0.8f * noise (ci, cj, 2)) * cell;
                    far[k] = std::sqrt (ex * ex + ey * ey); nearest = std::min (nearest, far[k]);
                    bowls[k] = 1.25f * (ex * 0.45f + ey * 0.9f) / cell + 0.16f * (noise (ci, cj, 3) - 0.5f);      // the far side of a bowl catches the light, and none is like the one beside it
                }
                float bowl = 0.0f, sum = 0.0f;                                           // the edge between two is worn round
                for (int k = 0; k < 9; ++k)
                    if (const float beyond = (far[k] - nearest) * (1.0f / 7.0f); beyond < 1.0f) { const float w = (1.0f - beyond) * (1.0f - beyond); bowl += w * bowls[k]; sum += w; }
                bowl /= sum;
                const float shade = 1.0f + depth * bowl + 0.045f * (noise (x, y, 4) - 0.5f) + 0.05f * (noise (x / 7, y, 6) - 0.5f) + edge;
                const float patina = juce::jmax (0.0f, cloud ((float) x / 260.0f, (float) y / 170.0f, 7) - 0.52f) * (plate ? 0.0f : 0.5f);
                const float warm = 0.9f + 0.22f * cloud ((float) x / 410.0f, (float) y / 300.0f, 8);
                out.setPixelColour (x, y, juce::Colour (byte (r * shade * warm * (1.0f - patina)), byte (g * shade * warm * (1.0f + 0.5f * patina)), byte (b * shade * warm * (1.0f + 0.7f * patina))));
            }
        }
    }

    static juce::Image turned (float radius, bool lit)
    {
        constexpr float fine = 3.0f;                                                    // (three points a unit: sharp on every screen)
        const float full = radius + 3.0f;
        const int size = (int) std::ceil (full * 2.0f * fine);
        juce::Image image (juce::Image::ARGB, size, size, true);
        const juce::Image::BitmapData out (image, juce::Image::BitmapData::writeOnly);
        const float r0 = (float) Colours::brass.getRed(), g0 = (float) Colours::brass.getGreen(), b0 = (float) Colours::brass.getBlue();
        for (int y = 0; y < size; ++y)
            for (int x = 0; x < size; ++x)
            {
                const float dx = ((float) x + 0.5f) / fine - full, dy = ((float) y + 0.5f) / fine - full, d = std::sqrt (dx * dx + dy * dy);
                const float shadow = 0.6f * juce::jlimit (0.0f, 1.0f, (radius + 2.6f - std::sqrt (dx * dx + (dy - 1.6f) * (dy - 1.6f))) / 3.0f);
                const float cover = juce::jlimit (0.0f, 1.0f, (radius - d) * fine + 0.5f);
                if (cover <= 0.0f && shadow <= 0.0f) continue;
                const float a = std::atan2 (dy, dx), rim = juce::jmax (1.8f, radius * 0.09f);
                float v = 0.70f + 0.20f * std::cos (2.0f * (a + 2.2f)) + 0.09f * std::cos (4.0f * a + 1.1f) + 0.05f * (noise ((int) (d * 2.4f), 1, 9) - 0.5f);
                if (d > radius - rim) v = 0.62f - 0.42f * (dy * 0.9f + dx * 0.45f) / juce::jmax (1.0f, d);      // the bevel round it
                else if (d > radius - rim - 0.9f) v *= 0.6f;
                if (lit) v = v * 1.12f + 0.06f;
                const float alpha = cover + shadow * (1.0f - cover), k = cover / juce::jmax (0.001f, alpha), cool = juce::jmax (0.0f, v - 0.85f) * 90.0f;
                out.setPixelColour (x, y, juce::Colour (byte (r0 * v * k * 1.06f), byte ((g0 * v + cool * 0.4f) * k), byte ((b0 * v + cool * 0.7f) * k), alpha));
            }
        return image;
    }

    juce::Image sheet, scaled;
    std::map<std::pair<int, bool>, juce::Image> faces;
};

/** A place sunk into the sheet: soot, with its upper edge in the shade and its lower edge in the light. */
inline void sunk (juce::Graphics& g, juce::Rectangle<float> r, juce::Colour colour = Colours::well)
{
    g.setColour (colour.withMultipliedAlpha (art().isEmpty() ? 1.0f : 0.72f));
    g.fillRect (r);
    g.setColour (juce::Colours::black.withAlpha (0.55f));
    g.fillRect (r.withHeight (2.0f));
    g.setColour (Colours::line.withAlpha (0.45f));
    g.fillRect (r.withTop (r.getBottom() - 1.0f));
}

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
    std::vector<juce::Font> fonts;      // size by size, three weights each

    Typefaces()
    {
        juce::MemoryBlock t;
        const bool own = art().isNotEmpty() && juce::File (art()).getChildFile ("title.ttf").loadFileAsData (t);
        for (const float em : { 15.0f, 17.0f, 22.0f, 40.0f })
            for (auto& f : faces)
              if (const auto face = own && em > 20.0f ? juce::Typeface::createSystemTypefaceFor (t.getData(), t.getSize()) : f)
                fonts.emplace_back (juce::FontOptions (face).withPointHeight (em).withFeatureEnabled (juce::FontFeatureTag ("tnum")));   // (figures of equal width)
    }
};

inline juce::Font letters (Size size, Weight weight = Weight::regular)
{
    juce::SharedResourcePointer<Typefaces> t;
    return t->fonts[(size_t) size * 3 + (size_t) weight];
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
    if (on)                                                    // a drop of hot metal
    {
        juce::ColourGradient drop (Colours::white, at, Colours::glow, at.translated (radius, 0.0f), true);
        drop.addColour (0.55, Colours::gold);
        g.setGradientFill (drop);
        g.fillEllipse (r);
        return;
    }
    g.setColour (pointedAt ? Colours::print : Colours::soft);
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

/** The face of the name, for the few words that are written as it is. */
inline juce::Font nameLetters (float height)
{
    static const auto face = [] { juce::MemoryBlock b; juce::File (art()).getChildFile ("name.ttf").loadFileAsData (b); return juce::Typeface::createSystemTypefaceFor (b.getData(), b.getSize()); }();
    return juce::Font (juce::FontOptions (face).withPointHeight (height));
}
/** The name, 182 units wide and 39 high at scale 1, standing on its baseline. */
inline void drawName (juce::Graphics& g, juce::Point<float> baselineLeft, float scale)
{
    if (art().isNotEmpty())
    {
        juce::GlyphArrangement line; line.addLineOfText (nameLetters (40.0f), "Vaskikas", 0.0f, 0.0f);
        juce::Path p; line.createPath (p);
        p.applyTransform (juce::AffineTransform::scale (scale * std::min (184.0f / p.getBounds().getWidth(), 38.0f / p.getBounds().getHeight())).translated (baselineLeft));
        g.setColour (juce::Colours::black.withAlpha (0.55f)); g.fillPath (p, juce::AffineTransform::translation (0.0f, 1.6f));
        g.setGradientFill ({ juce::Colour (0xffffe0a0), baselineLeft.translated (0.0f, -30.0f * scale), juce::Colour (0xffd99a3c), baselineLeft, false }); g.fillPath (p);
        return;
    }
    static const juce::Path name = []
    {
        juce::Path p;
        const auto stem = [&p] (float x, float top)      { p.startNewSubPath (x, top); p.lineTo (x, 0.0f); };
        const auto arc  = [&p] (float x, float y, float r, float from, float to, bool isStart = false)      // in quarters of a turn from 12 o'clock
        {
            p.addCentredArc (x, y, r, r, 0.0f, from * juce::MathConstants<float>::halfPi, to * juce::MathConstants<float>::halfPi, isStart);
        };
        const auto letterS = [&] (float x)
        {
            arc (x + 3.95f, -18.05f, 5.05f, 0.5f, 0.0f, true);
            arc (x,         -18.05f, 5.05f, 4.0f, 2.0f);
            arc (x + 3.95f,  -7.95f, 5.05f, 0.0f, 2.0f);
            arc (x,          -7.95f, 5.05f, 2.0f, 2.5f);
        };
        const auto letterA = [&] (float x)
        {
            arc (x + 7.2f, -14.9f, 8.2f, 3.0f, 5.0f, true);   arc (x + 7.2f, -11.1f, 8.2f, 1.0f, 3.0f);   p.closeSubPath();
            stem (x + 15.4f, -26.0f);
        };
        const auto letterK = [&] (float x)
        {
            stem (x, -37.5f);
            p.startNewSubPath (x + 13.2f, -26.0f);   p.lineTo (x + 2.0f, -12.4f);
            p.startNewSubPath (x + 5.4f, -15.4f);    p.lineTo (x + 14.4f, 0.0f);
        };
        p.startNewSubPath (0.6f, -36.0f);   p.lineTo (11.8f, -2.6f);   p.lineTo (13.4f, -2.6f);   p.lineTo (24.6f, -36.0f);                             // V
        letterA (31.0f);
        letterS (60.4f);
        letterK (80.0f);
        stem (106.4f, -26.0f);                                                                                                                        // i
        letterK (118.0f);
        letterA (141.0f);
        letterS (170.4f);

        juce::Path outline;
        juce::PathStrokeType (5.8f, juce::PathStrokeType::mitered, juce::PathStrokeType::butt).createStrokedPath (outline, p, {}, 8.0f);
        outline.addQuadrilateral (106.4f, -38.4f, 111.1f, -33.7f, 106.4f, -29.0f, 101.7f, -33.7f);                                               // the point
        outline.applyTransform (juce::AffineTransform::translation (2.2f, 0.0f));
        return outline;
    }();
    const auto place = juce::AffineTransform::scale (scale).translated (baselineLeft);
    g.setColour (juce::Colours::black.withAlpha (0.5f));                                                                                         // cast, and set on the plate
    g.fillPath (name, place.translated (0.0f, 1.8f * scale));
    juce::ColourGradient cast (Colours::white, 0.0f, baselineLeft.y - 38.0f * scale, Colours::brass, 0.0f, baselineLeft.y, false);
    cast.addColour (0.55, Colours::gold.interpolatedWith (Colours::white, 0.45f));
    g.setGradientFill (cast);
    g.fillPath (name, place);
}

//==============================================================================
/** JUCE's own parts (menus, lists, text fields, tool tips, dialogs, the standalone's window) drawn by the same rules. */
class VaskikasLookAndFeel : public juce::LookAndFeel_V4
{
public:
    VaskikasLookAndFeel()
        : LookAndFeel_V4 (ColourScheme (Colours::panel, Colours::well, Colours::well, Colours::line, Colours::print, Colours::raised, Colours::print, Colours::raised, Colours::print))
    {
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
        g.setColour (label.findColour (juce::Label::textColourId).withMultipliedAlpha (label.isEnabled() ? 1.0f : 0.5f));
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
        return new WindowButton (type == juce::DocumentWindow::closeButton ? "Close" : type == juce::DocumentWindow::minimiseButton ? "Minimise" : "Maximise", type);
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
