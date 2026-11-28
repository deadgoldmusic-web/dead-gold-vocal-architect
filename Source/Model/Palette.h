#pragma once

#include <juce_core/juce_core.h>
#include <map>
#include <vector>

namespace dg
{
/** The allowed Waves / Slate plugin list (Resources/palette.json). Used to
    validate templates and, in Host Mode, to match installed plugins and pick
    the closest alternative the user owns. */
struct PaletteEntry
{
    juce::String name;
    juce::String vendor;
    juce::String container;      // e.g. "Virtual Mix Rack" for FG modules
    juce::StringArray roles;     // slot names this plugin can fill
    juce::StringArray scanNames; // substrings to match against installed plugin names
    bool verify = false;         // availability not confirmed
};

class Palette
{
public:
    bool loadFromJson (const juce::String& json, juce::String& error);

    const PaletteEntry* find (const juce::String& pluginName) const;
    const std::vector<PaletteEntry>& getEntries() const { return entries; }

    /** Ordered list of palette names that can stand in for the given slot. */
    juce::StringArray alternativesFor (const juce::String& slotOrSendType) const;

    /** First alternative (other than `missing`) for which isOwned returns true. */
    juce::String closestOwnedAlternative (const juce::String& missing,
                                          const juce::String& slotOrSendType,
                                          const std::function<bool (const juce::String&)>& isOwned) const;

private:
    std::vector<PaletteEntry> entries;
    std::map<juce::String, juce::StringArray> alternatives;
};

} // namespace dg
