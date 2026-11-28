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
}

bool VocalArchitectProcessor::hasSidechain() const
{
    return getBusCount (true) > 1 && getBus (true, 1) != nullptr && getBus (true, 1)->isEnabled();
}

void VocalArchitectProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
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
    dg::ChainEdits e;
    auto* t = getSelectedTemplate();
    if (t == nullptr)
        return e;

    auto key = t->id + "/" + state.getProperty (idRole, "lead").toString();
    auto node = state.getChildWithName (idEdits).getChildWithProperty ("key", key);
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
    if (auto xml = state.createXml())
        copyXmlToBinary (*xml, dest);
}

void VocalArchitectProcessor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size))
    {
        auto restored = juce::ValueTree::fromXml (*xml);
        if (restored.hasType (state.getType()))
            state.copyPropertiesAndChildrenFrom (restored, nullptr);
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
