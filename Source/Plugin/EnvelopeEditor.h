/*

    Hits has no envelope: what one key strikes, and how it ends.
  ==============================================================================
    Vaskikas - EnvelopeEditor.h

    The envelopes, drawn, under the main knobs of the SYNTH page. The words at the
    left choose one: Volume, Filter, Tone or Modulation. It is a curve to take hold of:

      - drag a point: attack time, decay time and sustain level, release time
      - drag a line up or down to change the curve of that part
      - double-click a point or a line to set it back, right-click for the host's menu
      - a gold point runs along with the newest note

    The table at the right has the same values, to drag or to type: a time (or the
    level) for every part, and a slider for the curve of the attack, the decay and
    the release.

    Tone shows what the tone of the players does over a note: it edits the envelope
    chosen under "Tone follows" and how far that one moves the tone towards the second instrument.
  ==============================================================================
*/
#pragma once

#include "PluginProcessor.h"
#include "Widgets.h"

namespace vaskikas
{

class EnvelopeEditor : public Page
{
public:
    explicit EnvelopeEditor (VaskikasProcessor&);
    ~EnvelopeEditor() override;
    void tick();                                 // follows the parameters and the newest note

    class Graph;

private:
    enum Tab { volume = 0, filter, tone, modulation, hits };
    void showTab (int tab);
    int  shownEnvelope() const;                  // which of the engine's envelopes the tab edits: 0 volume, 1 filter, 2 modulation, -1 none

    APVTS& state;
    int tab = volume, lastShown = -2;
    std::array<WordButton*, 5> tabs {};
    std::array<Page*, 3> tables {};              // attack, decay, sustain, release and the bends of each envelope
    std::array<Page*, 5> extras {};              // what a tab has besides
    Page* orchestra = nullptr;                   // on the tab Hits: who strikes behind the players
    Graph* graph = nullptr;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (EnvelopeEditor)
};

} // namespace vaskikas
