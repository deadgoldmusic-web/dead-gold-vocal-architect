#include "TemplateWriter.h"

namespace dg
{
static juce::var deepCopy (const juce::var& v)
{
    return juce::JSON::parse (juce::JSON::toString (v, true));
}

juce::String TemplateWriter::makeId (const juce::String& name, const TemplateLibrary& lib)
{
    auto slug = name.toLowerCase().trim();
    juce::String out;
    for (auto c : slug)
        out << (juce::CharacterFunctions::isLetterOrDigit (c) ? juce::String::charToString (c) : juce::String ("-"));
    while (out.contains ("--"))
        out = out.replace ("--", "-");
    out = out.trimCharactersAtStart ("-").trimCharactersAtEnd ("-");
    if (out.isEmpty())
        out = "template";
    auto base = "user-" + out.substring (0, 40);

    auto id = base;
    for (int n = 2; lib.findById (id) != nullptr || TemplateLibrary::getUserTemplatesFolder().getChildFile (id + ".json").exists(); ++n)
        id = base + "-" + juce::String (n);
    return id;
}

juce::var TemplateWriter::build (const VocalTemplate& base, const RoleEdits& edits,
                                 const juce::String& id, const juce::String& name, const juce::String& notes)
{
    auto t = deepCopy (base.raw);
    auto* obj = t.getDynamicObject();
    if (obj == nullptr)
        return {};

    obj->setProperty ("id", id);
    obj->setProperty ("displayName", name);
    obj->setProperty ("inspiredBy", "");
    obj->setProperty ("userTemplate", true);
    obj->setProperty ("basedOn", base.userTemplate ? base.basedOn
                                                   : (base.inspiredBy.isNotEmpty() ? base.displayName + " (" + base.inspiredBy + ")" : base.displayName));
    obj->removeProperty ("artwork");   // a user template gets its own generated name cover
    if (notes.isNotEmpty())
        obj->setProperty ("vibe", notes);

    auto roles = t.getProperty ("roles", {});
    for (int ri = 0; ri < numVocalRoles; ++ri)
    {
        auto& e = edits[(size_t) ri];
        auto role = roles.getProperty (juce::Identifier (roleKey ((VocalRole) ri)), {});
        auto* roleObj = role.getDynamicObject();
        auto* chain = role.getProperty ("chain", {}).getArray();
        if (roleObj == nullptr || chain == nullptr)
            continue;

        // 1. overrides (keys use the template's original indices, so apply before reordering)
        for (auto& [key, value] : e.overrides)
        {
            auto parts = juce::StringArray::fromTokens (key, ":", "");
            if (key == ChainEdits::roleLevelKey())
            {
                roleObj->setProperty ("level", value);
            }
            else if (parts.size() >= 3 && parts[0] == "chain")
            {
                auto idx = parts[1].getIntValue();
                auto setting = key.fromFirstOccurrenceOf (parts[0] + ":" + parts[1] + ":", false, false);
                if (juce::isPositiveAndBelow (idx, chain->size()))
                    if (auto* st = (*chain)[idx].getProperty ("settings", {}).getDynamicObject())
                        st->setProperty (juce::Identifier (setting), value);
            }
            else if (parts.size() >= 3 && parts[0] == "send")
            {
                auto bus = role.getProperty ("sends", {}).getProperty (juce::Identifier (parts[1]), {});
                if (auto* busObj = bus.getDynamicObject())
                {
                    if (parts[2] == "level")
                        busObj->setProperty ("sendLevel", value);
                    else if (auto* busChain = bus.getProperty ("chain", {}).getArray())
                    {
                        auto ci = parts[2].getIntValue();
                        auto setting = key.fromFirstOccurrenceOf (parts[0] + ":" + parts[1] + ":" + parts[2] + ":", false, false);
                        if (juce::isPositiveAndBelow (ci, busChain->size()))
                            if (auto* st = (*busChain)[ci].getProperty ("settings", {}).getDynamicObject())
                                st->setProperty (juce::Identifier (setting), value);
                    }
                }
            }
        }

        // 2. switched-off cards
        for (auto idx : e.disabled)
            if (juce::isPositiveAndBelow (idx, chain->size()))
                if (auto* st = (*chain)[idx].getDynamicObject())
                    st->setProperty ("enabled", false);

        // 3. card order (indices not mentioned keep their relative order at the end)
        if (! e.order.empty())
        {
            juce::Array<juce::var> reordered;
            std::vector<bool> used ((size_t) chain->size(), false);
            for (auto idx : e.order)
                if (juce::isPositiveAndBelow (idx, chain->size()) && ! used[(size_t) idx])
                {
                    reordered.add ((*chain)[idx]);
                    used[(size_t) idx] = true;
                }
            for (int i = 0; i < chain->size(); ++i)
                if (! used[(size_t) i])
                    reordered.add ((*chain)[i]);
            roleObj->setProperty ("chain", reordered);
        }
    }
    return t;
}

juce::Result TemplateWriter::save (const juce::var& tmpl, juce::File& writtenTo)
{
    auto id = tmpl.getProperty ("id", {}).toString();
    if (id.isEmpty())
        return juce::Result::fail ("Template has no id");

    auto folder = TemplateLibrary::getUserTemplatesFolder();
    if (! folder.createDirectory())
        return juce::Result::fail ("Could not create " + folder.getFullPathName());

    auto* root = new juce::DynamicObject();
    root->setProperty ("schemaVersion", 1);
    root->setProperty ("templates", juce::Array<juce::var> { tmpl });

    writtenTo = folder.getChildFile (id + ".json");
    if (! writtenTo.replaceWithText (juce::JSON::toString (juce::var (root), false)))
        return juce::Result::fail ("Could not write " + writtenTo.getFullPathName());
    return juce::Result::ok();
}

juce::Result TemplateWriter::rename (const VocalTemplate& t, const juce::String& newName)
{
    if (! t.userTemplate || ! t.file.existsAsFile())
        return juce::Result::fail ("Only your own templates can be renamed");
    auto copy = deepCopy (t.raw);
    if (auto* o = copy.getDynamicObject())
        o->setProperty ("displayName", newName);
    juce::File written;
    return save (copy, written);
}

} // namespace dg
