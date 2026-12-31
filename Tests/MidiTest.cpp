/*
  ==============================================================================
    Vaskikas - Tests/MidiTest.cpp

    Plays MIDI into the processor as a host of the VST3, the Audio Unit or the
    standalone app does, and checks which note hears what: a bend of one MPE
    note reaches that note alone.
    And what a host can do wrong: a damaged project or sound file, a value or a
    place in the song that is no number.

      VaskikasMidiTest

    Exit code 0 = every check passed.
  ==============================================================================
*/
#include <juce_audio_processors/juce_audio_processors.h>
#include "../Source/Plugin/PluginProcessor.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <limits>
#include <memory>
#include <vector>

using vaskikas::VaskikasProcessor;
namespace dsp = vaskikas::dsp;
namespace ids = vaskikas::ParamIDs;

namespace
{
constexpr double kRate = 48000.0;
constexpr int    kBlock = 256;
int bad = 0;

void check (bool ok, const char* what)
{
    std::printf ("%s  %s\n", ok ? "PASS" : "FAIL", what);
    if (! ok) ++bad;
}

struct Player
{
    std::unique_ptr<juce::AudioProcessor> processor { createPluginFilter() };
    VaskikasProcessor& synth = dynamic_cast<VaskikasProcessor&> (*processor);
    std::vector<float> out;

    Player() { synth.prepareToPlay (kRate, kBlock); }

    void set (const juce::String& id, float value)
    {
        auto* p = synth.getState().getParameter (id);
        if (p == nullptr) { std::printf ("      (no parameter \"%s\")\n", id.toRawUTF8()); ++bad; return; }
        p->setValueNotifyingHost (p->convertTo0to1 (value));
    }

    /** Nothing but the sound of the notes: no effects, nobody who wanders. */
    void plain()
    {
        for (const auto& [id, value] : { std::pair<const char*, float> { ids::detune, 0.0f }, { ids::drift, 0.0f }, { ids::subLevel, 0.0f }, { ids::ensMix, 0.0f }, { ids::granMix, 0.0f },
                                         { ids::windOn, 0.0f }, { ids::ampAttack, 0.005f }, { ids::ampRelease, 0.1f }, { ids::ampSustain, 1.0f } })
            set (id, value);
        for (const char* mix : { "fxDlOn", "fxRvOn" }) if (synth.getState().getParameter (mix) != nullptr) set (mix, 0.0f);
    }

    /** Plays for so long; the messages come with the first sample, in their order. */
    void play (double seconds, std::initializer_list<juce::MidiMessage> messages = {})
    {
        juce::AudioBuffer<float> buffer (2, kBlock);
        juce::MidiBuffer midi;
        for (const auto& m : messages) midi.addEvent (m, 0);
        for (int left = (int) (seconds * kRate); left > 0; left -= kBlock)
        {
            buffer.clear();
            synth.processBlock (buffer, midi);
            midi.clear();
            for (int i = 0; i < kBlock; ++i) out.push_back (0.5f * (buffer.getSample (0, i) + buffer.getSample (1, i)));
        }
    }

    VaskikasProcessor& get() { return synth; }

    /** The level around a pitch over the last so many seconds, in dB. */
    double level (double note, double seconds = 0.35) const
    {
        const size_t n = (size_t) (seconds * kRate), from = out.size() - n;
        double sum = 0.0;
        for (double cents = -40.0; cents <= 40.0; cents += 10.0)
        {
            const double hz = 440.0 * std::exp2 ((note - 69.0 + cents / 100.0) / 12.0);
            double re = 0.0, im = 0.0;
            for (size_t i = 0; i < n; ++i)
            {
                const double w = 0.5 - 0.5 * std::cos (juce::MathConstants<double>::twoPi * (double) i / (double) n), p = juce::MathConstants<double>::twoPi * hz * (double) i / kRate;
                re += out[from + i] * w * std::cos (p);
                im += out[from + i] * w * std::sin (p);
            }
            sum += (re * re + im * im) / ((double) n * (double) n);
        }
        return 10.0 * std::log10 (sum + 1.0e-20);
    }
    double loud (double seconds = 0.35) const
    {
        const size_t n = (size_t) (seconds * kRate);
        double sum = 0.0;
        for (size_t i = out.size() - n; i < out.size(); ++i) sum += (double) out[i] * (double) out[i];
        return 10.0 * std::log10 (sum / (double) n + 1.0e-20);
    }
};

juce::MidiMessage on (int channel, int note)   { return juce::MidiMessage::noteOn (channel, note, 0.8f); }
juce::MidiMessage off (int channel, int note)  { return juce::MidiMessage::noteOff (channel, note); }
juce::MidiMessage bend (int channel, float ofRange) { return juce::MidiMessage::pitchWheel (channel, juce::jlimit (0, 16383, 8192 + (int) std::lround (ofRange * 8191.0f))); }
juce::MidiMessage controller (int channel, int number, int value) { return juce::MidiMessage::controllerEvent (channel, number, value); }
} // namespace

int main()
{
    std::setvbuf (stdout, nullptr, _IONBF, 0);
    juce::ScopedJuceInitialiser_GUI juce;

    // 1) MPE, as it is when the plugin opens: every note has a channel of its own, and a bend reaches that one
    {
        Player p;
        p.plain();
        p.play (0.6, { on (2, 60), on (3, 64) });
        const double c = p.level (60.0), e = p.level (64.0);
        p.play (0.6, { bend (3, 7.0f / 48.0f) });                    // (the range of an MPE note is 48 semitones)
        std::printf ("      C4 %.1f dB and E4 %.1f dB; after a bend of the second one C4 %.1f, E4 %.1f, B4 %.1f dB\n", c, e, p.level (60.0), p.level (64.0), p.level (71.0));
        check (p.level (71.0) > p.level (64.0) + 15.0 && p.level (60.0) > c - 6.0, "MPE: a bend moves its own note and leaves the other one alone");
    }

    // 2) A project or a sound file can be damaged, and a host can send anything. A value that is no number stayed in the
    //    filters and delays of the engine for good: the synth was silent until it was loaded again. No such value gets
    //    as far as a parameter now, and what a host sends past them does not get as far as the engine.
    {
        Player p;
        auto& synth = p.get();
        auto& manager = synth.getPresetManager();
        const float noNumber = std::numeric_limits<float>::quiet_NaN();
        const char* const odd[] = { "nan", "inf", "-inf", "NaN", "-nan", "1e39" };

        const auto allNumbers = [&synth]
        {
            for (auto* param : synth.getParameters())
                if (auto* ranged = dynamic_cast<juce::RangedAudioParameter*> (param))
                    if (! std::isfinite (ranged->getValue()) || ! std::isfinite (synth.getState().getRawParameterValue (ranged->getParameterID())->load()))
                        return false;
            return true;
        };
        const auto chord = [&p, &synth]           // how loud a chord is, with what rang before it out of the way
        {
            synth.requestPanic();
            p.play (0.3);
            p.play (0.9, { on (2, 48), on (3, 60), on (4, 64), on (5, 67) });
            const double loud = p.loud (0.6);
            p.play (0.1, { off (2, 48), off (3, 60), off (4, 64), off (5, 67) });
            return loud;
        };
        const auto give = [&synth] (const juce::MemoryBlock& state) { synth.setStateInformation (state.getData(), (int) state.getSize()); };

        // a sound with players and a reverb: there such values stayed
        int at = -1;
        for (int i = 0; i < manager.getPresets().size(); ++i) if (manager.getPresets().getReference (i).name == "Titan Pad") at = i;
        const bool found = at >= 0 && manager.loadPreset (at);
        p.play (0.3);
        juce::MemoryBlock good, damaged;
        synth.getStateInformation (good);
        const double before = chord();

        // a) a project in which no value is a number
        int inProject = 0;
        if (auto xml = juce::AudioProcessor::getXmlFromBinary (good.getData(), (int) good.getSize()))
        {
            for (auto* child : xml->getChildIterator())
                if (child->hasAttribute ("value")) child->setAttribute ("value", odd[inProject++ % 6]);
            juce::AudioProcessor::copyXmlToBinary (*xml, damaged);
        }
        give (damaged);
        const bool numbersInProject = allNumbers();          // (at once: the engine can read them at any moment)
        const double withIt = chord();
        give (good);
        const double back = chord();
        std::printf ("      a chord is %.1f dB loud, %.1f dB with the damaged project (%d values), %.1f dB with the good one back\n", before, withIt, inProject, back);
        check (found && inProject > 200 && numbersInProject && withIt > -60.0 && std::abs (back - before) < 6.0,
               "a damaged project: no value that is no number gets into a parameter, and with the good one the sound is back");

        // b) a sound file of that kind, and such words typed into a value
        int inFile = 0;
        juce::XmlElement file ("VaskikasPreset");
        for (auto* param : synth.getParameters())
            if (auto* ranged = dynamic_cast<juce::RangedAudioParameter*> (param))
            {
                auto* child = file.createNewChildElement ("Param");
                child->setAttribute ("id", ranged->getParameterID());
                child->setAttribute ("value", odd[inFile++ % 6]);
            }
        const bool taken = manager.loadPresetFromXml (file);
        const bool numbersInFile = allNumbers();
        bool typed = true;
        for (const char* id : { ids::cutoff, ids::ampAttack, ids::detune, ids::velSens, "fxRvMix" })
            for (const char* text : { "nan", "inf", "-inf", "NaN k", "nan ms", "1e39", "-1e39 %" })
                typed = typed && std::isfinite (synth.getState().getParameter (id)->getValueForText (text));
        check (taken && inFile > 200 && numbersInFile && typed, "nor from a damaged sound file, nor from what is typed into a value");

        // c) a host that sends no number for the values that stayed longest, and has lost its place in the song
        //    while the gate and an LFO go by it
        struct Lost : juce::AudioPlayHead
        {
            juce::Optional<PositionInfo> getPosition() const override
            {
                PositionInfo info;
                info.setBpm (std::numeric_limits<double>::quiet_NaN());
                info.setPpqPosition (std::numeric_limits<double>::quiet_NaN());
                info.setIsPlaying (true);
                return info;
            }
        } lost;
        give (good);
        chord();
        const char* const sent[] = { "fxRvMix", ids::windAir, ids::windBright, ids::windVibrato, ids::velSens, ids::vibratoRate, ids::cutoff };
        for (const char* id : sent)
        {
            juce::AudioProcessorParameter* param = synth.getState().getParameter (id);
            param->setValue (noNumber);
            param->sendValueChangedMessageToListeners (noNumber);
        }
        p.set (ids::gateOn, 1.0f); p.set (ids::lfoSync (0), 1.0f); p.set (ids::modSrc (0), 1.0f); p.set (ids::modDst (0), 1.0f); p.set (ids::modAmt (0), 0.5f);
        synth.setPlayHead (&lost);
        const double withThem = chord();
        synth.setPlayHead (nullptr);
        bool mended = true;
        for (const char* id : sent) mended = mended && std::isfinite (synth.getState().getRawParameterValue (id)->load());
        give (good);
        mended = mended && allNumbers();
        const double again = chord();
        bool heardNoNumber = false;
        for (const float x : p.out) heardNoNumber = heardNoNumber || ! std::isfinite (x);
        std::printf ("      %.1f dB while a host sends no number for seven values and for its place in the song, %.1f dB after it; the engine started itself clean %d times\n",
                     withThem, again, synth.getEngine().getRecoveryCount());
        check (mended && withThem > -60.0 && std::abs (again - before) < 6.0 && ! heardNoNumber && synth.getEngine().getRecoveryCount() == 0,
               "and what a host sends as no number never reaches the engine");
    }

    // 3) The keyboard in the window: heard and shown like any other key, and nothing hangs
    {
        Player p;
        p.plain();
        auto& synth = p.get();
        p.play (0.2);
        synth.pressKey (60, 0.8f);
        p.play (0.5, { on (1, 67) });
        const double held = p.level (60.0);
        check (held > -60.0 && synth.isKeySounding (60) && synth.isKeySounding (67) && ! synth.isKeySounding (64), "a key of the window sounds, and the window knows it and the keys of the host");
        synth.releaseKey (60);
        p.play (1.0, { off (1, 67) });
        std::printf ("      C4 %.1f dB while the key is down, %.1f dB after it\n", held, p.level (60.0));
        check (p.level (60.0) < held - 40.0 && ! synth.isKeySounding (60) && ! synth.isKeySounding (67) && synth.getNumActiveVoices() == 0, "and stops when it is let go");

        synth.pressKey (72, 0.8f); synth.releaseKey (72);            // a click that is over before the next block
        p.play (0.02);
        const bool started = synth.getNumActiveVoices() == 1;
        p.play (1.0);
        check (started && synth.getNumActiveVoices() == 0, "a click shorter than a block is played, and ends");

        for (int i = 0; i < 20; ++i) { synth.pressKey (48 + i, 0.5f); synth.releaseKey (48 + i); synth.pressKey (50, 0.5f); }
        p.play (0.1);
        synth.releaseKey (50);
        p.play (1.0);
        check (synth.getNumActiveVoices() == 0, "many of them while the host asks for no sound leave nothing hanging");

        synth.pressKey (60, 0.8f);
        p.play (0.2);
        synth.requestPanic();
        p.play (0.2);
        check (! synth.isKeySounding (60) && synth.getNumActiveVoices() == 0, "Panic silences it");
        synth.releaseKey (60);
        p.play (0.1);

        // a phrase of Bowshots shows the keys it plays, besides the one that is held
        p.set (ids::bowOn, 1.0f);
        synth.pressKey (57, 0.8f);
        int most = 0;
        for (int i = 0; i < 40; ++i)
        {
            p.play (0.05);
            int now = 0;
            for (int n = 0; n < 128; ++n) now += synth.isKeySounding (n) ? 1 : 0;
            most = juce::jmax (most, now);
        }
        check (synth.isKeySounding (57) && most > 1, "a phrase shows its notes beside the key that plays it");
        synth.releaseKey (57);

        // whether it is shown is kept with the project; one that says nothing of it changes nothing
        juce::MemoryBlock without, with;
        synth.getStateInformation (without);
        synth.setKeyboardShown (true);
        synth.getStateInformation (with);
        synth.setStateInformation (without.getData(), (int) without.getSize());
        const bool hidden = ! synth.isKeyboardShown();
        synth.setStateInformation (with.getData(), (int) with.getSize());
        check (hidden && synth.isKeyboardShown(), "a project remembers whether the keyboard is shown");
        synth.getPresetManager().loadPreset (3);
        check (synth.isKeyboardShown(), "and a preset does not change it");
    }

    // 4) The knobs of a MIDI controller, as the standalone app links them to controls
    {
        Player p;
        auto& state = p.get().getState();
        const juce::TemporaryFile place (".txt");
        const auto file = place.getFile();
        const auto valueOf = [&state] (const char* id) { return state.getParameter (id)->getValue(); };
        {
            vaskikas::ControllerMap map (state, file);
            check (! map.takes (controller (1, 21, 64)) && ! map.takes (on (1, 60)), "a controller that is linked to nothing goes on to the synth, and so does a note");

            map.waitFor (ids::cutoff);
            check (! map.takes (on (1, 60)) && ! map.takes (controller (1, 123, 0)) && ! map.takes (controller (1, 101, 0)) && map.getWaiting() == ids::cutoff,
                   "a control that waits takes no note, no \"all notes off\" and no half of another message for a knob");
            check (map.takes (controller (1, 21, 127)), "the first knob that is moved is the one");
            map.deliver();
            check (map.getWaiting().isEmpty() && map.sourceOf (ids::cutoff) == "Controller 21, channel 1" && valueOf (ids::cutoff) > 0.999f, "it is linked, and moves the control");
            map.takes (controller (1, 21, 0)); map.deliver();
            const float low = valueOf (ids::cutoff);
            const bool other = map.takes (controller (2, 21, 127));
            map.deliver();
            check (low < 0.001f && ! other && valueOf (ids::cutoff) < 0.001f, "over its whole way, and the same number on another channel does not");

            map.waitFor (ids::windOn); map.takes (controller (1, 21, 100)); map.deliver();       // the same knob for a switch, too
            check (valueOf (ids::windOn) == 1.0f && std::abs (valueOf (ids::cutoff) - 100.0f / 127.0f) < 0.01f, "one knob can move several controls, and a switch is on or off");
            map.takes (controller (1, 21, 30)); map.deliver();
            check (valueOf (ids::windOn) == 0.0f, "and off again");

            map.waitFor (ids::cutoff); map.takes (controller (3, 74, 10)); map.deliver();
            check (map.getLinks().size() == 2 && map.sourceOf (ids::cutoff) == "Controller 74, channel 3", "another knob takes the place of the one before");
        }
        file.appendText ("\n1 200 cutoff\n0 5 cutoff\n1 22 noSuchThing\nrubbish\n");
        vaskikas::ControllerMap again (state, file);
        check (again.getLinks().size() == 2 && again.sourceOf (ids::cutoff) == "Controller 74, channel 3" && again.takes (controller (1, 21, 5)), "the links are there again next time, and a damaged line is left out");
        again.unlink (ids::cutoff);
        check (! again.takes (controller (3, 74, 5)) && again.sourceOf (ids::cutoff).isEmpty(), "a link that is removed is gone");
    }

    // 5) A preset that is tried in the Browser, and what the Browser says of the presets
    {
        Player p;
        auto& synth = p.get();
        struct Song : juce::AudioPlayHead
        {
            juce::Optional<PositionInfo> getPosition() const override { PositionInfo i; i.setBpm (120.0); i.setPpqPosition (at); i.setIsPlaying (runs); return i; }
            double at = 0.0; bool runs = false;
        } song;
        synth.setPlayHead (&song);
        p.set (ids::ampRelease, 0.05f);
        const auto quiet = [&] { p.play (1.0); return synth.getNumActiveVoices() == 0 && ! synth.isTrying(); };

        synth.tryKeys ({ 60 }, 1.0f);                           // a beat: half a second
        p.play (0.3);
        check (synth.isTrying() && synth.getNumActiveVoices() == 1 && ! synth.isAnyKeyDown(), "a preset that is tried plays a note, and no key counts as held");
        check (quiet(), "which ends by itself");
        synth.tryKeys ({ 48, 55, 60, 63 }, 100.0f);
        p.play (0.3);
        const int four = synth.getNumActiveVoices();
        synth.tryKeys ({});
        check (four == 4 && quiet(), "a chord is let go when asked");
        synth.tryKeys ({ 60 }, 100.0f); p.play (0.2);
        synth.requestPanic();
        check (quiet(), "Panic ends it");
        synth.tryKeys ({ 60 }, 100.0f); p.play (0.2);
        song.runs = true; p.play (0.1);
        check (! synth.isTrying(), "it ends when the song starts");
        synth.tryKeys ({ 60 }, 4.0f);
        check (quiet(), "and nothing is tried while the song plays");
        song.runs = false; p.play (0.1);

        p.set (ids::bowOn, 1.0f); p.set (ids::bowLatch, 1.0f);
        synth.tryKeys ({ 57 }, 4.0f); p.play (1.0);
        const bool phrase = synth.getBowshotsPosition() >= 0.0f;
        p.play (4.0);
        check (phrase && ! synth.isTrying() && synth.getBowshotsPosition() < 0.0f, "a phrase that is tried ends too, even with Hold on");
        synth.tryKeys ({ 57 }, 100.0f); p.play (0.5);
        p.set (ids::bowOn, 0.0f); p.play (0.1);
        synth.tryKeys ({}); p.play (4.0);
        check (synth.getNumActiveVoices() == 0 && synth.getBowshotsPosition() < 0.0f, "also when the next preset has no phrase");
        synth.setPlayHead (nullptr);

        using Plays = vaskikas::PresetManager::Plays;
        auto& presets = synth.getPresetManager();
        int count[(int) Plays::count] {}, wrong = 0;
        for (int i = 0; i < presets.getPresets().size(); ++i)
        {
            const auto& one = presets.getPresets().getReference (i);
            ++count[(int) one.plays];
            presets.loadPreset (i);
            const auto on = [&] (const char* id) { return synth.getState().getRawParameterValue (id)->load() > 0.5f; };
            if ((one.plays == Plays::phrase) != on (ids::bowOn) || (one.plays == Plays::gate) != (on (ids::gateOn) && ! on (ids::bowOn))) ++wrong;
        }
        std::printf ("      %d played, %d gates, %d filter patterns, %d phrases\n", count[0], count[1], count[2], count[3]);
        check (wrong == 0 && count[1] > 0 && count[3] > 0, "every preset that plays by itself has the mark of what it does");
        const auto far = presets.distancesFrom (0);
        check (far[0] == 0.0f && *std::min_element (far.begin() + 1, far.end()) > 0.0f, "More like this: nothing is closer to a preset than itself");
    }

    // Where a preset has Cutoff (its home, dsp::OvertoneFilter) is kept with projects and presets, and one that says nothing of it gets it from its Cutoff
    {
        Player p;
        auto& synth = p.synth;
        const auto home = [&synth] { return (double) synth.getState().state.getProperty (vaskikas::PresetManager::kCutoffHome, -1.0); };
        const auto cutoff = [&synth] { return (double) synth.getState().getRawParameterValue (ids::cutoff)->load(); };
        auto& presets = synth.getPresetManager();
        const auto load = [&presets] (const char* name) { for (int i = 0; i < presets.getPresets().size(); ++i) if (presets.getPresets().getReference (i).name == name) return presets.loadPreset (i); return false; };
        load ("Tuba and Saw");
        const double where = cutoff();
        check (std::abs (home() - where) < 1.0 && std::abs (where - 3500.0) > 100.0, "a preset is at home where it has Cutoff");
        p.set (ids::cutoff, 700.0f);
        juce::MemoryBlock project, older;
        synth.getStateInformation (project);
        const auto file = juce::File::createTempFile (".preset");
        const bool saved = presets.savePresetFile (file, { "Dark Tuba", "User", {}, {}, {} });
        if (auto xml = juce::AudioProcessor::getXmlFromBinary (project.getData(), (int) project.getSize()))
        {
            xml->removeAttribute (vaskikas::PresetManager::kCutoffHome);
            juce::AudioProcessor::copyXmlToBinary (*xml, older);
        }
        load ("Concert Trumpet");
        const bool elsewhere = std::abs (home() - where) > 1.0;
        synth.setStateInformation (project.getData(), (int) project.getSize());
        check (elsewhere && std::abs (home() - where) < 1.0 && std::abs (cutoff() - 700.0) < 1.0, "a project comes back with Cutoff turned, and knows where it was");
        load ("Concert Trumpet");
        check (saved && presets.loadPresetFile (file) && std::abs (home() - where) < 1.0 && std::abs (cutoff() - 700.0) < 1.0, "so does a preset that was saved with Cutoff turned");
        load ("Concert Trumpet");
        synth.setStateInformation (older.getData(), (int) older.getSize());
        check (std::abs (home() - cutoff()) < 1.0 && std::abs (cutoff() - 700.0) < 1.0, "a project from before that is at home where it has Cutoff, so that it sounds as it did");
        file.deleteFile();

        int lost = 0, silentAbout = 0;
        for (int i = 0; i < presets.getPresets().size(); ++i)
        {
            const auto* xml = presets.getPresets().getReference (i).xml;
            presets.loadPreset (i);
            const bool says = xml != nullptr && xml->hasAttribute (vaskikas::PresetManager::kCutoffHome), has = xml != nullptr && xml->getChildByAttribute ("id", ids::cutoff) != nullptr;
            if (! says && std::abs (home() - cutoff()) > 0.01) ++lost;
            if (! says && ! has) ++silentAbout;
        }
        std::printf ("      %d of %d presets leave Cutoff out\n", silentAbout, presets.getPresets().size());
        check (lost == 0 && silentAbout > 0, "every factory preset has a home for Cutoff, also those that leave it out because it is at its default");

        const auto highs = [&p]                                    // what changes from sample to sample
        {
            double sum = 0.0;
            for (size_t i = p.out.size() - (size_t) (0.35 * kRate); i < p.out.size(); ++i) { const double d = p.out[i] - p.out[i - 1]; sum += d * d; }
            return 10.0 * std::log10 (sum + 1.0e-20);
        };
        load ("Concert Trumpet");
        p.play (1.0, { on (1, 60) });
        const double open = highs();
        p.set (ids::cutoff, 200.0f);
        p.play (1.0);
        const double closed = highs();
        p.set (ids::cutoff, (float) home());
        p.play (1.0, { off (1, 60) });
        std::printf ("      treble %.1f dB, with Cutoff at 200 Hz %.1f dB\n", open, closed);
        check (closed < open - 6.0, "turning Cutoff down closes such a preset");
    }

    std::printf ("\n%s\n", bad == 0 ? "ALL MIDI CHECKS PASSED" : "SOME MIDI CHECKS FAILED");
    return bad == 0 ? 0 : 1;
}
