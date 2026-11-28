#pragma once

#include <JuceHeader.h>
#include "PluginInventory.h"
#include "../Engine/RecipeBuilder.h"

namespace dg
{
/** Per-card status in Host Mode. */
struct HostStepInfo
{
    enum class State { notLoaded, notInstalled, loaded, substitute, failed };
    State state = State::notLoaded;
    juce::String loadedName;      // plugin actually loaded
    juce::String text;            // short status for the card
    int applied = 0, total = 0;   // settings applied automatically / settings in the recipe
    juce::StringArray manual;     // settings to set by hand
};

/** Host Mode, step 2: run the chain inside Vocal Architect.

    The insert chain (not the sends, which belong on DAW aux tracks) is
    loaded into an AudioProcessorGraph in card order: input -> step 1 -> ...
    -> output. Disabled cards are skipped. Missing plugins are skipped, or
    replaced by the closest owned alternative when "only plugins I own" is
    on.

    Settings are applied wherever they can be mapped: a recipe setting is
    matched to a plugin parameter by name, then the value text is handed to
    the plugin's own text-to-value conversion and verified by reading the
    parameter's text back. Anything that can't be verified ("drive until
    3-5 dB GR", EQ band strings, Virtual Mix Rack module choice) is listed on
    the card as "set by hand". */
class HostEngine
{
public:
    explicit HostEngine (PluginInventory&);
    ~HostEngine();

    void prepare (double sampleRate, int blockSize, int numChannels);
    void release();

    /** Audio thread. Processes the main bus in place. */
    void process (juce::AudioBuffer<float>& mainBus, juce::MidiBuffer& midi);
    bool isActive() const { return active.load(); }

    /** Message thread. Builds the graph for this recipe; returns a summary line. */
    juce::String loadChain (const ResolvedRecipe&, const Palette&, bool substituteMissing, const juce::String& chainId);

    /** States saved with the DAW session, restored on the next load of the same chain id. */
    void setPendingStates (const juce::ValueTree& states, const juce::String& chainId);
    const juce::String& getChainId() const { return currentChainId; }
    /** deferred = delete the old plugins/windows on a later message-loop pass (safe when called
        from UI callbacks; keeps the VST3 Linux run loop alive across reloads). */
    void unload (bool deferred = true);

    /** Same plugins, new values: push the recipe settings into the loaded plugins
        (no rebuild, plugin windows stay open). */
    void reapplySettings (const ResolvedRecipe&);

    const std::map<int, HostStepInfo>& getStepInfo() const { return info; }
    void openEditor (int templateIndex);
    int getLatencySamples() const;

    /** Hosted plugin states (so tweaks made in the plugin windows survive a reload). */
    juce::ValueTree saveStates() const;
    void restoreStates (const juce::ValueTree&);

    static void applySettings (juce::AudioPluginInstance&, const ResolvedStep&, HostStepInfo&);

private:
    using Node = juce::AudioProcessorGraph::Node;

    PluginInventory& inventory;
    std::unique_ptr<juce::AudioProcessorGraph> graph;
    Node::Ptr inputNode, outputNode;
    std::map<int, Node::Ptr> nodes;   // template index -> node
    std::map<int, HostStepInfo> info;
    juce::OwnedArray<juce::DocumentWindow> windows;
    juce::ValueTree pendingStates;
    juce::String currentChainId, pendingChainId;

    double sampleRate = 44100.0;
    int blockSize = 512, channels = 2;
    std::atomic<bool> active { false };
    juce::SpinLock graphLock;
};

} // namespace dg
