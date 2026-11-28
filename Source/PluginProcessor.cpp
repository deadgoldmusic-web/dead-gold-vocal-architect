#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "BinaryData.h"

const juce::Identifier VocalArchitectProcessor::idTemplate ("template");
const juce::Identifier VocalArchitectProcessor::idRole ("role");
const juce::Identifier VocalArchitectProcessor::idKey ("key");
const juce::Identifier VocalArchitectProcessor::idScale ("scale");
const juce::Identifier VocalArchitectProcessor::idBpm ("bpm");
const juce::Identifier VocalArchitectProcessor::idSyncBpm ("syncBpm");
const juce::Identifier VocalArchitectProcessor::idEdits ("Edits");
const juce::Identifier VocalArchitectProcessor::idHostMode ("hostMode");
const juce::Identifier VocalArchitectProcessor::idOwnedOnly ("ownedOnly");

VocalArchitectProcessor::VocalArchitectProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput ("Input", juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)
                          .withInput ("Beat (Sidechain)", juce::AudioChannelSet::stereo(), false))
{
    juce::String err;
    palette.loadFromJson (juce::String::fromUTF8 (DGVAData::palette_json, DGVAData::palette_jsonSize), err);
    jassert (err.isEmpty());

    reloadTemplates();

    state.setProperty (idRole, "lead", nullptr);
    state.setProperty (idKey, 9, nullptr);      // A
    state.setProperty (idScale, 0, nullptr);    // Minor
    state.setProperty (idBpm, 140.0, nullptr);
    state.setProperty (idSyncBpm, true, nullptr);
    if (! library.getTemplates().empty())
        state.setProperty (idTemplate, library.getTemplates().front().id, nullptr);
}

juce::String VocalArchitectProcessor::getFactoryTemplatesJson()
{
    return juce::String::fromUTF8 (DGVAData::templates_json, DGVAData::templates_jsonSize);
}

void VocalArchitectProcessor::reloadTemplates()
{
    library.reload (getFactoryTemplatesJson());
}

bool VocalArchitectProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto in = layouts.getMainInputChannelSet();
    const auto out = layouts.getMainOutputChannelSet();
    if (out != juce::AudioChannelSet::mono() && out != juce::AudioChannelSet::stereo())
        return false;
    if (! (in == out || (in == juce::AudioChannelSet::mono() && out == juce::AudioChannelSet::stereo())))
        return false;

    if (layouts.inputBuses.size() > 1)   // optional sidechain for the beat
    {
        const auto sc = layouts.getChannelSet (true, 1);
        if (! sc.isDisabled() && sc != juce::AudioChannelSet::mono() && sc != juce::AudioChannelSet::stereo())
            return false;
    }
    return true;
}

void VocalArchitectProcessor::prepareToPlay (double sampleRate, int maxBlockSize)
{
    analysis.prepare (sampleRate, maxBlockSize);
    host.prepare (sampleRate, maxBlockSize, juce::jmax (1, getMainBusNumOutputChannels()));
}

void VocalArchitectProcessor::releaseResources()
{
    host.release();
}

//==============================================================================
juce::String VocalArchitectProcessor::chainSignature (const dg::ResolvedRecipe& r)
{
    juce::String sig;
    for (auto& st : r.chain)
    {
        sig << st.templateIndex << (st.enabled ? "+" : "-") << st.plugin << "{";
        for (auto& [k, v] : st.settings)
            sig << k << "=" << v << ";";
        sig << "}";
    }
    return sig;
}

juce::String VocalArchitectProcessor::structureSignature (const dg::ResolvedRecipe& r)
{
    juce::String sig = r.templateId + "/" + dg::roleKey (r.role) + ":";
    for (auto& st : r.chain)
        sig << st.templateIndex << (st.enabled ? "+" : "-") << st.plugin << "|" << st.replaces << ";";
    return sig;
}

juce::String VocalArchitectProcessor::syncHostChain()
{
    auto r = buildCurrentRecipe();
    if (structureSignature (r) != hostStructure)
        return loadHostChain();
    host.reapplySettings (r);
    hostSignature = chainSignature (r);
    return "Updated the loaded plugins";
}

juce::String VocalArchitectProcessor::chainIdFor (const dg::ResolvedRecipe& r) const
{
    return r.templateId + "/" + dg::roleKey (r.role);
}

dg::ResolvedRecipe VocalArchitectProcessor::buildCurrentRecipe() const
{
    auto* t = getSelectedTemplate();
    if (t == nullptr)
        return {};
    auto edits = getChainEdits();
    auto r = dg::RecipeBuilder::build (*t, getSessionContext(), &edits, &palette);

    if (isOwnedOnly())
    {
        auto owned = [this] (const juce::String& n) { return inventory.isOwned (n); };
        auto swap = [this, &owned] (dg::ResolvedStep& st, const juce::String& slot)
        {
            if (owned (st.plugin))
                return;
            auto alt = palette.closestOwnedAlternative (st.plugin, slot, owned);
            auto* e = palette.find (alt);
            if (alt.isEmpty() || e == nullptr)
                return;
            st.replaces = st.plugin;
            st.plugin = alt;
            st.vendor = e->vendor;
            st.container = e->container;
            st.notes = "Replaces " + st.replaces + " (not installed). The values are the " + st.replaces
                     + " recipe; on " + alt + " aim for the same gain reduction, frequencies and amounts."
                     + (st.notes.isNotEmpty() ? " " + st.notes : juce::String());
        };
        for (auto& st : r.chain)
            swap (st, st.slot);
        for (auto& bus : r.sends)
            for (auto& st : bus.chain)
                swap (st, st.slot == "utility" ? juce::String ("utility") : bus.type);
    }
    return r;
}

juce::String VocalArchitectProcessor::loadHostChain()
{
    auto r = buildCurrentRecipe();
    auto summary = host.loadChain (r, palette, isOwnedOnly(), chainIdFor (r));
    hostSignature = chainSignature (r);
    hostStructure = structureSignature (r);
    setLatencySamples (host.getLatencySamples());
    state.setProperty (idHostMode, true, nullptr);
    return summary;
}

void VocalArchitectProcessor::unloadHost()
{
    host.unload();
    hostSignature.clear();
    setLatencySamples (0);
    state.setProperty (idHostMode, false, nullptr);
}

bool VocalArchitectProcessor::hasSidechain() const
{
    return getBusCount (true) > 1 && getBus (true, 1) != nullptr && getBus (true, 1)->isEnabled();
}

void VocalArchitectProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;

    if (auto* ph = getPlayHead())
        if (auto pos = ph->getPosition())
            if (auto bpm = pos->getBpm())
                hostBpm.store (*bpm);

    const int n = buffer.getNumSamples();
    auto mainIn = getBusBuffer (buffer, true, 0);

    // Song analysis: copy mono vocal (+ beat from the sidechain) into the analysis FIFOs.
    // Must happen before the mono->stereo copy below, which can overwrite sidechain channels.
    if (analysis.isCapturing() && n <= (int) analysis.vocalScratch.size())
    {
        auto downmix = [n] (const juce::AudioBuffer<float>& b, std::vector<float>& dst)
        {
            const int chs = b.getNumChannels();
            if (chs == 0)
                return false;
            juce::FloatVectorOperations::copy (dst.data(), b.getReadPointer (0), n);
            for (int ch = 1; ch < chs; ++ch)
                juce::FloatVectorOperations::add (dst.data(), b.getReadPointer (ch), n);
            if (chs > 1)
                juce::FloatVectorOperations::multiply (dst.data(), 1.0f / (float) chs, n);
            return true;
        };

        const bool haveVocal = downmix (mainIn, analysis.vocalScratch);
        bool haveBeat = false;
        if (hasSidechain())
        {
            auto sc = getBusBuffer (buffer, true, 1);
            haveBeat = downmix (sc, analysis.beatScratch);
        }
        analysis.pushAudio (haveVocal ? analysis.vocalScratch.data() : nullptr,
                            haveBeat ? analysis.beatScratch.data() : nullptr, n);
    }

    // Mono in -> stereo out: copy the input to both sides. Otherwise pass-through.
    if (mainIn.getNumChannels() == 1 && getMainBusNumOutputChannels() > 1)
        buffer.copyFrom (1, 0, buffer, 0, 0, n);

    // Host Mode: run the loaded Waves / Slate chain on the main bus.
    if (host.isActive())
    {
        auto mainOut = getBusBuffer (buffer, false, 0);
        host.process (mainOut, midi);
    }
}

//==============================================================================
dg::SessionContext VocalArchitectProcessor::getSessionContext() const
{
    dg::SessionContext ctx;
    ctx.keyIndex = (int) state.getProperty (idKey, 9);
    ctx.scaleIndex = (int) state.getProperty (idScale, 0);
    ctx.bpm = (double) state.getProperty (idBpm, 140.0);
    if ((bool) state.getProperty (idSyncBpm, true) && hostBpm.load() > 0.0)
        ctx.bpm = hostBpm.load();
    ctx.role = dg::roleFromKey (state.getProperty (idRole, "lead").toString()).value_or (dg::VocalRole::lead);
    return ctx;
}

const dg::VocalTemplate* VocalArchitectProcessor::getSelectedTemplate() const
{
    if (auto* t = library.findById (state.getProperty (idTemplate).toString()))
        return t;
    return library.getTemplates().empty() ? nullptr : &library.getTemplates().front();
}

dg::ChainEdits VocalArchitectProcessor::getChainEdits() const
{
    auto* t = getSelectedTemplate();
    if (t == nullptr)
        return {};
    return getChainEditsFor (t->id, state.getProperty (idRole, "lead").toString());
}

dg::ChainEdits VocalArchitectProcessor::getChainEditsFor (const juce::String& templateId, const juce::String& roleKey) const
{
    dg::ChainEdits e;
    auto node = state.getChildWithName (idEdits).getChildWithProperty ("key", templateId + "/" + roleKey);
    if (! node.isValid())
        return e;

    for (auto& s : juce::StringArray::fromTokens (node.getProperty ("order").toString(), ",", ""))
        if (s.isNotEmpty()) e.order.push_back (s.getIntValue());
    for (auto& s : juce::StringArray::fromTokens (node.getProperty ("disabled").toString(), ",", ""))
        if (s.isNotEmpty()) e.disabled.insert (s.getIntValue());
    for (auto child : node)
        if (child.hasType ("Override"))
            e.overrides[child.getProperty ("key").toString()] = child.getProperty ("value").toString();
    return e;
}

void VocalArchitectProcessor::clearAllEditsFor (const juce::String& templateId)
{
    auto edits = state.getChildWithName (idEdits);
    for (int i = edits.getNumChildren(); --i >= 0;)
        if (edits.getChild (i).getProperty ("key").toString().startsWith (templateId + "/"))
            edits.removeChild (i, nullptr);
}

static juce::String editsKey (const VocalArchitectProcessor& p)
{
    auto* t = p.getSelectedTemplate();
    return t == nullptr ? juce::String() : t->id + "/" + p.state.getProperty (VocalArchitectProcessor::idRole, "lead").toString();
}

void VocalArchitectProcessor::setChainEdits (const dg::ChainEdits& e)
{
    auto key = editsKey (*this);
    if (key.isEmpty())
        return;

    auto edits = state.getOrCreateChildWithName (idEdits, nullptr);
    auto node = edits.getChildWithProperty ("key", key);
    if (! node.isValid())
    {
        node = juce::ValueTree ("Edit");
        node.setProperty ("key", key, nullptr);
        edits.appendChild (node, nullptr);
    }

    juce::StringArray order, disabled;
    for (auto i : e.order) order.add (juce::String (i));
    for (auto i : e.disabled) disabled.add (juce::String (i));
    node.setProperty ("order", order.joinIntoString (","), nullptr);
    node.setProperty ("disabled", disabled.joinIntoString (","), nullptr);

    node.removeAllChildren (nullptr);
    for (auto& [k, v] : e.overrides)
    {
        juce::ValueTree o ("Override");
        o.setProperty ("key", k, nullptr);
        o.setProperty ("value", v, nullptr);
        node.appendChild (o, nullptr);
    }
}

void VocalArchitectProcessor::resetChainEdits()
{
    auto edits = state.getChildWithName (idEdits);
    auto node = edits.getChildWithProperty ("key", editsKey (*this));
    if (node.isValid())
        edits.removeChild (node, nullptr);
}

//==============================================================================
void VocalArchitectProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    // Keep the hosted plugins' own states (tweaks made in their windows) with the session.
    auto old = state.getChildWithName ("HostedStates");
    if (old.isValid())
        state.removeChild (old, nullptr);
    if (host.isActive())
    {
        auto hs = host.saveStates();
        hs.setProperty ("chainId", host.getChainId(), nullptr);
        state.appendChild (hs, nullptr);
    }

    if (auto xml = state.createXml())
        copyXmlToBinary (*xml, dest);
}

void VocalArchitectProcessor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size))
    {
        auto restored = juce::ValueTree::fromXml (*xml);
        if (restored.hasType (state.getType()))
        {
            state.copyPropertiesAndChildrenFrom (restored, nullptr);

            if (isHostModeOn())
            {
                auto hs = state.getChildWithName ("HostedStates");
                if (hs.isValid())
                    host.setPendingStates (hs, hs.getProperty ("chainId").toString());
                // Plugin instances must be created on the message thread.
                juce::MessageManager::callAsync ([safe = juce::WeakReference<VocalArchitectProcessor> (this)]
                {
                    if (safe != nullptr)
                        safe->loadHostChain();
                });
            }
        }
    }
}

juce::AudioProcessorEditor* VocalArchitectProcessor::createEditor()
{
    return new VocalArchitectEditor (*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new VocalArchitectProcessor();
}
