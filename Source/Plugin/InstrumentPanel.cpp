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
    section (40, 88, 400, "Synth");
    knob (state,  80, 156, sawLevel,   "Saws",    "The level of the two saw oscillators");
    knob (state, 160, 156, subLevel,   "Sub",     "The level of the oscillator an octave below");
    knob (state, 240, 156, detune,     "Detune",  "How far the oscillators stand apart in pitch: the width of the sound");
    knob (state,  80, 260, synSection, "Section", "How many oscillators share a note: one, a pair, or four that never quite agree");
    knob (state, 160, 260, synBreath,  "Breath",  "Air in the wave, and a start that is a little flat, bright and rough before it settles");
    knob (state, 240, 260, synVibrato, "Vibrato", "The vibrato of the synth. Each note starts it a moment late, at a speed and depth of its own");
}

} // namespace vaskikas
