#include "Palette.h"

namespace dg
{
static juce::StringArray toStringArray (const juce::var& v)
{
    juce::StringArray out;
    if (auto* a = v.getArray())
        for (auto& s : *a)
            out.add (s.toString());
    return out;
}

bool Palette::loadFromJson (const juce::String& json, juce::String& error)
{
    juce::var root;
    auto result = juce::JSON::parse (json, root);
    if (result.failed())
    {
        error = "palette.json: " + result.getErrorMessage();
        return false;
    }

    entries.clear();
    alternatives.clear();

    if (auto* plugins = root.getProperty ("plugins", {}).getArray())
    {
        for (auto& p : *plugins)
        {
            PaletteEntry e;
            e.name      = p.getProperty ("name", {}).toString();
            e.vendor    = p.getProperty ("vendor", {}).toString();
            e.container = p.getProperty ("container", {}).toString();
            e.roles     = toStringArray (p.getProperty ("roles", {}));
            e.scanNames = toStringArray (p.getProperty ("scanNames", {}));
            e.verify    = (bool) p.getProperty ("verify", false);
            if (e.name.isNotEmpty())
                entries.push_back (std::move (e));
        }
    }

    if (auto* alts = root.getProperty ("alternatives", {}).getDynamicObject())
        for (auto& p : alts->getProperties())
            alternatives[p.name.toString()] = toStringArray (p.value);

    return true;
}

const PaletteEntry* Palette::find (const juce::String& pluginName) const
{
    for (auto& e : entries)
        if (e.name.equalsIgnoreCase (pluginName))
            return &e;
    return nullptr;
}

juce::StringArray Palette::alternativesFor (const juce::String& slot) const
{
    auto it = alternatives.find (slot);
    return it != alternatives.end() ? it->second : juce::StringArray();
}

juce::String Palette::closestOwnedAlternative (const juce::String& missing,
                                               const juce::String& slot,
                                               const std::function<bool (const juce::String&)>& isOwned) const
{
    for (auto& candidate : alternativesFor (slot))
        if (! candidate.equalsIgnoreCase (missing) && isOwned (candidate))
            return candidate;
    return {};
}

} // namespace dg
