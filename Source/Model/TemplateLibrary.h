#pragma once

#include "VocalTemplate.h"

namespace dg
{
/** Loads templates from JSON.

    Load order (later wins on matching id):
      1. Factory templates.json embedded in the binary
      2. Every *.json file in the user templates folder
         macOS:   ~/Library/Application Support/Dead Gold Plugins/Vocal Architect/Templates
         Windows: %APPDATA%\Dead Gold Plugins\Vocal Architect\Templates

    Each file may hold { "schemaVersion": 1, "templates": [...] } or a single
    template object. */
class TemplateLibrary
{
public:
    static juce::File getUserDataFolder();       // .../Dead Gold Plugins/Vocal Architect
    static juce::File getUserTemplatesFolder();  // .../Templates
    static juce::File getUserArtworkFolder();    // .../Artwork

    void clear();

    /** Adds/overrides templates from one JSON document. Returns number loaded. */
    int loadFromJsonString (const juce::String& json, const juce::String& sourceName, const juce::File& file = {});
    int loadFromFile (const juce::File& file);
    int loadFromFolder (const juce::File& folder);

    /** Factory data + user folder. `factoryJson` is the embedded templates.json. */
    void reload (const juce::String& factoryJson);

    const std::vector<VocalTemplate>& getTemplates() const { return templates; }
    const VocalTemplate* findById (const juce::String& id) const;
    int indexOf (const juce::String& id) const;

    /** Problems found while loading (parse errors, missing fields...). */
    const juce::StringArray& getErrors() const { return errors; }

    /** Writes the factory templates.json into the user folder (for editing) if
        no file with that name exists yet. Returns the file. */
    static juce::File installEditableCopy (const juce::String& factoryJson);

private:
    std::vector<VocalTemplate> templates;
    juce::StringArray errors;
};

} // namespace dg
