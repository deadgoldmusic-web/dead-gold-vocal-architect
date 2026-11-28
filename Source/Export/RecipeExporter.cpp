#include "RecipeExporter.h"
#include "SimplePdfWriter.h"

namespace dg
{
static juce::String bpmString (double bpm)
{
    return std::abs (bpm - std::round (bpm)) < 0.01 ? juce::String ((int) std::lround (bpm)) : juce::String (bpm, 2);
}

static juce::String header (const ResolvedRecipe& r)
{
    juce::String s = r.displayName;
    if (r.inspiredBy.isNotEmpty())
        s << "  (Inspired by " << r.inspiredBy << ")";
    return s;
}

juce::String RecipeExporter::suggestedFileName (const ResolvedRecipe& r)
{
    auto name = "Dead Gold - " + r.displayName + " - " + r.roleName + " - " + r.keyName + " " + r.scaleName
              + " - " + bpmString (r.bpm) + "bpm";
    return juce::File::createLegalFileName (name.replace ("/", "-").replace ("#", "sharp"));
}

//==============================================================================
juce::String RecipeExporter::toText (const ResolvedRecipe& r)
{
    juce::String s;
    const juce::String line (juce::String::repeatedString ("=", 72));
    const juce::String thin (juce::String::repeatedString ("-", 72));

    auto settingsBlock = [&s] (const SettingList& settings, int indent)
    {
        int w = 0;
        for (auto& kv : settings) w = juce::jmax (w, kv.first.length());
        for (auto& [k, v] : settings)
            s << juce::String::repeatedString (" ", indent) << k.paddedRight ('.', w + 3) << " " << v << "\n";
    };

    s << line << "\nDEAD GOLD VOCAL ARCHITECT  -  Vocal Chain Recipe\n" << line << "\n";
    s << "Style : " << header (r) << "\n";
    if (r.genreTags.size() > 0) s << "Tags  : " << r.genreTags.joinIntoString (", ") << "\n";
    s << "Role  : " << r.roleName << "    Key: " << r.keyName << " " << r.scaleName << "    BPM: " << bpmString (r.bpm) << "\n";
    if (r.level.isNotEmpty() || r.pan.isNotEmpty())
        s << "Level : " << r.level << "    Pan: " << r.pan << "\n";
    s << "Vibe  : " << r.vibe << "\n";
    if (r.roleNotes.isNotEmpty()) s << "Role notes: " << r.roleNotes << "\n";

    s << "\nTUNE (Waves Tune Real-Time)\n" << thin << "\n";
    s << "  Key " << r.keyName << " / Scale " << r.tunerScale << "  |  Speed " << juce::String (r.tune.speed)
      << "  |  Note Transition " << juce::String (r.tune.noteTransition) << "  |  Humanize " << juce::String (r.tune.humanize) << "%\n";
    s << "  Scale notes: " << r.scaleNotes << "\n";
    if (r.relativeKey.isNotEmpty()) s << "  " << r.relativeKey << "\n";
    if (r.tune.notes.isNotEmpty()) s << "  " << r.tune.notes << "\n";

    s << "\nINSERT CHAIN (in order)\n" << thin << "\n";
    int n = 1;
    for (auto& st : r.chain)
    {
        s << "[" << n++ << "] " << st.slotLabel << "  -  " << st.vendorAndName()
          << (st.enabled ? "" : "   (OFF)") << "\n";
        if (st.purpose.isNotEmpty()) s << "    " << st.purpose << "\n";
        settingsBlock (st.settings, 6);
        if (st.notes.isNotEmpty()) s << "      Note: " << st.notes << "\n";
        s << "\n";
    }

    s << "SENDS\n" << thin << "\n";
    for (auto& bus : r.sends)
    {
        s << "> " << bus.busName << "  [" << bus.type << "]  send " << bus.sendLevel << (bus.preFader ? " (pre-fader)" : "") << "\n";
        if (bus.purpose.isNotEmpty()) s << "  " << bus.purpose << "\n";
        for (auto& st : bus.chain)
        {
            s << "    - " << st.vendorAndName() << (st.purpose.isNotEmpty() ? ": " + st.purpose : juce::String()) << "\n";
            settingsBlock (st.settings, 8);
        }
        if (bus.notes.isNotEmpty()) s << "  Note: " << bus.notes << "\n";
        s << "\n";
    }

    s << "DELAY TIMES @ " << bpmString (r.bpm) << " BPM\n" << thin << "\n";
    for (auto& row : r.delayTable)
        s << "  " << row.note.longName().paddedRight (' ', 14) << DelayCalculator::formatMs (row.ms).paddedLeft (' ', 10)
          << "   (" << DelayCalculator::formatHz (row.hz) << ")\n";

    if (r.mixTips.size() > 0)
    {
        s << "\nMIX TIPS\n" << thin << "\n";
        for (auto& t : r.mixTips)
            s << "  * " << t << "\n";
    }

    s << "\n" << thin << "\n" << RecipeBuilder::disclaimer() << "\n";
    return s;
}

//==============================================================================
static juce::var settingsToVar (const SettingList& settings)
{
    auto* o = new juce::DynamicObject();
    for (auto& [k, v] : settings)
        o->setProperty (juce::Identifier (k), v);
    return juce::var (o);
}

static juce::var stepToVar (const ResolvedStep& st)
{
    auto* o = new juce::DynamicObject();
    o->setProperty ("slot", st.slot);
    o->setProperty ("vendor", st.vendor);
    o->setProperty ("plugin", st.plugin);
    if (st.container.isNotEmpty()) o->setProperty ("container", st.container);
    o->setProperty ("purpose", st.purpose);
    o->setProperty ("enabled", st.enabled);
    o->setProperty ("settings", settingsToVar (st.settings));
    if (st.notes.isNotEmpty()) o->setProperty ("notes", st.notes);
    return juce::var (o);
}

juce::var RecipeExporter::toVar (const ResolvedRecipe& r)
{
    auto* root = new juce::DynamicObject();
    root->setProperty ("generator", "Dead Gold Vocal Architect");
    root->setProperty ("templateId", r.templateId);
    root->setProperty ("displayName", r.displayName);
    root->setProperty ("inspiredBy", r.inspiredBy);
    root->setProperty ("vibe", r.vibe);
    root->setProperty ("role", roleKey (r.role));
    root->setProperty ("level", r.level);
    root->setProperty ("pan", r.pan);
    root->setProperty ("key", r.keyName);
    root->setProperty ("scale", r.scaleName);
    root->setProperty ("bpm", r.bpm);

    auto* tune = new juce::DynamicObject();
    tune->setProperty ("speed", r.tune.speed);
    tune->setProperty ("noteTransition", r.tune.noteTransition);
    tune->setProperty ("humanize", r.tune.humanize);
    tune->setProperty ("scaleNotes", r.scaleNotes);
    tune->setProperty ("notes", r.tune.notes);
    root->setProperty ("tune", juce::var (tune));

    juce::Array<juce::var> chain;
    for (auto& st : r.chain) chain.add (stepToVar (st));
    root->setProperty ("chain", chain);

    auto* sends = new juce::DynamicObject();
    for (auto& bus : r.sends)
    {
        auto* b = new juce::DynamicObject();
        b->setProperty ("type", bus.type);
        b->setProperty ("busName", bus.busName);
        b->setProperty ("sendLevel", bus.sendLevel);
        b->setProperty ("preFader", bus.preFader);
        b->setProperty ("purpose", bus.purpose);
        juce::Array<juce::var> bc;
        for (auto& st : bus.chain) bc.add (stepToVar (st));
        b->setProperty ("chain", bc);
        if (bus.notes.isNotEmpty()) b->setProperty ("notes", bus.notes);
        sends->setProperty (juce::Identifier (bus.key), juce::var (b));
    }
    root->setProperty ("sends", juce::var (sends));

    auto* delays = new juce::DynamicObject();
    for (auto& row : r.delayTable)
        delays->setProperty (juce::Identifier (row.note.shortName()), std::round (row.ms * 10.0) / 10.0);
    root->setProperty ("delayTimesMs", juce::var (delays));

    juce::Array<juce::var> tips;
    for (auto& t : r.mixTips) tips.add (t);
    root->setProperty ("mixTips", tips);
    root->setProperty ("disclaimer", RecipeBuilder::disclaimer());
    return juce::var (root);
}

juce::String RecipeExporter::toJson (const ResolvedRecipe& r)
{
    return juce::JSON::toString (toVar (r), false);
}

//==============================================================================
juce::MemoryBlock RecipeExporter::toPdf (const ResolvedRecipe& r)
{
    using F = SimplePdfWriter::Font;
    const SimplePdfWriter::Rgb gold { 0.70f, 0.55f, 0.12f }, ink { 0.08f, 0.08f, 0.09f }, grey { 0.38f, 0.38f, 0.40f };

    SimplePdfWriter pdf;
    pdf.setFooter (RecipeBuilder::disclaimer());

    pdf.text ("DEAD GOLD VOCAL ARCHITECT", F::bold, 9.0f, gold, 0, 2);
    pdf.text (r.displayName, F::bold, 20.0f, ink, 0, 2);
    if (r.inspiredBy.isNotEmpty())
        pdf.text ("Inspired by " + r.inspiredBy, F::regular, 10.0f, grey, 0, 4);
    pdf.text (r.roleName + "   |   " + r.keyName + " " + r.scaleName + "   |   " + bpmString (r.bpm) + " BPM"
              + (r.level.isNotEmpty() ? "   |   Level " + r.level : juce::String())
              + (r.pan.isNotEmpty() ? "   |   Pan " + r.pan : juce::String()),
              F::bold, 10.0f, ink, 0, 4);
    pdf.text (r.vibe, F::regular, 10.0f, ink, 0, 2);
    if (r.roleNotes.isNotEmpty()) pdf.text (r.roleNotes, F::regular, 9.5f, grey, 0, 2);
    pdf.rule (gold, 1.5f);

    pdf.text ("TUNE", F::bold, 11.0f, gold, 0, 2);
    pdf.text ("Key " + r.keyName + "  /  Scale " + r.tunerScale + "  /  Speed " + juce::String (r.tune.speed)
              + "  /  Note Transition " + juce::String (r.tune.noteTransition) + "  /  Humanize " + juce::String (r.tune.humanize) + "%",
              F::mono, 9.0f, ink, 8);
    pdf.text ("Scale notes: " + r.scaleNotes + (r.relativeKey.isNotEmpty() ? "   (" + r.relativeKey + ")" : juce::String()), F::mono, 9.0f, ink, 8);
    if (r.tune.notes.isNotEmpty()) pdf.text (r.tune.notes, F::regular, 9.0f, grey, 8);

    pdf.space (4);
    pdf.text ("INSERT CHAIN", F::bold, 11.0f, gold, 0, 4);
    int n = 1;
    for (auto& st : r.chain)
    {
        pdf.text (juce::String (n++) + ".  " + st.slotLabel.toUpperCase() + "   " + st.vendorAndName()
                      + (st.enabled ? "" : "   (OFF)"),
                  F::bold, 10.0f, ink, 0, 1);
        if (st.purpose.isNotEmpty()) pdf.text (st.purpose, F::regular, 9.0f, grey, 14, 1);
        for (auto& [k, v] : st.settings)
            pdf.text (k + ": " + v, F::mono, 8.5f, ink, 20, 0);
        if (st.notes.isNotEmpty()) pdf.text ("Note: " + st.notes, F::regular, 8.5f, grey, 20, 0);
        pdf.space (6);
    }

    pdf.text ("SENDS", F::bold, 11.0f, gold, 0, 4);
    for (auto& bus : r.sends)
    {
        pdf.text (bus.busName + "   (" + bus.type + ", send " + bus.sendLevel + (bus.preFader ? ", pre-fader" : "") + ")", F::bold, 10.0f, ink, 0, 1);
        if (bus.purpose.isNotEmpty()) pdf.text (bus.purpose, F::regular, 9.0f, grey, 14, 1);
        for (auto& st : bus.chain)
        {
            pdf.text (st.vendorAndName(), F::monoBold, 8.5f, ink, 20, 0);
            for (auto& [k, v] : st.settings)
                pdf.text (k + ": " + v, F::mono, 8.5f, ink, 32, 0);
        }
        if (bus.notes.isNotEmpty()) pdf.text ("Note: " + bus.notes, F::regular, 8.5f, grey, 20, 0);
        pdf.space (6);
    }

    pdf.text ("DELAY TIMES @ " + bpmString (r.bpm) + " BPM", F::bold, 11.0f, gold, 0, 4);
    for (auto& row : r.delayTable)
        pdf.text (row.note.longName().paddedRight (' ', 14) + DelayCalculator::formatMs (row.ms).paddedLeft (' ', 10)
                      + "   " + DelayCalculator::formatHz (row.hz),
                  F::mono, 8.5f, ink, 8, 0);

    if (r.mixTips.size() > 0)
    {
        pdf.space (8);
        pdf.text ("MIX TIPS", F::bold, 11.0f, gold, 0, 4);
        for (auto& t : r.mixTips)
            pdf.text (juce::String (juce::CharPointer_UTF8 ("\xe2\x80\xa2 ")) + t, F::regular, 9.0f, ink, 8, 3);
    }

    return pdf.finish();
}

} // namespace dg
