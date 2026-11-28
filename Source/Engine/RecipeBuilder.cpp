#include "RecipeBuilder.h"
#include "MusicTheory.h"

namespace dg
{
//==============================================================================
juce::String ResolvedStep::fullPluginName() const
{
    return container.isNotEmpty() ? container + " > " + plugin : plugin;
}

juce::String ResolvedStep::vendorAndName() const
{
    auto name = fullPluginName();
    return name.startsWith (vendor) ? name : vendor + " " + name;
}

juce::String ResolvedStep::copyText() const
{
    juce::String s;
    s << vendorAndName() << "  [" << slotLabel << "]\n";
    if (purpose.isNotEmpty())
        s << purpose << "\n";
    for (auto& [name, value] : settings)
        s << "  " << name << ": " << value << "\n";
    if (notes.isNotEmpty())
        s << "  Note: " << notes << "\n";
    return s;
}

//==============================================================================
static juce::String formatNumber (double v)
{
    if (std::abs (v - std::round (v)) < 1.0e-9)
        return juce::String ((int) std::lround (v));
    return juce::String (v, 1);
}

juce::String RecipeBuilder::resolveTokens (const juce::String& text, const SessionContext& ctx, juce::StringArray* warnings)
{
    if (! text.containsChar ('{'))
        return text;

    juce::String out;
    auto p = text.getCharPointer();

    while (! p.isEmpty())
    {
        auto c = *p;
        if (c != '{')
        {
            out << juce::String::charToString (c);
            ++p;
            continue;
        }

        // find closing brace
        auto start = p;
        ++p;
        juce::String token;
        while (! p.isEmpty() && *p != '}')
        {
            token << juce::String::charToString (*p);
            ++p;
        }

        if (p.isEmpty())   // unterminated: copy verbatim
        {
            out << juce::String (start);
            break;
        }
        ++p; // skip '}'

        token = token.trim();
        juce::String replacement;
        bool ok = true;

        if (token == "key")             replacement = MusicTheory::spelledKey (ctx.keyIndex, ctx.scaleIndex);
        else if (token == "scale")      replacement = MusicTheory::getScaleNames()[ctx.scaleIndex];
        else if (token == "scaleNotes") replacement = MusicTheory::scaleNotes (ctx.keyIndex, ctx.scaleIndex);
        else if (token == "bpm")        replacement = formatNumber (ctx.bpm);
        else if (token.startsWith ("ms:") || token.startsWith ("s:") || token.startsWith ("hz:"))
        {
            auto kind = token.upToFirstOccurrenceOf (":", false, false);
            if (auto nv = NoteValue::parse (token.fromFirstOccurrenceOf (":", false, false)))
            {
                auto ms = nv->toMs (ctx.bpm);
                if (kind == "ms")      replacement = DelayCalculator::formatMs (ms);
                else if (kind == "s")  replacement = DelayCalculator::formatSeconds (ms);
                else                   replacement = DelayCalculator::formatHz (1000.0 / ms);
            }
            else ok = false;
        }
        else ok = false;

        if (ok)
            out << replacement;
        else
        {
            out << "{" << token << "}";
            if (warnings != nullptr)
                warnings->addIfNotAlreadyThere ("Unknown token {" + token + "}");
        }
    }
    return out;
}

//==============================================================================
static ResolvedStep resolveStep (const ChainStep& s, int index, const SessionContext& ctx,
                                 const TuneSettings& tune, const Palette* palette, juce::StringArray& warnings)
{
    ResolvedStep r;
    r.templateIndex = index;
    r.slot      = s.slot;
    r.slotLabel = slotDisplayName (s.slot);
    r.vendor    = s.vendor;
    r.plugin    = s.plugin;
    r.purpose   = RecipeBuilder::resolveTokens (s.purpose, ctx, &warnings);
    r.notes     = RecipeBuilder::resolveTokens (s.notes, ctx, &warnings);
    r.enabled   = s.enabled;

    if (palette != nullptr)
    {
        if (auto* e = palette->find (s.plugin))
            r.container = e->container;
        else
            warnings.addIfNotAlreadyThere ("Plugin not in palette: " + s.plugin);
    }

    // Waves Tune Real-Time: key/scale/speed come from the session + template.
    if (s.plugin == RecipeBuilder::tunePluginName)
    {
        auto hasKey = [&s] (const char* k)
        {
            for (auto& kv : s.settings)
                if (kv.first.equalsIgnoreCase (k))
                    return true;
            return false;
        };

        auto& scaleDef = MusicTheory::getScales()[(size_t) ctx.scaleIndex];
        if (! hasKey ("Key"))             r.settings.emplace_back ("Key", MusicTheory::spelledKey (ctx.keyIndex, ctx.scaleIndex));
        if (! hasKey ("Scale"))           r.settings.emplace_back ("Scale", scaleDef.tunerName);
        if (! hasKey ("Speed"))           r.settings.emplace_back ("Speed", formatNumber (tune.speed));
        if (! hasKey ("Note Transition")) r.settings.emplace_back ("Note Transition", formatNumber (tune.noteTransition));
        if (! hasKey ("Humanize"))        r.settings.emplace_back ("Humanize", formatNumber (tune.humanize) + "%");
        if (! hasKey ("Scale Notes"))     r.settings.emplace_back ("Scale Notes", MusicTheory::scaleNotes (ctx.keyIndex, ctx.scaleIndex));
    }

    for (auto& [name, value] : s.settings)
        r.settings.emplace_back (name, RecipeBuilder::resolveTokens (value, ctx, &warnings));

    return r;
}

ResolvedRecipe RecipeBuilder::build (const VocalTemplate& t, const SessionContext& ctxIn,
                                     const ChainEdits* edits, const Palette* palette)
{
    SessionContext ctx = ctxIn;
    ctx.keyIndex   = juce::jlimit (0, 11, ctx.keyIndex);
    ctx.scaleIndex = juce::jlimit (0, (int) MusicTheory::getScales().size() - 1, ctx.scaleIndex);
    ctx.bpm        = juce::jlimit (DelayCalculator::minBpm, DelayCalculator::maxBpm, ctx.bpm);

    const auto& role = t.role (ctx.role);

    ResolvedRecipe r;
    r.templateId  = t.id;
    r.displayName = t.displayName;
    r.inspiredBy  = t.inspiredBy;
    r.vibe        = t.vibe;
    r.genreTags   = t.genreTags;
    r.role        = ctx.role;
    r.roleName    = roleDisplayName (ctx.role);
    r.level       = role.level;
    r.pan         = role.pan;
    r.roleNotes   = role.notes;

    r.keyName     = MusicTheory::spelledKey (ctx.keyIndex, ctx.scaleIndex);
    r.scaleName   = MusicTheory::getScaleNames()[ctx.scaleIndex];
    r.tunerScale  = MusicTheory::getScales()[(size_t) ctx.scaleIndex].tunerName;
    r.scaleNotes  = MusicTheory::scaleNotes (ctx.keyIndex, ctx.scaleIndex);
    r.relativeKey = MusicTheory::relativeKeyDescription (ctx.keyIndex, ctx.scaleIndex);
    r.bpm         = ctx.bpm;
    r.tune        = role.tuneOverride ? applyTuneOverride (t.tune, *role.tuneOverride) : t.tune;

    // Chain order: user order (if valid) followed by any indices it forgot.
    std::vector<int> order;
    const int n = (int) role.chain.size();
    if (edits != nullptr)
        for (auto i : edits->order)
            if (juce::isPositiveAndBelow (i, n) && std::find (order.begin(), order.end(), i) == order.end())
                order.push_back (i);
    for (int i = 0; i < n; ++i)
        if (std::find (order.begin(), order.end(), i) == order.end())
            order.push_back (i);

    auto applyOverrides = [edits, &ctx, &r] (ResolvedStep& st, const std::function<juce::String (const juce::String&)>& keyFor)
    {
        if (edits == nullptr || edits->overrides.empty())
            return;
        for (auto& kv : st.settings)
            if (auto it = edits->overrides.find (keyFor (kv.first)); it != edits->overrides.end())
            {
                kv.second = resolveTokens (it->second, ctx, &r.warnings);   // keeps {ms:1/8D} BPM-synced
                st.adjusted.add (kv.first);
            }
    };

    if (edits != nullptr)
        if (auto it = edits->overrides.find (ChainEdits::roleLevelKey()); it != edits->overrides.end())
        {
            r.level = it->second;
            r.levelAdjusted = true;
        }

    for (auto i : order)
    {
        auto step = resolveStep (role.chain[(size_t) i], i, ctx, r.tune, palette, r.warnings);
        if (edits != nullptr && edits->disabled.count (i) > 0)
            step.enabled = false;
        applyOverrides (step, [i] (const juce::String& name) { return ChainEdits::chainKey (i, name); });
        r.chain.push_back (std::move (step));
    }

    for (auto& bus : role.sends)
    {
        ResolvedSend s;
        s.key       = bus.key;
        s.type      = bus.type;
        s.busName   = bus.busName;
        s.sendLevel = bus.sendLevel;
        s.purpose   = resolveTokens (bus.purpose, ctx, &r.warnings);
        s.notes     = resolveTokens (bus.notes, ctx, &r.warnings);
        s.preFader  = bus.preFader;
        if (edits != nullptr)
            if (auto it = edits->overrides.find (ChainEdits::sendLevelKey (bus.key)); it != edits->overrides.end())
            {
                s.sendLevel = it->second;
                s.levelAdjusted = true;
            }
        int i = 0;
        for (auto& step : bus.chain)
        {
            auto st = resolveStep (step, i, ctx, r.tune, palette, r.warnings);
            const auto busKey = bus.key;
            const int ci = i;
            applyOverrides (st, [busKey, ci] (const juce::String& name) { return ChainEdits::sendKey (busKey, ci, name); });
            s.chain.push_back (std::move (st));
            ++i;
        }
        r.sends.push_back (std::move (s));
    }

    r.delayTable = DelayCalculator::standardTable (ctx.bpm);

    for (auto& tip : t.mixTips)
        r.mixTips.add (resolveTokens (tip, ctx, &r.warnings));

    return r;
}

const juce::String& RecipeBuilder::disclaimer()
{
    static const juce::String text (
        "Dead Gold Plugins is not affiliated with or endorsed by any artist, Waves Audio, or Slate Digital. "
        "All names are trademarks of their respective owners; names are used only to describe vocal styles.");
    return text;
}

} // namespace dg
