#include "TemplateLibrary.h"

namespace dg
{
juce::File TemplateLibrary::getUserDataFolder()
{
    return juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory)
#if JUCE_MAC
               .getChildFile ("Application Support")
#endif
               .getChildFile ("Dead Gold Plugins")
               .getChildFile ("Vocal Architect");
}

juce::File TemplateLibrary::getUserTemplatesFolder() { return getUserDataFolder().getChildFile ("Templates"); }
juce::File TemplateLibrary::getUserArtworkFolder()   { return getUserDataFolder().getChildFile ("Artwork"); }

void TemplateLibrary::clear()
{
    templates.clear();
    errors.clear();
}

int TemplateLibrary::loadFromJsonString (const juce::String& json, const juce::String& sourceName, const juce::File& file)
{
    juce::var root;
    auto result = juce::JSON::parse (json, root);
    if (result.failed())
    {
        errors.add (sourceName + ": JSON parse error: " + result.getErrorMessage());
        return 0;
    }

    juce::Array<juce::var> list;
    if (auto* arr = root.getProperty ("templates", {}).getArray())
        list = *arr;
    else if (root.hasProperty ("id"))
        list.add (root);
    else
    {
        errors.add (sourceName + ": no 'templates' array and not a single template");
        return 0;
    }

    int loaded = 0;
    for (auto& v : list)
    {
        VocalTemplate t;
        juce::StringArray localErrors;
        bool ok = VocalTemplate::fromVar (v, t, localErrors);

        for (auto& e : localErrors)
            errors.add (sourceName + ": " + e);

        if (! ok)
            continue;

        t.sourceFile = sourceName;
        t.file = file;

        auto existing = indexOf (t.id);
        if (existing >= 0)
            templates[(size_t) existing] = std::move (t);   // user files override factory ids
        else
            templates.push_back (std::move (t));
        ++loaded;
    }
    return loaded;
}

int TemplateLibrary::loadFromFile (const juce::File& file)
{
    return loadFromJsonString (file.loadFileAsString(), file.getFileName(), file);
}

int TemplateLibrary::loadFromFolder (const juce::File& folder)
{
    if (! folder.isDirectory())
        return 0;

    auto files = folder.findChildFiles (juce::File::findFiles, false, "*.json");
    files.sort();
    int n = 0;
    for (auto& f : files)
        n += loadFromFile (f);
    return n;
}

void TemplateLibrary::reload (const juce::String& factoryJson)
{
    clear();
    loadFromJsonString (factoryJson, "factory templates.json");
    loadFromFolder (getUserTemplatesFolder());
}

const VocalTemplate* TemplateLibrary::findById (const juce::String& id) const
{
    auto i = indexOf (id);
    return i >= 0 ? &templates[(size_t) i] : nullptr;
}

int TemplateLibrary::indexOf (const juce::String& id) const
{
    for (size_t i = 0; i < templates.size(); ++i)
        if (templates[i].id == id)
            return (int) i;
    return -1;
}

juce::File TemplateLibrary::installEditableCopy (const juce::String& factoryJson)
{
    auto folder = getUserTemplatesFolder();
    folder.createDirectory();
    getUserArtworkFolder().createDirectory();

    auto file = folder.getChildFile ("templates.json");
    if (! file.existsAsFile())
        file.replaceWithText (factoryJson);
    return file;
}

} // namespace dg
