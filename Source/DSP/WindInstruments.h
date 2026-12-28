/*
  ==============================================================================
    Vaskikas - WindInstruments.h

    The instruments: for each its tone, its life and the habits of its players;
    the mutes; and WindPart, one player with their instrument.
  ==============================================================================
*/
#pragma once

#include <cstring>
#include "WindDrawn.h"
#include "WindFits.h"

namespace vaskikas::dsp
{

enum class WindFamily : int { brass = 0, reeds, flutes };

/** How players of this instrument swing a held note when they are asked to sing: about as wide as the recorded ones who
    did (docs/WIND_NOTES.md). A knob at its middle gives this much; nothing for a horn or a clarinet, as orchestras have it. */
struct WindVibrato { float cents, db, rate; };

struct WindInstrument
{
    const char* id; const char* name; const windtone::Tone* tone; WindLife life; WindHabits habits;
    WindFamily family; int low, high;                // the keys it has (it plays on outside of them)
    WindVibrato vibrato;
    float lungs;                                     // seconds that a breath lasts at a middle loudness
    bool  slide = false;                             // no valves: from note to note the pitch is on its way
    float lower = 0.0f;                              // its table is that of a relative who sounds so many keys higher (or lower)
    float calm = 0.0f;                               // dB of breath that were on the recordings and are too much from a chair (28 Dec 2026)
    bool  asRecorded = false;                        // the owner approved it with the breath as it was measured
};

inline WindInstrument* windInstruments() noexcept
{
    using namespace windtone; using namespace windfit; using enum WindFamily;
    // What loud players have over the table, dB from 100 Hz on, half an octave from one figure to the next: from the loudest notes of the University of Iowa's players
    // against ours (28 Dec 2026). Flugelhorn, baritone, tenor and baritone saxophone after their relatives.
    //                                       100  141  200  283  400  566  800 1131 1600 2263 3200 4525 6400 9051 12800
    static constexpr float tubaBlare[]     { -8,  -8,  -6,  -5,  -2,   3,   9,  15,  21,  26,  22,  21,  20,  18,  16 };
    static constexpr float hornBlare[]     { 10,   6,   0,   2,   0,   0,   0,   1,   6,  12,  17,  17,  18,  10,   0 };
    static constexpr float trumpetBlare[]  {-20, -18, -15, -14,  -9,  -6,  -2,   0,   4,   3,   6,   8,   7,   5,   2 };
    static constexpr float fluglerBlare[]  {-10,  -9,  -8,  -7,  -5,  -3,   0,   1,   4,   5,   7,   8,   7,   5,   2 };
    static constexpr float lowBoneBlare[]  {  2,   0,   2,   2,   0,   0,   0,   0,   0,   0,   4,   9,  17,  17,  15 };
    static constexpr float altoBlare[]     {  0,   0,   0,  -2,   2,   2,   1,   1,   2,   2,   8,   6,  11,  10,  10 };
    static constexpr float lowSaxBlare[]   {  0,   0,   0,   0,   2,   1,   1,   3,   6,   7,   9,  11,  11,  10,   8 };
    static WindInstrument all[]
    {
        { "trumpet",      "Trumpet",       &windtone::trumpet,      trumpetLife,      trumpetHabits,      brass,  52, 86, { 6.0f, 0.3f, 5.1f }, 12.0f, false, 0.0f, 4.0f },
        { "horn",         "French Horn",   &windtone::horn,         hornLife,         hornHabits,         brass,  34, 77, { 0.0f, 0.0f, 5.0f }, 10.0f, false, 0.0f, 2.0f },
        { "trombone",     "Trombone",      &windtone::trombone,     tromboneLife,     tromboneHabits,     brass,  40, 74, { 5.0f, 0.4f, 4.9f },  9.0f, true, 0.0f, 8.0f },
        { "tuba",         "Tuba",          &windtone::tuba,         tubaLife,         tubaHabits,         brass,  26, 65, { 3.0f, 0.3f, 4.6f },  6.0f, false, 0.0f, 14.0f },
        { "flute",        "Flute",         &windtone::flute,        fluteLife,        fluteHabits,        flutes, 59, 96, { 13.0f, 1.9f, 5.0f }, 8.0f, false, 0.0f, 6.0f },
        { "oboe",         "Oboe",          &windtone::oboe,         oboeLife,         oboeHabits,         reeds,  58, 91, { 7.0f, 1.3f, 5.3f }, 16.0f, false, 0.0f, 0.0f, true },
        { "clarinet",     "Clarinet",      &windtone::clarinet,     clarinetLife,     clarinetHabits,     reeds,  50, 94, { 0.0f, 0.0f, 5.0f }, 13.0f, false, 0.0f, 0.0f, true },
        { "bassoon",      "Bassoon",       &windtone::bassoon,      bassoonLife,      bassoonHabits,      reeds,  34, 76, { 8.0f, 1.2f, 5.0f }, 10.0f, false, 0.0f, 0.0f },
        { "altosax",      "Alto Sax",      &windtone::altosax,      altosaxLife,      altosaxHabits,      reeds,  49, 81, { 10.0f, 0.8f, 4.9f }, 10.0f, false, 0.0f, 5.0f },
        { "barisax",      "Baritone Sax",  &windtone::barisax,      barisaxLife,      barisaxHabits,      reeds,  36, 69, { 8.0f, 0.7f, 4.6f }, 7.0f, false, 0.0f, 14.0f },
        { "flugelhorn",   "Flugelhorn",    &windtone::flugelhorn,   flugelhornLife,   flugelhornHabits,   brass,  52, 82, { 6.0f, 0.4f, 4.9f }, 11.0f, false, 0.0f, 5.0f },
        { "baritone",     "Baritone Horn", &windtone::baritone,     baritoneLife,     baritoneHabits,     brass,  40, 70, { 6.0f, 0.4f, 4.9f },  9.0f, false, 0.0f, 2.0f },
        { "englishhorn",  "English Horn",  &windtone::englishhorn,  englishhornLife,  englishhornHabits,  reeds,  52, 81, { 7.0f, 1.3f, 5.1f }, 14.0f, false, 0.0f, 0.0f },
        { "bassclarinet", "Bass Clarinet", &windtone::bassclarinet, bassclarinetLife, bassclarinetHabits, reeds,  34, 77, { 0.0f, 0.0f, 4.8f },  9.0f, false, 0.0f, 14.0f },
        // Only single notes of these were at hand: they are played as their nearest relatives are.
        { "basstrombone", "Bass Trombone", &windtone::basstrombone, tromboneLife,     tromboneHabits,     brass,  34, 67, { 4.0f, 0.3f, 4.7f },  7.0f, true, 0.0f, 8.0f },
        { "sopranosax",   "Soprano Sax",   &windtone::sopranosax,   altosaxLife,      altosaxHabits,      reeds,  56, 87, { 8.0f, 0.7f, 5.2f }, 12.0f, false, 0.0f, 5.0f },
        { "altoflute",    "Alto Flute",    &windtone::altoflute,    fluteLife,        fluteHabits,        flutes, 55, 91, { 14.0f, 1.7f, 4.8f }, 7.0f, false, 0.0f, 8.0f },
        // And nothing at all of these: a relative, built smaller or larger.
        { "piccolo",      "Piccolo",       &windtone::flute,        fluteLife,        fluteHabits,        flutes, 74, 108, { 9.0f, 1.4f, 5.4f }, 9.0f, false, 12.0f, 6.0f },
        { "tenorsax",     "Tenor Sax",     &windtone::altosax,      altosaxLife,      altosaxHabits,      reeds,  44, 76, { 10.0f, 0.8f, 4.8f }, 8.0f, false, -5.0f, 6.0f },
    };
    [[maybe_unused]] static const bool loud = []
    {
        for (auto& w : all)
        {
            const auto is = [&w] (const char* id) { return std::strcmp (w.id, id) == 0; };
            w.life.blare = is ("tuba") ? tubaBlare : is ("horn") ? hornBlare : is ("trumpet") ? trumpetBlare : is ("flugelhorn") ? fluglerBlare : is ("basstrombone") || is ("baritone") ? lowBoneBlare
                         : is ("altosax") || is ("sopranosax") ? altoBlare : is ("tenorsax") || is ("barisax") ? lowSaxBlare : nullptr;
        }
        return true;
    }();
    return all;
}
/** The places in this list are stored in sounds: new ones only ever at the end. */
enum WindId : int { idTrumpet = 0, idHorn, idTrombone, idTuba, idFlute, idOboe, idClarinet, idBassoon, idAltoSax, idBariSax, idFlugelhorn, idBaritone, idEnglishHorn, idBassClarinet,
                    idBassTrombone, idSopranoSax, idAltoFlute, idPiccolo, idTenorSax, kWindInstruments };
inline int windInstrument (const char* id) noexcept
{
    for (int i = 0; i < kWindInstruments; ++i) if (! std::strcmp (windInstruments()[i].id, id)) return i;
    return -1;
}

/** What is put into the bell. Written after published measurements of what mutes let through, not measured here. */
enum class WindMute : int { open = 0, straight, cup, harmon, plunger, bucket, stopped, count };
inline constexpr const char* kWindMuteNames[] { "Open", "Straight", "Cup", "Harmon", "Plunger", "Bucket", "Stopped" };
/** dB from 100 Hz on, half an octave from one figure to the next. open01: how far a plunger or a hand is away. */
inline const float* windMuteCurve (int mute, int family) noexcept
{
    static constexpr float curves[(int) WindMute::count][WindColor::kMutePoints] {
        //100   141   200   283   400   566   800  1131  1600  2263  3200  4525  6400  9051 12800
        {   0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0 },
        { -16,  -16,  -16,  -16,  -15,  -14,  -12,   -8,   -3,    1,    3,    2,    0,   -2,   -4 },
        { -13,  -12,  -11,   -9,   -7,   -5,   -4,   -5,   -8,  -14,  -18,  -20,  -22,  -24,  -26 },
        { -30,  -30,  -29,  -28,  -27,  -25,  -21,  -14,   -7,   -5,  -10,   -8,   -6,   -8,  -12 },
        { -10,   -9,   -7,   -4,   -1,    0,   -3,  -10,  -16,  -20,  -21,  -23,  -26,  -28,  -30 },
        {  -4,   -4,   -3,   -3,   -3,   -4,   -5,   -7,  -10,  -14,  -18,  -22,  -26,  -29,  -32 },
        { -18,  -18,  -17,  -16,  -15,  -13,  -11,   -8,   -5,   -2,    2,    4,    2,   -1,   -4 } };
    return family == (int) WindFamily::brass && mute > 0 && mute < (int) WindMute::count ? curves[mute] : nullptr;
}

/** A mute takes a good deal of the loudness; most of it is given back, so that a muted preset is not a whisper. dB; and how much brighter the tenth overtone gets when the hand stops the horn. */
inline float windMuteGives (int mute, int family) noexcept
{
    static constexpr float gives[(int) WindMute::count] { 0.0f, 6.0f, 7.0f, 13.0f, 3.0f, 2.0f, 5.0f };
    return family == (int) WindFamily::brass && mute > 0 && mute < (int) WindMute::count ? gives[mute] : 0.0f;
}

/** One player with an instrument. */
class WindPart
{
public:
    void prepare (double sampleRate, int blockSize, uint32_t seed) noexcept
    {
        player.prepare (sampleRate, blockSize, seed); drawn.prepare (sampleRate, blockSize, seed ^ 0xA5A5u); which = -1;
    }
    void turnTo (float place) noexcept { drawn.turnTo (place); }
    void become (int instrument) noexcept
    {
        if (instrument == which) return;
        const auto& w = windInstruments()[instrument]; WindLife life = w.life;
        if (! w.asRecorded)                          // (the fits gave the breath everything at a start that the overtones could not explain: heard, it was a puff of air at every note)
        {
            life.noiseStart = std::min (5.0f, 0.3f * life.noiseStart); life.noiseTop = std::min (5.0f, 0.3f * life.noiseTop); life.pulse = 0.85f;
            for (float& n : life.noise) n -= w.calm;
        }
        player.habitsOf (w.habits); drawn.become (*w.tone, life, w.lower); which = instrument;
    }
    int  instrument() const noexcept { return which; }
    void begin (float key, float level, const WindStroke& how) noexcept { player.begin (key, level, how); }
    void begin (float key, float level, bool slurred) noexcept { player.begin (key, level, slurred); }
    void end (bool tongueStops = false) noexcept { player.end (tongueStops); }
    void rest() noexcept { player.rest(); }
    bool isSilent() const noexcept { return player.isSilent(); }
    bool isSounding() const noexcept { return player.isSounding(); }
    float getLevel() const noexcept { return player.getLevel(); }
    /** The pitch it plays right now, with everything the player does to it. */
    float getPitch() const noexcept { return pitch; }
    /** For the bench: how long before the beat a note has to be asked for, so that it is heard on it; and how much sooner than written it is let go. */
    float leadTime() const noexcept { return windInstruments()[which].habits.lead; }
    float earlyTime() const noexcept { return windInstruments()[which].habits.early; }
    /** Adds one control block. */
    void render (float* out, float gain, const WindAsked& ask = {}, const WindColor& color = {}) noexcept { const Blow b = player.next (ask); pitch = b.midi; drawn.render (b, out, gain, color); }

private:
    WindPlayer player; DrawnWind drawn; int which = -1; float pitch = 60.0f;
};

} // namespace vaskikas::dsp
