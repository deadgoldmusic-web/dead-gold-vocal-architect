#pragma once

#include <JuceHeader.h>
#include "Model/TemplateLibrary.h"
#include "Model/Palette.h"
#include "Engine/RecipeBuilder.h"
#include "Analysis/AnalysisService.h"

/** Recipe Mode: the processor passes audio through untouched. It owns the
    template library and the user's selections (saved with the DAW session),
    and reads the host tempo so delay times can follow it. */
class VocalArchitectProcessor : public juce::AudioProcessor
{
public:
    VocalArchitectProcessor();
    ~VocalArchitectProcessor() override = default;

    //==============================================================================
    void prepareToPlay (double sampleRate, int maxBlockSize) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    //==============================================================================
    dg::TemplateLibrary& getLibrary() { return library; }
    const dg::Palette& getPalette() const { return palette; }
    void reloadTemplates();
    static juce::String getFactoryTemplatesJson();

    /** UI selections; the ValueTree is saved with the session. */
    juce::ValueTree state { "VocalArchitectState" };

    dg::SessionContext getSessionContext() const;
    const dg::VocalTemplate* getSelectedTemplate() const;
    dg::ChainEdits getChainEdits() const;  // per template + role
    void setChainEdits (const dg::ChainEdits&);
    void resetChainEdits();

    /** 0 if the host has not reported a tempo yet. */
    double getHostBpm() const { return hostBpm.load(); }

    /** Song analysis (key detection + predictive assistant). */
    dg::AnalysisService analysis;
    bool hasSidechain() const;

    static const juce::Identifier idTemplate, idRole, idKey, idScale, idBpm, idSyncBpm, idEdits;

private:
    dg::TemplateLibrary library;
    dg::Palette palette;
    std::atomic<double> hostBpm { 0.0 };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (VocalArchitectProcessor)
};
