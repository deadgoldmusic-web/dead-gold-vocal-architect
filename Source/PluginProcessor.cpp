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
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true))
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
    return in == out || (in == juce::AudioChannelSet::mono() && out == juce::AudioChannelSet::stereo());
}

void VocalArchitectProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    if (auto* ph = getPlayHead())
        if (auto pos = ph->getPosition())
            if (auto bpm = pos->getBpm())
                hostBpm.store (*bpm);

    // Mono in -> stereo out: copy the input to both sides. Otherwise pass-through.
    if (getTotalNumInputChannels() == 1 && buffer.getNumChannels() > 1)
        buffer.copyFrom (1, 0, buffer, 0, 0, buffer.getNumSamples());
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
