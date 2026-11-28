#pragma once

#include <JuceHeader.h>
#include "Model/TemplateLibrary.h"
#include "Model/Palette.h"
#include "Engine/RecipeBuilder.h"
#include "Analysis/AnalysisService.h"
#include "Host/PluginInventory.h"
#include "Host/HostEngine.h"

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
    void releaseResources() override;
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
    dg::ChainEdits getChainEditsFor (const juce::String& templateId, const juce::String& roleKey) const;
    void clearAllEditsFor (const juce::String& templateId);
    void setChainEdits (const dg::ChainEdits&);
    void resetChainEdits();

    /** 0 if the host has not reported a tempo yet. */
    double getHostBpm() const { return hostBpm.load(); }

    /** Song analysis (key detection + predictive assistant). */
    dg::AnalysisService analysis;
    bool hasSidechain() const;

    // ---- Host Mode
    dg::PluginInventory& getInventory() { return inventory; }
    dg::HostEngine& getHost() { return host; }
    /** Recipe with the user's edits and, when "only plugins I own" is on, owned alternatives swapped in. */
    dg::ResolvedRecipe buildCurrentRecipe() const;
    bool isOwnedOnly() const { return (bool) state.getProperty (idOwnedOnly, false) && inventory.hasScanResults(); }
    juce::String loadHostChain();        // message thread
    /** Keeps the hosted chain in step with the recipe: reloads only when plugins/order/on-off
        changed, otherwise pushes the new values into the loaded plugins. */
    juce::String syncHostChain();
    void unloadHost();
    bool isHostModeOn() const { return (bool) state.getProperty (idHostMode, false); }
    juce::String getHostSignature() const { return hostSignature; }
    static juce::String chainSignature (const dg::ResolvedRecipe&);

    static const juce::Identifier idTemplate, idRole, idKey, idScale, idBpm, idSyncBpm, idEdits, idHostMode, idOwnedOnly;

private:
    dg::TemplateLibrary library;
    dg::Palette palette;
    std::atomic<double> hostBpm { 0.0 };
    dg::PluginInventory inventory { palette };
    dg::HostEngine host { inventory };
    juce::String hostSignature, hostStructure;
    static juce::String structureSignature (const dg::ResolvedRecipe&);
    juce::String chainIdFor (const dg::ResolvedRecipe&) const;

    JUCE_DECLARE_WEAK_REFERENCEABLE (VocalArchitectProcessor)
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (VocalArchitectProcessor)
};
