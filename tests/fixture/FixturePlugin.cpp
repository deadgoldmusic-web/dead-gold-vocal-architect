// TEST FIXTURE ONLY - not part of the product and never installed by default.
// Stand-in plugins whose *names and parameter names* match palette entries so the
// Host Mode pipeline (scan -> ownership -> graph -> parameter mapping) can be tested
// on machines without Waves / Slate installed. Manufacturer is "DGVA Test Fixture";
// they are matched only when DGVA_TEST_ANY_VENDOR is set.
#include <JuceHeader.h>

class FixtureProcessor : public juce::AudioProcessor
{
public:
    FixtureProcessor()
        : AudioProcessor (BusesProperties().withInput ("In", juce::AudioChannelSet::stereo(), true)
                                           .withOutput ("Out", juce::AudioChannelSet::stereo(), true))
    {
       #if FIXTURE_KIND == 1   // compressor with 1176-style controls
        addParameter (new juce::AudioParameterChoice ({ "rev", 1 }, "Revision", juce::StringArray { "Bluey", "Blacky" }, 0));
        addParameter (new juce::AudioParameterChoice ({ "ratio", 1 }, "Ratio", juce::StringArray { "4:1", "8:1", "12:1", "20:1", "All" }, 0));
        addParameter (new juce::AudioParameterInt ({ "attack", 1 }, "Attack", 1, 7, 4));
        addParameter (new juce::AudioParameterInt ({ "release", 1 }, "Release", 1, 7, 4));
        addParameter (new juce::AudioParameterFloat ({ "input", 1 }, "Input", 0.0f, 48.0f, 24.0f));
        addParameter (new juce::AudioParameterFloat ({ "output", 1 }, "Output", 0.0f, 48.0f, 24.0f));
        addParameter (new juce::AudioParameterChoice ({ "analog", 1 }, "Analog", juce::StringArray { "Off", "50Hz", "60Hz" }, 1));
       #elif FIXTURE_KIND == 2 // optical leveler
        addParameter (new juce::AudioParameterChoice ({ "mode", 1 }, "Mode", juce::StringArray { "Compress", "Limit" }, 1));
        addParameter (new juce::AudioParameterFloat ({ "pr", 1 }, "Peak Reduction", 0.0f, 100.0f, 0.0f));
        addParameter (new juce::AudioParameterFloat ({ "gain", 1 }, "Gain", 0.0f, 100.0f, 50.0f));
        addParameter (new juce::AudioParameterChoice ({ "analog", 1 }, "Analog", juce::StringArray { "Off", "50Hz", "60Hz" }, 1));
       #else                   // air enhancer
        addParameter (new juce::AudioParameterFloat ({ "mid", 1 }, "Mid Air", juce::NormalisableRange<float> (0.0f, 100.0f), 0.0f,
                                                     juce::AudioParameterFloatAttributes().withLabel ("%")));
        addParameter (new juce::AudioParameterFloat ({ "high", 1 }, "High Air", juce::NormalisableRange<float> (0.0f, 100.0f), 0.0f,
                                                     juce::AudioParameterFloatAttributes().withLabel ("%")));
        addParameter (new juce::AudioParameterFloat ({ "trim", 1 }, "Trim", -12.0f, 12.0f, 0.0f));
       #endif
    }

    const juce::String getName() const override { return JucePlugin_Name; }
    void prepareToPlay (double, int) override {}
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& l) const override
    {
        return l.getMainInputChannelSet() == l.getMainOutputChannelSet() && ! l.getMainOutputChannelSet().isDisabled();
    }
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override {}
    juce::AudioProcessorEditor* createEditor() override { return new juce::GenericAudioProcessorEditor (*this); }
    bool hasEditor() const override { return true; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock& mb) override
    {
        juce::MemoryOutputStream out (mb, false);
        for (auto* p : getParameters()) out.writeFloat (p->getValue());
    }
    void setStateInformation (const void* d, int n) override
    {
        juce::MemoryInputStream in (d, (size_t) n, false);
        for (auto* p : getParameters()) if (! in.isExhausted()) p->setValueNotifyingHost (in.readFloat());
    }
};

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new FixtureProcessor(); }
