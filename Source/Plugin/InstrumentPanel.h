/*
  ==============================================================================
    Vaskikas - InstrumentPanel.h

    The left part of the Synth page: who plays, and how. Under the instrument
    and its mute lie three leaves:

      Tone     what the players do (for the organ: its stops)
      Colors   how the notes of each color are played (for the organ: its wind)
      Blend    where players and synth become one instrument
  ==============================================================================
*/
#pragma once

#include "PluginProcessor.h"
#include "Widgets.h"

namespace vaskikas
{

class InstrumentPanel : public Page
{
public:
    explicit InstrumentPanel (VaskikasProcessor&);
    /** Follows the instrument that is chosen, and greys what is not heard. */
    void tick();
    void paint (juce::Graphics&) override;

private:
    class ColorPlace;
    enum Leaf { tone, colors, blend, stops, wind, leaves };
    void show (int tab);

    APVTS& state;
    std::array<Page*, leaves> leaf {};
    std::array<WordButton*, 3> tabs {};
    Choice* mute = nullptr;
    Knob* open = nullptr;
    int tab = 0, organ = -1;
    juce::SharedResourcePointer<Rooms> rooms;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (InstrumentPanel)
};

} // namespace vaskikas
