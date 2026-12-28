/*
  ==============================================================================
    Vaskikas - InstrumentPanel.cpp
  ==============================================================================
*/
#include "InstrumentPanel.h"

namespace vaskikas
{

InstrumentPanel::InstrumentPanel (VaskikasProcessor& p)
{
    using namespace ParamIDs;
    auto& state = p.getState();
    lamp (state, 40, 92, windOn, "Players", "Somebody who blows, for every note. The pad goes from the synth (bottom) to them (top)", Size::title);
    section (40, 88, 400);
    choice (state, 40, 122, 256, windWho, {}, "Who plays: a soloist, or a group whose players share the notes");
    choice (state, 312, 122, 128, windMute, {}, "What is put into the bell of a brass instrument");
    const std::tuple<const char*, const char*, const char*> knobs[] = {
        { windDynamics, "Dynamics",  "How far a soft key is from a hard one. The tone follows the loudness, as it does with players" },
        { windVibrato,  "Vibrato",   "In the middle: as players of this instrument have it, late and growing. Horns and clarinets have none" },
        { windSlur,     "Slur",      "How two joined notes go over into each other: at once, as players do, or gliding" },
        { windBright,   "Bright",    "A darker or a brighter instrument, at the same loudness" },
        { windAir,      "Air",       "How much breath is heard beside the tone" },
        { windHuman,    "Human",     "How restless the players are, and how far apart they begin. At nothing they are a machine" },
        { windTuning,   "Tuning",    "How far players tune their thirds and sixths to the lowest note, as an ensemble does by ear" },
        { windPlayers,  "Players",   "How many share a note: one of each, as the group is written, or more" },
        { windStage,    "Stage",     "How far away they sit: dry and close, or back in the hall" },
        { windEnds,     "Ends",      "How a note ends when its key is let go: cut off, let go, or ringing out" },
        { windFrills,   "Amount",    "How much of the ornament there is, and how often, where they play it by feel" },
        { windMuteOpen, "Open",      "How far a plunger is away from the bell, or a hand from the harmon mute" },
        { toneMorph,    "Morph",     "The tone of the instrument goes over into that of the second one" },
        { windLungs,    "Breathing", "How soon players need air: they end a long phrase a little early, and take turns in a held chord. At nothing the breath is endless" },
        { windVibDelay, "Vib delay", "How long after its start a note begins to vibrate" } };
    for (int i = 0; i < 15; ++i)
        knob (state, 80 + 80 * (i % 5), 202 + 101 * (i / 5), std::get<0> (knobs[i]), std::get<1> (knobs[i]), std::get<2> (knobs[i]));
}

} // namespace vaskikas
