/*
  ==============================================================================
    Vaskikas - InstrumentPanel.h

    The left part of the Synth page: what the synth side is made of. (The
    panels of the acoustic players get their place here too.)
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

private:
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (InstrumentPanel)
};

} // namespace vaskikas
