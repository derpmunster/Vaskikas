/*
  ==============================================================================
    Vaskikas - WindBand.h

    THE PLAYERS: who plays which note, and how. Everything that blows sits here,
    beside the synth's voices (PerNoteVoice.h): a key can sound in both.

    A LINE is a part of the music: one player, or a few who play it together. It
    plays one note at a time, as wind players do.

    WHO TAKES A NOTE (noteOn)
      Notes of one color (FL Studio) or MIDI channel are one part of the music.
        one note of the color is held, and another begins under it     the same line goes on to it: a slur
        keys struck together (within 35 ms), or two notes held already  a line of its own for each
        the color has a line that has just been let go                 the same players take a new stroke, and their
                                                                       old note is gone before it begins
      A key let go while an older one of its line is still down goes back to that one, slurred (a trill by hand).

    HOW IT IS PLAYED (read)
      Every color has a way of playing (WindLane). The first reads by itself:
        softer than a third              a soft tongue, the note grows
        harder than four fifths          an accent, which lands above its level
        known to be shorter than 0.14 s  short, stopped by the tongue; up to 0.35 s: detached
        closer than 0.15 s to the last   double tongue: every other syllable is a weaker one
        under a held note                slurred: finger, valve, lip or slide, as the instrument has it
      The figures of the joins and the ends are those of recorded players (docs/WIND_NOTES.md).
  ==============================================================================
*/
#pragma once

#include <array>
#include <memory>
#include <vector>
#include "PerNoteVoice.h"
#include "Hybrid.h"
#include "PipeOrgan.h"
#include "StagePlaces.h"
#include "WindInstruments.h"
#include "Chamber.h"

namespace vaskikas::dsp
{

/** The way a color plays. New ones only at the end: sounds store the place in the list. */
enum class WindLane : int { automatic = 0, tongued, soft, staccato, accented, legatoTongue, slurred, doubleTongue, scoop, fall, doit, shake, trill, flutter, growl, count };
inline constexpr const char* kWindLaneNames[] { "Auto", "Tongued", "Soft", "Staccato", "Accented", "Legato tongue", "Slurred", "Double tongue", "Scoop", "Fall", "Doit", "Shake", "Trill", "Flutter tongue", "Growl" };
inline constexpr int kWindLaneSlots = 32;            // (room for more of them in the parameters)

/** The colors as they come: the first reads by itself (FL Studio's own green, and MIDI channel 1, where everything arrives that knows
    nothing of colors), the next fourteen play one way each, and the last reads again: a second part. */
inline constexpr int kWindLaneOfColor[16] { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 0 };

/** What every note gets, whatever its color. */
enum class WindFrill : int { none = 0, automatic, scoop, fall, doit, shake, trill, flutter, growl, count };
inline constexpr const char* kWindFrillNames[] { "None", "By feel", "Scoop", "Fall", "Doit", "Shake", "Trill", "Flutter tongue", "Growl" };

/** Who sits in a group. */
struct WindRow { int instrument, players, low, high; float db, x; bool front = false; };      // front: stands before the others and is blown as the soloist is, with a ring of its own

struct WindGroup { const char* name; bool oneEach; int rows; WindRow row[6]; };        // oneEach: every note goes to the one player it suits best who is free
inline bool hasFront (const WindGroup& g) noexcept { for (int r = 0; r < g.rows; ++r) if (g.row[r].front) return true; return false; }
inline constexpr int kWindGroups = 11, kPopHorns = 4, kSaxQuartet = 6, kStreetHorns = 10;     // (new ones at the end: sounds store the place in the list)
inline const WindGroup* windGroups() noexcept
{
    static const WindGroup all[kWindGroups]
    {
        { "Trumpet Section",       false, 1, { { idTrumpet,  3, 0, 127, 0, 0.0f } } },
        { "Horn Section",          false, 1, { { idHorn,     3, 0, 127, 0, -1.5f } } },
        { "Trombone Section",      false, 2, { { idTrombone, 3, 45, 127, 0, 1.5f }, { idBassTrombone, 2, 0, 44, 0, 2.5f } } },
        { "Full Brass",            false, 5, { { idTuba, 1, 0, 43, 0, 3.0f }, { idBassTrombone, 1, 34, 50, -1, 2.2f }, { idTrombone, 2, 46, 62, 0, 1.2f }, { idHorn, 2, 53, 69, 0, -2.5f }, { idTrumpet, 2, 61, 127, -1, -0.5f } } },
        { "Pop Horns",             false, 4, { { idTrumpet, 1, 58, 127, -2, -0.8f }, { idTenorSax, 1, 44, 76, -3, 0.0f }, { idTrombone, 1, 34, 72, -3, 0.9f }, { idBariSax, 1, 0, 50, -3, 1.5f } } },
        { "Big Band Saxes",        false, 3, { { idAltoSax, 2, 56, 127, 0, 0.0f }, { idTenorSax, 2, 45, 70, 0, -1.4f }, { idBariSax, 1, 0, 54, 0, 1.8f } } },
        { "Sax Quartet",           true,  4, { { idSopranoSax, 1, 60, 127, -1, -1.6f }, { idAltoSax, 1, 53, 77, 0, -0.5f }, { idTenorSax, 1, 45, 72, 0, 0.6f }, { idBariSax, 1, 0, 60, 1, 1.6f } } },
        { "Wind Quintet",          true,  5, { { idFlute, 1, 67, 127, 0, -1.8f }, { idOboe, 1, 62, 86, -1, -0.8f }, { idClarinet, 1, 52, 80, 0, 0.8f }, { idHorn, 1, 41, 67, -1, 0.1f }, { idBassoon, 1, 0, 60, 1, 1.8f } } },
        { "Orchestral Woodwinds",  false, 5, { { idPiccolo, 1, 94, 127, -4, -1.0f }, { idFlute, 2, 70, 96, 0, -0.9f }, { idOboe, 2, 64, 84, -1, 0.8f }, { idClarinet, 2, 52, 76, 0, -0.8f }, { idBassoon, 2, 0, 58, 1, 0.9f } } },
        // The full brass and the pop horns once more, with one tuba under them that carries the bass alone.
        { "Marching Brass",        false, 4, { { idTuba, 1, 0, 51, -1.5f, 0.9f, true }, { idTrombone, 2, 52, 62, 0, 1.2f }, { idHorn, 2, 53, 69, 0, -2.5f }, { idTrumpet, 2, 61, 127, -1, -0.5f } } },
        { "Street Horns",          false, 4, { { idTrumpet, 1, 58, 127, -2, -0.8f }, { idTenorSax, 1, 52, 76, -3, 0.0f }, { idTrombone, 1, 52, 72, -3, 0.9f }, { idTuba, 1, 0, 51, -3.5f, 0.9f, true } } },
    };
    return all;
}
/** One list for the panel: the soloists, then room for more of them, then the groups. */
inline constexpr int kWindFirstGroup = 40, kWindOrgan = 60, kWindChoices = 96;
/** Trumpets and horns on top of a whole orchestra (Orchestra.h), at the heights that a loud chord of Beethoven has them. Nobody can choose them, so they are not in the list. */
inline constexpr int kWindHigh = 59;
inline const WindGroup& windGroupAt (int choice) noexcept
{
    static const WindGroup high { "High Brass", false, 2, { { idTrumpet, 2, 66, 84, 0, 0.7f }, { idHorn, 2, 57, 76, -1, -1.4f } } };
    return choice == kWindHigh ? high : windGroups()[choice - kWindFirstGroup];
}
inline constexpr int kMachineFirst = 24;      // where the machine tones begin among the second instruments (WindParams::other)
inline const char* windChoiceName (int choice) noexcept
{
    if (choice >= 0 && choice < kWindInstruments) return windInstruments()[choice].name;
    if (choice >= kWindFirstGroup && choice < kWindFirstGroup + kWindGroups) return windGroups()[choice - kWindFirstGroup].name;
    if (choice == kWindOrgan) return "Pipe Organ";
    return "-";
}

struct WindParams
{
    bool  on = false;
    int   choice = 0;                    // who plays: an instrument or a group (see windChoiceName)
    int   other = -1;                    // a second instrument the tone can go over to (-1: none) ..
    float morph = 0.0f;                  // .. and how far it has (the engine moves it)
    std::array<int, 16> lanes = std::to_array (kWindLaneOfColor);                  // WindLane of each color
    int   frill = 0; float frills = 0.5f;
    int   mute = 0; float muteOpen = 0.0f;
    float vibrato = 0.5f, vibDelay = 0.35f;
    float dynamics = 0.6f;               // how far apart a soft and a hard key are
    float bright = 0.5f, air = 0.5f;     // 0.5: as the players have it
    float slur = 0.35f;                  // 0 the finger falls .. 0.35 as players do .. 1 the pitch slides over
    bool  overlap = true;                // notes that overlap are slurred
    bool  strikes = false;               // cinematic hits (Hits.h): everybody is there on the beat
    float breathing = 0.5f;              // 0 nobody ever needs air
    float human = 0.5f, intonation = 0.5f;
    float players = 0.5f;                // 0 one to a row .. 0.5 as the group has it .. 1 twice as many
    float stage = 0.3f;                  // 0 close and dry .. 1 far back in the hall
    float blow = 0.0f, tune = 0.0f;      // dB and semitones that everybody gets (the mod matrix; Master tune)
    float ends = 0.3f;                   // how long a note rings out
    float endsThin = 0.0f;               // 0 all of it .. 1 without its lows, so that a bass leaves room for the next note
    float chamber = 0.0f;                // how much a large instrument rings, and the floor beside it
    FilterSetting filter;                // Cutoff, Type and what belongs to them, as the synth has them
    float beside = 0.0f;                 // 0 the players are alone .. 1 the synth is heard with them (what a filter takes from them: see DrawnWind)
    float start = 0.0f, startTime = 0.25f;                                         // who has the start of a note and who the rest (see HybridParams)
    OrganParams organ;                   // the pipe organ's own
};

/** A join of two notes as this instrument makes it. */
inline WindStroke windJoin (int instrument, bool slurred, float step, float slur = 0.35f) noexcept
{
    const auto& w = windInstruments()[instrument]; WindStroke s; if (! slurred) return s;
    const float far = std::abs (step), slow = slur <= 0.35f ? slur / 0.35f : 1.0f + 14.0f * (slur - 0.35f) * (slur - 0.35f) / 0.4225f;
    s.join = WindStroke::slurred;
    if (w.family == WindFamily::brass)
    {
        const int keys = (int) std::lround (far); const bool lips = (keys >= 3 && keys <= 5) || keys == 7 || keys >= 12;      // (the next note of the same tube; else a valve)
        s.moveTime = lips ? 0.018f : 0.008f; s.dip = 7.0f; s.dipTime = 0.014f; s.offMean = -6.0f; s.offSpread = instrument == idTuba ? 40.0f : 18.0f;
        if (w.slide) { s.moveTime = lips && far > 5.0f ? 0.020f : 0.030f + 0.004f * std::min (far, 6.0f); s.dip = 7.5f; s.dipTime = 0.010f; }       // (the tongue hides most of the way)
    }
    else { s.moveTime = 0.004f; s.dip = far > 2.0f ? 8.5f : w.family == WindFamily::flutes ? 4.5f : 6.5f; s.dipTime = 0.014f; s.offSpread = 5.0f; }
    s.moveTime *= slow; if (slow > 2.0f) { s.dip *= 0.5f; s.slides = true; }
    return s;
}

class WindBand
{
public:
    static constexpr int kLines = 20, kDesks = 6, kKeys = 6, kPlaces = 7;

    void prepare (double sampleRate) noexcept
    {
        sr = (float) sampleRate; block = sampleRate < 50000.0 ? 32 : 64; dt = (float) block / sr;
        if (lines == nullptr) lines = std::make_unique<std::array<Line, kLines>>();
        uint32_t seed = 11u;
        for (auto& l : *lines) for (auto& d : l.desks) { d.part.prepare (sampleRate, block, seed * 7919u + 17u); ++seed; }
        rng.setSeed (0x7A5Cu);
        size_t ring = 1; while (ring < (size_t) (0.16f * sr) + 64) ring *= 2;
        for (auto& p : places) p.prepare (ring);
        chamber.prepare (sampleRate); organ.prepare (sampleRate); (void) MachineTables::get (0);
        mask = ring - 1; duller = 1.0f - std::exp (-6.2831853f * 4200.0f / sr); wetNow = -1.0f; stoodFor = -1;
        reset();
    }
    void reset() noexcept
    {
        chamber.reset(); ringing = 0.0f;
        for (auto& l : *lines) { l.active = l.held = false; l.count = 0; for (auto& d : l.desks) { d.part.rest(); d.live = false; d.wait = -1.0f; } }
        for (auto& p : places) p.clear();
        have = 0; clock = 0.0; for (auto& c : colors) c = {};
        for (auto& l : *lines) l.age = 0;
        organ.reset();
        tail = 0;
    }
    void setParameters (const WindParams& p) noexcept
    {
        want = p; OrganParams o = p.organ; o.bright = p.bright; o.stage = p.stage; o.tune = p.tune; o.blow = p.blow; o.filter = p.filter; o.strikes = p.strikes;
        if (breathUsed) o.swell *= breath;                                                  // (the foot on the swell pedal)
        o.tremulant = std::min (1.0f, o.tremulant + wheel); organ.setParameters (o);
    }
    void setBreath (float v) noexcept { breath = clampf (v, 0.0f, 1.0f); breathUsed = true; }
    void setModWheel (float v) noexcept { wheel = clampf (v, 0.0f, 1.0f); }

    //==============================================================================
    /** later: seconds until they come in. A key that is up before that calls them off. few: one player to a row, as loud as all of them. */
    void noteOn (NoteKey key, int note, float velocity, const NoteExpression& e, float later = 0.0f, bool few = false) noexcept
    {
        if (want.choice == kWindOrgan) { organ.noteOn (key, note, e); return; }
        const int color = clampi (e.colour, 0, 15); auto& c = colors[(size_t) color];
        const int lane = clampi (want.lanes[(size_t) color], 0, (int) WindLane::count - 1);
        if (Line* again = find (key)) { again->drop (key); if (again->count == 0) letGo (*again); }          // (the same key again: its old note ends)
        // Who takes it: the line that is held, one of this color that is free again, or anybody.
        Line* line = nullptr; int held = 0; Line* only = nullptr;
        for (auto& l : *lines) if (l.active && l.held && l.color == color) { ++held; only = &l; }
        const bool goesOn = want.overlap && held == 1 && clock - only->began > kTogether && sameChoice (*only);
        if (goesOn) line = only;
        if (line == nullptr)
        {
            float best = 1.0e9f;
            for (auto& l : *lines) if (l.active && ! l.held && l.color == color && sameChoice (l)) { const float far = std::abs ((float) (l.note - note)) + (clock - l.began < kTogether ? 100.0f : 0.0f); if (far < best) { best = far; line = &l; } }
        }
        if (line == nullptr) line = freeLine (few);
        if (line == nullptr) return;                                                        // (no chair left in this blow, and nobody of the first key gets up for it)
        const bool fresh = ! goesOn;
        if (! line->active) { line->filter.rest(); line->octaves = line->envelope = line->envelopeNow = 0.0f; }
        if (fresh) { line->count = 0; }
        else if (line->count == kKeys) { std::copy (line->keys + 1, line->keys + kKeys, line->keys); --line->count; }
        line->keys[line->count++] = { key, note, velocity }; line->last = key; if (fresh) line->modBend = line->modDb = line->modBright = 0.0f;
        const bool slurs = goesOn && lane != (int) WindLane::tongued && lane != (int) WindLane::staccato && lane != (int) WindLane::accented && lane != (int) WindLane::doubleTongue && lane != (int) WindLane::soft;
        line->few = few; line->expression = e; line->color = color; line->held = true; line->active = true; line->age = ++ages; line->velocity = velocity; line->lasts = e.lasts;
        play (*line, note, velocity, lane, slurs, c, e.lasts);
        line->comesLater = later > kComesIn;
        if (line->comesLater) for (int i = 0; i < line->players; ++i) { auto& d = line->desks[(size_t) i]; d.part.rest(); d.wait = later + std::max (0.0f, d.wait); }
        line->began = clock; c.last = clock; c.any = true;
    }

    void noteOff (NoteKey key) noexcept
    {
        organ.noteOff (key); Line* l = find (key); if (l == nullptr) return;
        const bool top = l->count > 0 && l->keys[l->count - 1].key == key; l->drop (key);
        if (l->count > 0)
        {
            if (! top) return;
            const auto& back = l->keys[l->count - 1];                                       // an older key is still down: back to it
            play (*l, back.note, back.velocity, (int) WindLane::slurred, true, colors[(size_t) l->color], 0.0f); l->began = clock; return;
        }
        letGo (*l);
    }
    void allNotesOff() noexcept { organ.allNotesOff(); for (auto& l : *lines) if (l.active && l.held) { l.count = 0; letGo (l); } }

    template <typename Fn> void forKey (NoteKey key, Fn&& fn) noexcept { organ.forKey (key, fn); if (Line* l = find (key)) if (l->keys[l->count - 1].key == key) fn (l->expression); }

    /** What the mod matrix does to a note: semitones, its loudness (-1 .. 1) and octaves of cutoff, which are brightness here. */
    void modulate (NoteKey key, float semis, float volume, float octaves) noexcept
    {
        if (Line* l = find (key)) { l->modBend = semis; l->modDb = std::abs (volume) < 1.0e-6f ? 0.0f : 20.0f * std::log10 (clampf (1.0f + volume, 0.001f, 2.0f)); l->modBright = 4.0f * octaves; }
    }
    /** What the synth voice of a key tells the filter of whoever blows it: octaves of cutoff, and where the filter envelope is. */
    void filterWith (NoteKey key, float octaves, float envelope) noexcept
    {
        organ.filterWith (key, octaves, envelope);
        for (auto& l : *lines) if (l.active && (l.held && l.count > 0 ? l.keys[l.count - 1].key : l.last) == key) { l.octaves = octaves; l.envelope = envelope; }
    }
    /** The players of this key still sound, held or not. */
    bool isKeyAlive (NoteKey key) const noexcept { if (organ.isKeyAlive (key)) return true; for (const auto& l : *lines) if (l.active && l.last == key) return true; return false; }

    bool isActive() const noexcept { return tail > 0 || anyone() || organ.isActive(); }
    const PipeOrgan& getOrgan() const noexcept { return organ; }
    int  countPlayers() const noexcept { int n = 0; for (const auto& l : *lines) if (l.active) for (const auto& d : l.desks) if (d.live) ++n; return n; }
    /** What the synth voice of the same key can breathe with: loudness in dB against a middle one, and how far the pitch is from the key by the player's own doing. */
    KeyBreath breathFor (NoteKey key) const noexcept
    {
        KeyBreath b;
        for (const auto& l : *lines) if (l.active && l.held) for (int i = 0; i < l.count; ++i) if (l.keys[i].key == key) { b.found = true; b.db = l.loudest; b.semis = l.sways; return b; }
        if (organ.isKeyAlive (key)) { b.found = true; b.db = organ.getLoudness(); b.semis = organ.getSway(); }
        return b;
    }

    /** Adds n samples. */
    void render (float* outL, float* outR, int n) noexcept
    {
        if (organ.isActive()) organ.render (outL, outR, n);
        int done = 0;
        while (done < n)
        {
            if (have == 0) { make(); have = block; }
            const int m = std::min (n - done, have), from = block - have;
            for (int i = 0; i < m; ++i) { outL[done + i] += left[from + i]; outR[done + i] += right[from + i]; }
            done += m; have -= m;
        }
    }

private:
    static constexpr double kTogether = 0.035;
    struct Key { NoteKey key; int note; float velocity; };
    static constexpr float kComesIn = 0.1f;      // seconds: who waits longer than this is not late, but has not come in yet
    struct Desk { WindPart part; bool live = false, front = false; int instrument = 0, place = 0; float db = 0.0f, cents = 0.0f, wait = -1.0f, air = 9.0f, out = 0.0f, thin = 0.0f; float key = 60.0f, level = 0.0f; WindStroke stroke; };
    struct Line
    {
        std::array<Desk, kDesks> desks; Key keys[kKeys] {}; int count = 0; bool active = false, held = false, comesLater = false, few = false; int color = 0, choice = -1, note = 60, row = 0, players = 0; uint64_t age = 0; double began = -10.0;
        float velocity = 0.7f, lasts = 0.0f, loudest = -100.0f, sways = 0.0f; double tongued = -10.0; OvertoneFilter filter; float octaves = 0.0f, envelope = 0.0f, envelopeNow = 0.0f; float volume = 0.0f, bend = 0.0f, pressure = 0.0f, tuned = 0.0f, modBend = 0.0f, modDb = 0.0f, modBright = 0.0f, swell = 0.0f, vibrato = 1.0f; NoteKey last = kInvalidNoteKey; NoteExpression expression;
        void drop (NoteKey k) noexcept { for (int i = 0; i < count; ++i) if (keys[i].key == k) { std::copy (keys + i + 1, keys + count, keys + i); --count; return; } }
    };
    struct Color { double last = -10.0; bool any = false; int syllable = 0, row = -1; };

    static int clampi (int v, int lo, int hi) noexcept { return v < lo ? lo : v > hi ? hi : v; }
    bool sameChoice (const Line& l) const noexcept { return l.choice == want.choice; }
    bool anyone() const noexcept { for (const auto& l : *lines) if (l.active) return true; return false; }
    Line* find (NoteKey key) noexcept { for (auto& l : *lines) if (l.active && l.held) for (int i = 0; i < l.count; ++i) if (l.keys[i].key == key) return &l; return nullptr; }
    /** few: only from who does not strike in the same blow. */
    Line* freeLine (bool few) noexcept
    {
        Line* best = nullptr; const auto may = [&] (const Line& l) { return ! few || clock - l.began > 0.1; };
        for (auto& l : *lines) if (! l.active) return &l;
        for (auto& l : *lines) if (! l.held && may (l) && (best == nullptr || l.age < best->age)) best = &l;
        if (best == nullptr) for (auto& l : *lines) if (may (l) && (best == nullptr || l.age < best->age)) best = &l;
        if (best == nullptr) return nullptr;
        for (auto& d : best->desks) d.part.end (true);
        return best;
    }

    /** Which rows of a group play this note. */
    void seat (Line& l, int note) noexcept
    {
        int n = 0, chairs = 0; l.choice = want.choice;
        const auto add = [&] (int instrument, int players, float db, float x, bool front = false)
        {
            if (l.few)                                                                       // (one of them, as loud as all who would have found a chair)
            {
                const int there = std::min (players, kDesks - chairs); if (there <= 0) return;
                chairs += there; db += 10.0f * std::log10 ((float) there) - 8.0f * std::log10 ((float) players); players = 1;
            }
            for (int p = 0; p < players && n < kDesks; ++p, ++n)
            {
                auto& d = l.desks[(size_t) n]; const float spread = 3.3f * l.expression.pan + (players > 1 ? 1.1f * ((float) p / (float) (players - 1) - 0.5f) : 0.0f);
                d.instrument = instrument; d.front = front; d.db = db - 8.0f * std::log10 ((float) players);
                d.place = clampi ((int) std::lround ((x + spread) * (1.0f / 1.1f)) + kPlaces / 2, 0, kPlaces - 1);
            }
        };
        const float size = want.players <= 0.5f ? 2.0f * want.players : 1.0f + 2.0f * (want.players - 0.5f);
        const auto count = [&] (int players) { return std::max (1, (int) std::lround (1.0f + (float) (players - 1) * size + (want.players > 0.5f && players == 1 ? size - 1.0f : 0.0f))); };
        if (want.choice != kWindHigh && (want.choice < kWindFirstGroup || want.choice >= kWindFirstGroup + kWindGroups))
        {
            const int players = want.players <= 0.5f ? 1 : clampi (1 + (int) std::lround (10.0f * (want.players - 0.5f)), 1, kDesks);
            add (clampi (want.choice, 0, kWindInstruments - 1), players, 0.0f, 0.0f);
        }
        else
        {
            const auto& g = windGroupAt (want.choice);
            if (g.oneEach)
            {
                int best = 0; float least = 1.0e9f;
                for (int r = 0; r < g.rows; ++r)
                {
                    float far = std::abs ((float) note - 0.5f * (float) (std::max (g.row[r].low, windInstruments()[g.row[r].instrument].low) + std::min (g.row[r].high, windInstruments()[g.row[r].instrument].high)));
                    if (note < g.row[r].low || note > g.row[r].high) far += 60.0f;
                    for (const auto& o : *lines) if (&o != &l && o.active && o.held && o.choice == want.choice && o.row == r) far += 24.0f;
                    if (colors[(size_t) l.color].row == r) far -= 9.0f;                      // (whoever had this voice goes on with it)
                    if (far < least) { least = far; best = r; }
                }
                l.row = colors[(size_t) l.color].row = best; add (g.row[best].instrument, 1, g.row[best].db, g.row[best].x);
            }
            else
                for (int r = 0; r < g.rows; ++r) if (note >= g.row[r].low && note <= g.row[r].high) add (g.row[r].instrument, count (g.row[r].players), g.row[r].db, g.row[r].x, g.row[r].front);
        }
        l.players = n;
    }

    float levelOf (float velocity) const noexcept { return 40.0f * want.dynamics * (velocity - 0.63f); }

    void play (Line& l, int note, float velocity, int lane, bool slurs, Color& c, float lasts) noexcept
    {
        const float human = 2.0f * want.human, step = (float) (note - l.note); const float since = (float) (clock - c.last);
        if (! slurs)
        {
            const int before = l.players; seat (l, note);
            for (int i = l.players; i < before; ++i) l.desks[(size_t) i].part.end (true);
        }
        l.note = note; if (! slurs) { l.tongued = clock; l.volume = volumeDb (l.expression); l.swell = l.expression.swell; l.vibrato = l.expression.vibrato; l.bend = l.expression.pitchBendSemis; l.pressure = l.expression.pressure; }
        l.tuned = tuning (l, note);
        const int first = l.desks[0].instrument; const bool brass = windInstruments()[first].family == WindFamily::brass;
        // How the note is tongued.
        WindStroke s = windJoin (first, slurs, step, want.slur);
        const auto accent = [&] { return clampf ((velocity - 0.8f) * 5.0f, 0.0f, 1.0f); };
        const bool reads = lane == (int) WindLane::automatic || lane >= (int) WindLane::scoop;
        if (! slurs)
        {
            s.hard = velocity < 0.34f ? -0.25f - 0.5f * (0.34f - velocity) / 0.34f : accent();
            if (reads && lasts > 0.0f)
            {
                const bool loud = brass || first == idAltoSax || first == idTenorSax || first == idBariSax || first == idSopranoSax;      // (these speak at once, and a short note of theirs is a whole one)
                if (loud && lasts < 0.35f) { s.shortens = std::max (0.105f, 0.92f * lasts); s.hard = std::max (s.hard, clampf (0.35f + 0.8f * (velocity - 0.6f), 0.0f, 0.9f)); }
                else if (lasts < 0.14f) s.shortens = std::max (0.055f, 0.85f * lasts); else if (lasts < 0.35f) s.shortens = 0.78f * lasts; else if (lasts > 1.2f && since > 0.9f && velocity < 0.6f) s.hard -= 0.25f; }
            const bool twice = (reads || lane == (int) WindLane::doubleTongue) && since < 0.15f && since > 0.03f;
            c.syllable = twice ? c.syllable ^ 1 : 0;
            if (twice) { s.gap = 0.012f; if (c.syllable) { s.louder -= 1.5f; s.hard = std::min (s.hard, 0.0f) - 0.15f; } }
            else if (since < 0.25f) s.gap = 0.016f;
            switch (lane)
            {
                case (int) WindLane::soft:         s.hard = -0.8f; break;
                case (int) WindLane::staccato:     s.hard = 0.3f + 0.5f * accent(); s.shortens = lasts > 0.0f ? clampf (0.6f * lasts, 0.08f, 0.2f) : 0.12f; break;
                case (int) WindLane::accented:     s.hard = 0.7f + 0.3f * accent(); s.louder += 2.0f; break;
                case (int) WindLane::legatoTongue: s.join = WindStroke::legatoTongue; s.hard = -0.2f; s.gap = 0.014f; break;
                default: break;
            }
            if (lasts > 0.5f && want.breathing > 0.0f)                                       // a long line needs air: the note before the breath is a little shorter
            {
                auto& d = l.desks[0]; const float lungs = windInstruments()[d.instrument].lungs;
                if (since > 0.6f) d.air = lungs; else if (d.air < lasts + 0.6f && d.air < 0.6f * lungs) { s.shortens = lasts - 0.12f - 0.12f * want.breathing; d.air = lungs; }
            }
        }
        ornaments (l, s, lane, brass, note, velocity, lasts, since, slurs);
        // A long tube takes its time to fill: the lower and the louder, the later the note is all there. An accent does not wait for it. (The other players were approved without it.)
        if (! slurs && (want.choice < kWindFirstGroup || l.desks[0].front) && (first == idTuba || first == idBassoon))
            s.fills = (0.035f + 0.075f * clampf (((first == idTuba ? 44.0f : 55.0f) - (float) note) * (1.0f / 18.0f), 0.0f, 1.0f)) * (0.6f + 0.5f * velocity) * (lane == (int) WindLane::staccato ? 0.7f : lane == (int) WindLane::accented ? 0.0f : 1.0f);
        s.strikes = want.strikes && ! slurs;
        const float level = levelOf (velocity);
        for (int i = 0; i < l.players; ++i)
        {
            auto& d = l.desks[(size_t) i]; const bool crowd = l.players > 1;
            const float g = rng.nextBipolar() + rng.nextBipolar();
            d.stroke = s; d.key = (float) note; d.level = (d.front ? 40.0f * std::min (1.0f, 1.25f * want.dynamics) * (velocity - 0.63f) + 1.0f : level) + (crowd ? 1.1f * human * g : 0.0f);      // (who stands in front plays out)
            if (i > 0) { const auto keep = d.stroke; if (slurs) { d.stroke = windJoin (d.instrument, true, step, want.slur); d.stroke.trill = keep.trill; d.stroke.shake = keep.shake; d.stroke.fall = keep.fall; d.stroke.steps = keep.steps; } }
            if (! slurs) d.cents = crowd ? 3.0f * human * (rng.nextBipolar() + rng.nextBipolar()) : 0.0f;
            if (! d.live) { d.part.rest(); d.part.turnTo (rng.nextUnipolar()); }
            d.wait = crowd ? human * (slurs ? 0.010f : want.strikes ? 0.005f : 0.016f) * std::abs (rng.nextBipolar() + rng.nextBipolar()) : 0.0f; d.out = 0.0f; d.live = true;
            if (crowd || since > 1.0f) d.air = windInstruments()[d.instrument].lungs * (0.55f + 0.6f * rng.nextUnipolar());
            if (d.wait <= 0.0f) { start (d); }
        }
    }
    void start (Desk& d) noexcept { d.part.become (d.instrument); d.part.begin (d.key, d.level, d.stroke); d.wait = -1.0f; }

    void ornaments (const Line& l, WindStroke& s, int lane, bool brass, int note, float velocity, float lasts, float since, bool slurs) noexcept
    {
        const float much = 0.4f + 1.2f * want.frills; const bool longish = lasts <= 0.0f || lasts > 0.3f;
        const auto give = [&] (WindFrill f)
        {
            switch ((int) f)
            {
                case (int) WindFrill::scoop:   if (! slurs) { s.scoop = 1.6f * much; s.scoopFor = 0.09f + 0.05f * much; s.hard = std::min (s.hard, 0.2f); } break;
                case (int) WindFrill::fall:    s.fall = -6.0f * much; s.fallFor = 0.32f + 0.1f * much; s.steps = ! brass; s.shortens = 0.0f; break;
                case (int) WindFrill::doit:    s.fall = 5.0f * much; s.fallFor = 0.24f + 0.06f * much; s.steps = ! brass; s.shortens = 0.0f; break;
                case (int) WindFrill::shake:   s.shake = brass ? (note >= 72 ? 2.0f : 3.0f) : 2.0f; s.shakeRate = 5.6f + 0.6f * much; break;
                case (int) WindFrill::trill:   s.trill = seen[(size_t) ((note + 2) % 12)] >= seen[(size_t) ((note + 1) % 12)] ? 2.0f : 1.0f; s.trillRate = 7.0f + 1.5f * want.frills; break;
                case (int) WindFrill::flutter: s.flutter = std::min (1.0f, much); break;
                case (int) WindFrill::growl:   s.growl = std::min (1.0f, 0.7f * much); break;
                default: break;
            }
        };
        switch (lane)
        {
            case (int) WindLane::scoop: give (WindFrill::scoop); break; case (int) WindLane::fall: give (WindFrill::fall); break; case (int) WindLane::doit: give (WindFrill::doit); break; case (int) WindLane::shake: give (WindFrill::shake); break;
            case (int) WindLane::trill: give (WindFrill::trill); break; case (int) WindLane::flutter: give (WindFrill::flutter); break; case (int) WindLane::growl: give (WindFrill::growl); break;
            default:
                if (l.expression.straight) break;                                             // (written to be plain)
                if (want.frill == (int) WindFrill::automatic && longish)
                {
                    const float dice = rng.nextUnipolar(), f = want.frills;                  // (by feel: rare, and where a player would)
                    if (velocity > 0.9f && lasts > 0.9f && dice < 0.5f * f) give (brass && dice < 0.3f * f ? WindFrill::shake : WindFrill::growl);
                    else if (velocity > 0.82f && dice < 0.45f * f) give (WindFrill::fall);
                    else if (since > 0.4f && velocity > 0.5f && dice < 0.6f * f) { give (WindFrill::scoop); s.scoop *= 0.6f; }
                }
                else if (want.frill > (int) WindFrill::automatic) give ((WindFrill) want.frill);
        }
        for (auto& v : seen) v *= 0.97f;
        seen[(size_t) (((note % 12) + 12) % 12)] += 1.0f;
    }

    /** Players listen: a third or a sixth is put where the lowest note wants it. */
    float tuning (const Line& me, int note) const noexcept
    {
        int lowest = note, others = 0;
        for (const auto& l : *lines) if (&l != &me && l.active && l.held) { lowest = std::min (lowest, l.note); ++others; }
        if (others == 0) return 0.0f;
        static constexpr float just[12] { 0.0f, 6.0f, 3.9f, 12.0f, -13.7f, -2.0f, -8.0f, 2.0f, 12.0f, -13.0f, 0.0f, -11.7f };
        return want.intonation * just[(note - lowest) % 12];
    }
    static float volumeDb (const NoteExpression& e) noexcept { const float v = e.volume * e.part; return v < 0.001f ? -60.0f : 20.0f * std::log10 (v); }

    void letGo (Line& l) noexcept
    {
        l.held = false;
        const float sounded = (float) (clock - l.began); const bool tap = l.lasts <= 0.0f && sounded < 0.16f;      // (nobody said how long it would be: a tap is a short note)
        for (int i = 0; i < l.players; ++i) { auto& d = l.desks[(size_t) i]; if (l.comesLater && d.wait >= 0.0f) { d.wait = -1.0f; continue; } if (d.wait >= 0.0f) { start (d); } d.part.end (tap); d.out = 0.0f; }
    }

    //==============================================================================
    void make() noexcept
    {
        std::fill (left, left + block, 0.0f); std::fill (right, right + block, 0.0f);
        clock += (double) dt;
        const bool playing = anyone(); if (playing) tail = (int) ((want.chamber > 0.0f ? Chamber::kRings : 0.4f) * sr / (float) block); else if (tail > 0) --tail;
        if (! playing && tail == 0) return;
        const float wetWant = std::sqrt (clampf (want.stage, 0.0f, 1.0f)); if (wetNow < 0.0f) wetNow = wetWant;
        stand();
        const bool ring = want.chamber > 0.0f && ! (want.choice >= kWindFirstGroup && want.choice < kWindFirstGroup + kWindGroups && hasFront (windGroups()[want.choice - kWindFirstGroup]));      // (with somebody in front, the ring is theirs alone)
        float mono[kPlaces][64], front[kPlaces][64]; bool used[kPlaces] {}, fore[kPlaces] {}, anyFore = false; const float dryGain = 1.0f - 0.85f * wetNow;
        const float breathDb = breathUsed ? 34.0f * (breath - 0.75f) : 0.0f, near = 1.0f - std::exp (-dt / 0.012f);
        WindColor open; open.bright = 14.0f * (want.bright - 0.5f); open.air = want.air < 0.5f ? 40.0f * (want.air - 0.5f) : 24.0f * (want.air - 0.5f);
        if (want.other >= 0 && want.other < kWindInstruments && want.morph > 0.0f) { const auto& o = windInstruments()[want.other]; open.other = o.tone; open.otherShift = o.lower; open.morph = clampf (want.morph, 0.0f, 1.0f); }
        else if (want.other >= kMachineFirst && want.other < kMachineFirst + kMachineTones && want.morph > 0.0f) { open.other = &MachineTables::get (want.other - kMachineFirst); open.morph = clampf (want.morph, 0.0f, 1.0f); }
        const float mutedWant = want.mute == (int) WindMute::plunger || want.mute == (int) WindMute::harmon ? 1.0f - 0.85f * want.muteOpen : 1.0f; muted += (mutedWant - muted) * near;
        for (auto& l : *lines)
        {
            if (! l.active) continue;
            l.swell += (l.expression.swell - l.swell) * near; l.vibrato += (l.expression.vibrato - l.vibrato) * near;
            l.volume += (volumeDb (l.expression) - l.volume) * near; l.bend += (l.expression.pitchBendSemis - l.bend) * std::min (1.0f, near * 2.0f); l.pressure += (l.expression.pressure - l.pressure) * near;
            l.envelopeNow += (l.envelope - l.envelopeNow) * std::min (1.0f, near * 2.0f);
            const bool filtered = l.filter.set (want.filter, { l.octaves, l.envelopeNow, l.velocity, (float) l.note + l.bend + l.modBend }, sr, dt);
            bool alive = false; l.loudest = -100.0f; const float share = hybridShare (want.start, (float) (clock - l.tongued), want.startTime, true);
            for (int i = 0; i < kDesks; ++i)
            {
                auto& d = l.desks[(size_t) i]; if (! d.live) continue;
                if (d.wait > kComesIn) { d.wait -= dt; alive = true; continue; }
                if (d.wait >= 0.0f && (d.wait -= dt) < 0.0f) start (d);
                const auto& w = windInstruments()[d.instrument];
                // Air: whoever holds a long note among others leaves it for a moment and comes back softly, one at a time.
                if (l.players > 1 && l.held && want.breathing > 0.0f && i < l.players)
                {
                    if (d.out > 0.0f) { if ((d.out -= dt) <= 0.0f) { WindStroke soft; soft.hard = -1.0f; d.part.begin (d.key, d.level, soft); d.air = w.lungs * (0.7f + 0.6f * rng.nextUnipolar()); } }
                    else if ((d.air -= dt * (0.6f + 0.8f * want.breathing)) <= 0.0f)
                    {
                        bool other = false; for (int k = 0; k < l.players; ++k) other = other || l.desks[(size_t) k].out > 0.0f;
                        if (other) d.air = 0.4f; else { d.part.end(); d.out = 0.32f + 0.25f * rng.nextUnipolar(); }
                    }
                }
                else d.air -= dt;
                WindAsked ask; ask.louder = l.volume + breathDb + 9.0f * l.pressure + want.blow + l.modDb + l.swell; ask.bend = l.bend + l.modBend + want.tune + 0.01f * (d.cents + l.tuned); ask.life = std::min (1.7f, 2.0f * want.human);
                const float sing = 2.0f * want.vibrato * l.vibrato * (l.players > 1 ? 0.6f : 1.0f), more = 1.6f * wheel + l.pressure;
                ask.vibCents = w.vibrato.cents * sing * (0.75f + 0.5f * l.velocity) + more * std::max (6.0f, w.vibrato.cents); ask.vibDb = w.vibrato.db * sing + more * w.vibrato.db; ask.vibRate = w.vibrato.rate; ask.vibFrom = want.vibDelay; ask.vibGrow = 0.75f;
                ask.ends = 0.5f + 2.0f * want.ends + (want.ends > 0.5f ? 24.0f * (want.ends - 0.5f) * (want.ends - 0.5f) : 0.0f);
                WindColor color = open; color.filter = filtered ? &l.filter : nullptr; color.beside = want.beside; color.mute = windMuteCurve (want.mute, (int) w.family); color.muted = muted; const float gives = muted * windMuteGives (want.mute, (int) w.family);
                if (d.front) color.bright += 1.5f;
                if (! used[d.place]) { used[d.place] = true; std::fill (mono[d.place], mono[d.place] + block, 0.0f); }
                if (d.front && ! fore[d.place]) { fore[d.place] = anyFore = true; std::fill (front[d.place], front[d.place] + block, 0.0f); }
                const float gain = kGain * share * dbToGain (d.db + gives);
                if (color.mute != nullptr && want.mute == (int) WindMute::stopped) color.bright += 8.0f * muted;
                color.bright += 14.0f * (l.expression.timbre - 0.5f) + l.modBright;
                // (The trombone and the large sections were approved as they are, 28 Dec 2026: they stay so, until they are given a ring.)
                color.whole = (d.instrument != idTrombone || ring) && ! windInstruments()[d.instrument].asRecorded && (d.front || ring || want.choice < kWindFirstGroup || want.choice == kWindHigh || want.choice == kWindFirstGroup + kPopHorns || want.choice == kWindFirstGroup + kSaxQuartet || want.choice == kWindFirstGroup + kStreetHorns);
                color.rugged = (d.front || want.choice < kWindFirstGroup) && (d.instrument == idTuba || d.instrument == idBassoon || d.instrument == idAltoSax || d.instrument == idTenorSax || d.instrument == idBariSax || d.instrument == idSopranoSax || d.instrument == idFlugelhorn || d.instrument == idBaritone || d.instrument == idBassTrombone);
                d.thin = l.held ? 0.0f : d.thin + (want.endsThin - d.thin) * std::min (1.0f, dt / 0.03f); color.thin = 20.0f * d.thin;
                d.part.render (d.front ? front[d.place] : mono[d.place], gain, ask, color); l.loudest = std::max (l.loudest, d.part.getLevel());
                if (i == 0) l.sways = d.part.getPitch() - ask.bend - (float) l.note;
                if (d.part.isSilent() && d.out <= 0.0f && d.wait < 0.0f) d.live = false; else alive = true;
            }
            if (! alive && ! l.held) l.active = false;
        }
        // Where they sit: straight from there, and by way of the hall.
        const float wetStep = (wetWant - wetNow) * near;
        float leads[64]; if (anyFore) std::fill (leads, leads + block, 0.0f);
        for (int p = 0; p < kPlaces; ++p)
        {
            if (! used[p]) { std::fill (mono[p], mono[p] + block, 0.0f); if (! playing && wetNow <= 0.0f) continue; }
            if (fore[p])                                                                      // who stands in front is heard from there first, and only then by way of the hall
            {
                constexpr float kLess = 0.45f; const float w = kLess * wetNow, nearer = (1.0f - 0.85f * w) - dryGain * kLess; float fl, fr; equalPowerPan (0.24f * (float) (p - kPlaces / 2), fl, fr);
                for (int i = 0; i < block; ++i) { leads[i] += front[p][i]; left[i] += nearer * fl * front[p][i]; right[i] += nearer * fr * front[p][i]; mono[p][i] += kLess * front[p][i]; }
            }
            float gl, gr; equalPowerPan (0.24f * (float) (p - kPlaces / 2), gl, gr);
            if (used[p]) for (int i = 0; i < block; ++i) { left[i] += dryGain * gl * mono[p][i]; right[i] += dryGain * gr * mono[p][i]; }
            if (wetNow > 0.001f)
                for (int i = 0; i < block; i += kControlBlock)
                {
                    float wl[kControlBlock] {}, wr[kControlBlock] {}; places[(size_t) p].process (mono[p] + i, duller, mask, at + (size_t) i, wl, wr, kControlBlock);
                    for (int k = 0; k < kControlBlock; ++k) { left[i + k] += wetNow * wl[k]; right[i + k] += wetNow * wr[k]; }
                }
        }
        if (want.chamber > 0.0f || ringing > 0.0f)
        {
            ringing += (want.chamber - ringing) * near; if (ringing < 1.0e-4f && want.chamber <= 0.0f) { ringing = 0.0f; chamber.reset(); }
            float all[64]; std::fill (all, all + block, 0.0f); if (anyFore) std::copy (leads, leads + block, all); else if (ring || want.chamber <= 0.0f) for (int p = 0; p < kPlaces; ++p) if (used[p]) for (int i = 0; i < block; ++i) all[i] += mono[p][i];
            chamber.process (all, 0.55f * ringing, left, right, block);
        }
        wetNow += wetStep; at += (size_t) block;
    }

    /** The seats in the hall, moved when Stage is. */
    void stand() noexcept
    {
        const int depth = (int) std::lround (20.0f * want.stage); if (depth == stoodFor) return;
        stoodFor = depth; const StagePlace::Hall hall { -11.0f, 11.0f, 14.0f, 9.0f, { 1.0f, 0.62f, 0.62f, 0.55f, 0.5f, 0.36f, 0.36f, 0.3f } };
        float heard[2] {}; const float y = 2.2f + 7.0f * want.stage;
        for (int p = 0; p < kPlaces; ++p) places[(size_t) p].stand (1.1f * (float) (p - kPlaces / 2) * (0.6f + 0.6f * want.stage), y, 0.6f, hall, sr, 1.0f, heard);
        const float even = 0.5f * (heard[0] + heard[1]);
        for (auto& p : places) for (int side = 0; side < 2; ++side) p.louder (side, std::sqrt (even / heard[side]) * 0.7071f);
    }

    static constexpr float kGain = 1.0f;
    std::unique_ptr<std::array<Line, kLines>> lines; std::array<Color, 16> colors; std::array<float, 12> seen {}; std::array<StagePlace, kPlaces> places;
    Chamber chamber; float ringing = 0.0f;
    PipeOrgan organ; WindParams want; Random rng; float sr = 48000.0f, dt = 0.001f, duller = 0.3f, wetNow = -1.0f, breath = 0.75f, wheel = 0.0f, muted = 1.0f; bool breathUsed = false;
    int block = 32, have = 0, tail = 0, stoodFor = -1; size_t mask = 0, at = 0; uint64_t ages = 0; double clock = 0.0;
    float left[64] {}, right[64] {};
};

} // namespace vaskikas::dsp
