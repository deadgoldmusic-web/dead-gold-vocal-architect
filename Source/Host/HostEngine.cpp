#include "HostEngine.h"

namespace dg
{
namespace
{
class PluginWindow : public juce::DocumentWindow
{
public:
    PluginWindow (const juce::String& title, juce::AudioProcessorEditor* editor)
        : DocumentWindow (title, juce::Colour (0xff111113), DocumentWindow::closeButton)
    {
        setUsingNativeTitleBar (true);
        setContentOwned (editor, true);
        setResizable (editor->isResizable(), false);
        centreWithSize (getWidth(), getHeight());
        setVisible (true);
    }
    void closeButtonPressed() override { setVisible (false); }
};

juce::String normalise (const juce::String& s)
{
    return s.toLowerCase().retainCharacters ("abcdefghijklmnopqrstuvwxyz0123456789");
}

/** First number in a string (with sign), or NaN. */
double firstNumber (const juce::String& s)
{
    for (int i = 0; i < s.length(); ++i)
        if (juce::CharacterFunctions::isDigit (s[i]))
        {
            int start = (i > 0 && (s[i - 1] == '-' || s[i - 1] == '+')) ? i - 1 : i;
            int j = i;
            while (j < s.length() && (juce::CharacterFunctions::isDigit (s[j]) || s[j] == '.')) ++j;
            auto v = s.substring (start, j).getDoubleValue();
            auto rest = s.substring (j).trimStart();
            if (rest.startsWith ("kHz")) v *= 1000.0;
            return v;
        }
    return std::numeric_limits<double>::quiet_NaN();
}

/** True when a value is essentially a number with a unit ("4:1", "+2 dB", "15 ips", "~40"),
    not a description ("Drive until loud words show 3-5 dB GR", "Match bypass"). */
bool isNumericish (juce::String s)
{
    for (auto unit : { "kHz", "Hz", "dB", "ms", "ips", "oct", "cents", "%" })
        s = s.replace (unit, "", true);
    return s.retainCharacters ("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ").length() <= 2
           && ! std::isnan (firstNumber (s));
}

bool textsAgree (const juce::String& wanted, const juce::String& got)
{
    if (normalise (wanted) == normalise (got))
        return true;
    const double a = firstNumber (wanted), b = firstNumber (got);
    if (std::isnan (a) || std::isnan (b))
        return false;
    // descriptive settings ("drive until 3-5 dB GR") contain words: don't call those a match
    auto words = wanted.retainCharacters ("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ").length();
    if (words > 6)
        return false;
    return std::abs (a - b) <= juce::jmax (0.05, std::abs (a) * 0.03);
}
} // namespace

//==============================================================================
HostEngine::HostEngine (PluginInventory& inv) : inventory (inv) {}

HostEngine::~HostEngine()
{
    unload (false);
}

void HostEngine::prepare (double sr, int bs, int ch)
{
    sampleRate = sr;
    blockSize = bs;
    channels = juce::jmax (1, ch);
    const juce::SpinLock::ScopedLockType sl (graphLock);
    if (graph != nullptr)
    {
        graph->setPlayConfigDetails (channels, channels, sampleRate, blockSize);
        graph->prepareToPlay (sampleRate, blockSize);
    }
}

void HostEngine::release()
{
    const juce::SpinLock::ScopedLockType sl (graphLock);
    if (graph != nullptr)
        graph->releaseResources();
}

void HostEngine::process (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    if (! active.load())
        return;
    const juce::SpinLock::ScopedTryLockType sl (graphLock);
    if (sl.isLocked() && graph != nullptr && buffer.getNumChannels() >= channels)
    {
        juce::AudioBuffer<float> view (buffer.getArrayOfWritePointers(), channels, buffer.getNumSamples());
        graph->processBlock (view, midi);
    }
}

int HostEngine::getLatencySamples() const
{
    return graph != nullptr ? graph->getLatencySamples() : 0;
}

void HostEngine::unload (bool deferred)
{
    active.store (false);

    struct Retired
    {
        juce::OwnedArray<juce::DocumentWindow> windows;
        std::unique_ptr<juce::AudioProcessorGraph> graph;
        ~Retired() { windows.clear(); graph.reset(); }   // windows (editors) before their plugins
    };
    auto retired = std::make_shared<Retired>();
    for (auto* w : windows)
        w->setVisible (false);
    retired->windows.swapWith (windows);
    {
        const juce::SpinLock::ScopedLockType sl (graphLock);
        retired->graph = std::move (graph);
    }
    nodes.clear();
    info.clear();
    inputNode = outputNode = nullptr;
    currentChainId.clear();

    if (deferred && juce::MessageManager::getInstanceWithoutCreating() != nullptr)
        juce::MessageManager::callAsync ([retired]() mutable { retired.reset(); });
    // else: destroyed right here when `retired` goes out of scope
}

//==============================================================================
void HostEngine::applySettings (juce::AudioPluginInstance& plugin, const ResolvedStep& step, HostStepInfo& si)
{
    auto& params = plugin.getParameters();
    si.total = (int) step.settings.size();
    si.applied = 0;
    si.manual.clear();

    for (auto& [name, value] : step.settings)
    {
        const auto n = normalise (name);
        juce::AudioProcessorParameter* match = nullptr;
        for (auto* p : params)                       // exact name first
            if (normalise (p->getName (64)) == n) { match = p; break; }
        if (match == nullptr && n.length() >= 3)
            for (auto* p : params)                   // then containment
            {
                auto pn = normalise (p->getName (64));
                if (pn.length() >= 3 && (pn.contains (n) || n.contains (pn))) { match = p; break; }
            }

        bool ok = false;
        if (match != nullptr)
        {
            juce::StringArray candidates;
            candidates.add (value);   // exact text (choices like "Bluey", "4:1", "Compress")
            for (auto head : { value, value.upToFirstOccurrenceOf (",", false, false).trim(),
                               value.upToFirstOccurrenceOf ("(", false, false).trim() })
                if (isNumericish (head))
                {
                    candidates.add (head.trimCharactersAtStart ("~ "));
                    candidates.add (juce::String (firstNumber (head)));
                }
            candidates.removeDuplicates (false);
            candidates.removeEmptyStrings();

            const float original = match->getValue();
            for (auto& c : candidates)
            {
                const float v = match->getValueForText (c);
                if (textsAgree (c, match->getText (v, 64)))
                {
                    match->setValueNotifyingHost (v);
                    ok = true;
                    break;
                }
            }
            if (! ok)
                match->setValueNotifyingHost (original);
        }

        if (ok) ++si.applied;
        else    si.manual.add (name);
    }
}

void HostEngine::setPendingStates (const juce::ValueTree& states, const juce::String& chainId)
{
    pendingStates = states.createCopy();
    pendingChainId = chainId;
}

juce::String HostEngine::loadChain (const ResolvedRecipe& recipe, const Palette& palette, bool substituteMissing, const juce::String& chainId)
{
    // Keep tweaks made in the plugin windows when the same chain is rebuilt.
    if (graph != nullptr && chainId == currentChainId)
    {
        pendingStates = saveStates();
        pendingChainId = chainId;
    }
    if (pendingChainId != chainId)
        pendingStates = {};
    unload();
    currentChainId = chainId;

    auto g = std::make_unique<juce::AudioProcessorGraph>();
    g->setPlayConfigDetails (channels, channels, sampleRate, blockSize);
    using IO = juce::AudioProcessorGraph::AudioGraphIOProcessor;
    inputNode = g->addNode (std::make_unique<IO> (IO::audioInputNode));
    outputNode = g->addNode (std::make_unique<IO> (IO::audioOutputNode));

    std::vector<Node::Ptr> chainNodes;
    int loaded = 0, missing = 0;

    for (auto& step : recipe.chain)
    {
        HostStepInfo si;
        if (! step.enabled)
        {
            si.state = HostStepInfo::State::notLoaded;
            si.text = "Off: not loaded";
            info[step.templateIndex] = si;
            continue;
        }

        auto desc = inventory.findDescription (step.plugin, channels);
        bool substituted = step.replaces.isNotEmpty();   // already swapped for an owned alternative
        juce::String usedName = step.plugin;
        if (! desc.has_value() && substituteMissing)
        {
            auto alt = palette.closestOwnedAlternative (step.plugin, step.slot,
                                                        [this] (const juce::String& n) { return inventory.isOwned (n); });
            if (alt.isNotEmpty())
            {
                desc = inventory.findDescription (alt, channels);
                substituted = desc.has_value();
                usedName = alt;
            }
        }

        if (! desc.has_value())
        {
            si.state = HostStepInfo::State::notInstalled;
            si.text = step.plugin + " is not installed";
            info[step.templateIndex] = si;
            ++missing;
            continue;
        }

        juce::String error;
        auto instance = inventory.formatManager.createPluginInstance (*desc, sampleRate, blockSize, error);
        if (instance == nullptr)
        {
            si.state = HostStepInfo::State::failed;
            si.text = "Could not load " + desc->name + (error.isNotEmpty() ? ": " + error : juce::String());
            info[step.templateIndex] = si;
            continue;
        }

        // Ask for a matching layout (stereo/mono); fall back to whatever the plugin offers.
        auto layout = instance->getBusesLayout();
        if (layout.inputBuses.size() > 0 && layout.outputBuses.size() > 0)
        {
            auto set = channels >= 2 ? juce::AudioChannelSet::stereo() : juce::AudioChannelSet::mono();
            layout.inputBuses.getReference (0) = set;
            layout.outputBuses.getReference (0) = set;
            if (instance->checkBusesLayoutSupported (layout))
                instance->setBusesLayout (layout);
        }

        si.loadedName = desc->name;
        if (! substituted && step.container.isEmpty())
            applySettings (*instance, step, si);
        else
        {
            si.total = (int) step.settings.size();
            for (auto& kv : step.settings) si.manual.add (kv.first);
        }

        if (substituted)
        {
            si.state = HostStepInfo::State::substitute;
            si.text = "Loaded " + desc->name + " (replaces " + (step.replaces.isNotEmpty() ? step.replaces : step.plugin)
                    + "). Use the recipe values as targets.";
        }
        else
        {
            si.state = HostStepInfo::State::loaded;
            si.text = step.container.isNotEmpty()
                        ? "Loaded " + desc->name + ": choose " + step.plugin + " in the rack, then set the values by hand"
                        : "Loaded " + desc->name + ": " + juce::String (si.applied) + "/" + juce::String (si.total) + " settings applied";
        }

        auto node = g->addNode (std::move (instance));
        nodes[step.templateIndex] = node;
        chainNodes.push_back (node);
        info[step.templateIndex] = si;
        ++loaded;
    }

    // Wire input -> plugins -> output. A mono plugin in a stereo chain feeds both channels.
    auto connect = [&g] (Node::Ptr src, Node::Ptr dst)
    {
        const int srcOuts = src->getProcessor()->getTotalNumOutputChannels();
        const int dstIns = dst->getProcessor()->getTotalNumInputChannels();
        if (srcOuts <= 0)
            return;
        for (int d = 0; d < dstIns; ++d)
            g->addConnection ({ { src->nodeID, juce::jmin (d, srcOuts - 1) }, { dst->nodeID, d } });
    };
    Node::Ptr prev = inputNode;
    for (auto& n : chainNodes)
    {
        connect (prev, n);
        prev = n;
    }
    connect (prev, outputNode);

    g->prepareToPlay (sampleRate, blockSize);
    {
        const juce::SpinLock::ScopedLockType sl (graphLock);
        graph = std::move (g);
    }
    if (pendingStates.isValid())
        restoreStates (pendingStates);
    active.store (true);

    juce::String summary;
    summary << "Host Mode: " << loaded << " plugin(s) loaded";
    if (missing > 0)
        summary << ", " << missing << " not installed";
    int applied = 0, total = 0;
    for (auto& [i, s] : info) { applied += s.applied; total += s.total; }
    summary << ", " << applied << "/" << total << " settings applied automatically";
    return summary;
}

void HostEngine::reapplySettings (const ResolvedRecipe& recipe)
{
    for (auto& st : recipe.chain)
    {
        auto it = nodes.find (st.templateIndex);
        auto inf = info.find (st.templateIndex);
        if (it == nodes.end() || inf == info.end() || inf->second.state != HostStepInfo::State::loaded || st.container.isNotEmpty())
            continue;
        if (auto* instance = dynamic_cast<juce::AudioPluginInstance*> (it->second->getProcessor()))
        {
            applySettings (*instance, st, inf->second);
            inf->second.text = "Loaded " + inf->second.loadedName + ": " + juce::String (inf->second.applied) + "/"
                             + juce::String (inf->second.total) + " settings applied";
        }
    }
}

void HostEngine::openEditor (int templateIndex)
{
    auto it = nodes.find (templateIndex);
    if (it == nodes.end())
        return;
    auto* proc = it->second->getProcessor();

    for (auto* w : windows)
        if (w->getName() == proc->getName())
        {
            w->setVisible (true);
            w->toFront (true);
            return;
        }

    auto* editor = proc->hasEditor() ? proc->createEditorIfNeeded() : nullptr;
    if (editor == nullptr)
        editor = new juce::GenericAudioProcessorEditor (*proc);
    windows.add (new PluginWindow (proc->getName(), editor));
}

juce::ValueTree HostEngine::saveStates() const
{
    juce::ValueTree vt ("HostedStates");
    for (auto& [idx, node] : nodes)
    {
        juce::MemoryBlock mb;
        node->getProcessor()->getStateInformation (mb);
        juce::ValueTree s ("State");
        s.setProperty ("index", idx, nullptr);
        s.setProperty ("plugin", node->getProcessor()->getName(), nullptr);
        s.setProperty ("data", mb.toBase64Encoding(), nullptr);
        vt.appendChild (s, nullptr);
    }
    return vt;
}

void HostEngine::restoreStates (const juce::ValueTree& vt)
{
    for (auto s : vt)
    {
        auto it = nodes.find ((int) s.getProperty ("index"));
        if (it == nodes.end() || it->second->getProcessor()->getName() != s.getProperty ("plugin").toString())
            continue;   // different plugin in that slot now: keep the recipe settings
        juce::MemoryBlock mb;
        if (mb.fromBase64Encoding (s.getProperty ("data").toString()))
            it->second->getProcessor()->setStateInformation (mb.getData(), (int) mb.getSize());
    }
    pendingStates = {};
}

} // namespace dg
