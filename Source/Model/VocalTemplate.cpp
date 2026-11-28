#include "VocalTemplate.h"

namespace dg
{
//==============================================================================
juce::String roleKey (VocalRole r)
{
    switch (r)
    {
        case VocalRole::lead:    return "lead";
        case VocalRole::doubles: return "doubles";
        case VocalRole::adlibs:  return "adlibs";
        case VocalRole::bgs:     return "bgs";
    }
    return "lead";
}

juce::String roleDisplayName (VocalRole r)
{
    switch (r)
    {
        case VocalRole::lead:    return "Lead";
        case VocalRole::doubles: return "Doubles";
        case VocalRole::adlibs:  return "Adlibs";
        case VocalRole::bgs:     return "Harmonies / BGs";
    }
    return "Lead";
}

std::optional<VocalRole> roleFromKey (const juce::String& k)
{
    for (int i = 0; i < numVocalRoles; ++i)
        if (roleKey ((VocalRole) i).equalsIgnoreCase (k))
            return (VocalRole) i;
    return std::nullopt;
}

//==============================================================================
juce::StringArray canonicalSlotOrder()
{
    return { "tune", "cleanupEq", "comp1", "comp2", "toneEq", "saturation", "deesser", "air" };
}

bool isCoreSlot (const juce::String& slot)
{
    return canonicalSlotOrder().contains (slot);
}

juce::String slotDisplayName (const juce::String& slot)
{
    if (slot == "tune")       return "Tune";
    if (slot == "cleanupEq")  return "Cleanup EQ";
    if (slot == "comp1")      return "Compressor 1 (Peak)";
    if (slot == "comp2")      return "Compressor 2 (Leveling)";
    if (slot == "toneEq")     return "Tone EQ";
    if (slot == "saturation") return "Saturation / Color";
    if (slot == "deesser")    return "De-esser";
    if (slot == "air")        return "Air";
    if (slot == "rider")      return "Level Rider";
    if (slot == "fx")         return "Insert FX";
    if (slot == "utility")    return "Utility";
    return slot;
}

//==============================================================================
namespace
{
    juce::String str (const juce::var& obj, const char* name)
    {
        auto v = obj.getProperty (name, {});
        return v.isVoid() ? juce::String() : v.toString();
    }

    juce::String valueToString (const juce::var& v)
    {
        if (v.isBool())
            return (bool) v ? "On" : "Off";
        if (v.isDouble())
        {
            auto d = (double) v;
            if (std::abs (d - std::round (d)) < 1.0e-9)
                return juce::String ((juce::int64) std::llround (d));
            return juce::String (d, 2).trimCharactersAtEnd ("0");
        }
        return v.toString();
    }

    bool parseStep (const juce::var& v, ChainStep& out, const juce::String& ctx, juce::StringArray& errors)
    {
        if (! v.isObject())
        {
            errors.add (ctx + ": step is not an object");
            return false;
        }

        out.slot    = str (v, "slot");
        out.vendor  = str (v, "vendor");
        out.plugin  = str (v, "plugin");
        out.purpose = str (v, "purpose");
        out.notes   = str (v, "notes");
        out.enabled = (bool) v.getProperty ("enabled", true);

        if (out.plugin.isEmpty()) errors.add (ctx + ": missing 'plugin'");
        if (out.slot.isEmpty())   errors.add (ctx + ": missing 'slot'");

        if (auto* settings = v.getProperty ("settings", {}).getDynamicObject())
        {
            for (auto& p : settings->getProperties())
                out.settings.emplace_back (p.name.toString(), valueToString (p.value));
        }
        else
        {
            errors.add (ctx + " (" + out.plugin + "): missing 'settings' object");
        }

        return out.plugin.isNotEmpty();
    }

    bool parseRole (const juce::var& v, RoleRecipe& out, const juce::String& ctx, juce::StringArray& errors)
    {
        if (! v.isObject())
        {
            errors.add (ctx + ": role missing or not an object");
            return false;
        }

        out.level = str (v, "level");
        out.pan   = str (v, "pan");
        out.notes = str (v, "notes");

        auto tuneOverride = v.getProperty ("tune", {});
        if (tuneOverride.isObject())
            out.tuneOverride = tuneOverride;

        if (auto* chain = v.getProperty ("chain", {}).getArray())
        {
            int i = 0;
            for (auto& s : *chain)
            {
                ChainStep step;
                if (parseStep (s, step, ctx + ".chain[" + juce::String (i++) + "]", errors))
                    out.chain.push_back (std::move (step));
            }
        }
        if (out.chain.empty())
            errors.add (ctx + ": empty chain");

        if (auto* sends = v.getProperty ("sends", {}).getDynamicObject())
        {
            for (auto& p : sends->getProperties())
            {
                SendBus bus;
                bus.key       = p.name.toString();
                bus.type      = str (p.value, "type");
                bus.busName   = str (p.value, "busName");
                bus.sendLevel = str (p.value, "sendLevel");
                bus.purpose   = str (p.value, "purpose");
                bus.notes     = str (p.value, "notes");
                bus.preFader  = (bool) p.value.getProperty ("preFader", false);

                if (bus.type.isEmpty())
                    bus.type = bus.key.startsWith ("delay") ? "delay" : bus.key.startsWith ("reverb") ? "reverb" : "fx";
                if (bus.busName.isEmpty())
                    bus.busName = bus.key;

                if (auto* chain = p.value.getProperty ("chain", {}).getArray())
                {
                    int i = 0;
                    for (auto& s : *chain)
                    {
                        ChainStep step;
                        if (parseStep (s, step, ctx + ".sends." + bus.key + "[" + juce::String (i++) + "]", errors))
                            bus.chain.push_back (std::move (step));
                    }
                }
                if (bus.chain.empty())
                    errors.add (ctx + ".sends." + bus.key + ": empty chain");

                out.sends.push_back (std::move (bus));
            }
        }
        else
        {
            errors.add (ctx + ": missing 'sends'");
        }

        return ! out.chain.empty();
    }
} // namespace

TuneSettings applyTuneOverride (TuneSettings base, const juce::var& o)
{
    if (o.hasProperty ("speed"))          base.speed = (double) o["speed"];
    if (o.hasProperty ("noteTransition")) base.noteTransition = (double) o["noteTransition"];
    if (o.hasProperty ("humanize"))       base.humanize = (double) o["humanize"];
    if (o.hasProperty ("notes"))          base.notes = o["notes"].toString();
    return base;
}

bool VocalTemplate::fromVar (const juce::var& v, VocalTemplate& out, juce::StringArray& errors)
{
    if (! v.isObject())
    {
        errors.add ("template entry is not an object");
        return false;
    }

    out.id           = str (v, "id");
    out.displayName  = str (v, "displayName");
    out.inspiredBy   = str (v, "inspiredBy");
    out.vibe         = str (v, "vibe");
    out.artwork      = str (v, "artwork");
    out.accentColour = str (v, "accentColour");
    out.basedOn      = str (v, "basedOn");
    out.userTemplate = (bool) v.getProperty ("userTemplate", false);
    out.raw          = v;

    const auto ctx = out.id.isNotEmpty() ? out.id : juce::String ("<no id>");

    if (out.id.isEmpty())
    {
        errors.add ("template without 'id' skipped");
        return false;
    }
    if (out.displayName.isEmpty())
        out.displayName = out.id;

    if (auto* tags = v.getProperty ("genreTags", {}).getArray())
        for (auto& t : *tags)
            out.genreTags.add (t.toString());

    out.tune = applyTuneOverride ({}, v.getProperty ("tune", {}));

    auto roles = v.getProperty ("roles", {});
    bool ok = true;
    for (int r = 0; r < numVocalRoles; ++r)
    {
        auto key = roleKey ((VocalRole) r);
        ok = parseRole (roles.getProperty (juce::Identifier (key), {}), out.roles[(size_t) r], ctx + "." + key, errors) && ok;
    }

    if (auto* tips = v.getProperty ("mixTips", {}).getArray())
        for (auto& t : *tips)
            out.mixTips.add (t.toString());

    return ok;
}

} // namespace dg
