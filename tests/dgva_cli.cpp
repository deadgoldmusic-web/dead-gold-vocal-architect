// dgva_cli - validate templates.json and print/export recipes without a DAW.
//
//   dgva_cli validate <templates.json> <palette.json>
//   dgva_cli print    <templates.json> <palette.json> <id> [role] [key] [scale] [bpm]
//   dgva_cli export   <templates.json> <palette.json> <id> <role> <key> <scale> <bpm> <outDir>
//   dgva_cli list     <templates.json>

#include "Model/TemplateLibrary.h"
#include "Model/Palette.h"
#include "Engine/RecipeBuilder.h"
#include "Engine/MusicTheory.h"
#include "Export/RecipeExporter.h"

#include <iostream>

using namespace dg;

static int validate (const TemplateLibrary& lib, const Palette& palette)
{
    int problems = 0;
    auto report = [&problems] (const juce::String& msg) { std::cout << "  ! " << msg << "\n"; ++problems; };

    for (auto& e : lib.getErrors())
        report (e);

    const auto order = canonicalSlotOrder();
    const juce::StringArray requiredSlots { "tune", "cleanupEq", "comp1", "comp2", "toneEq", "deesser", "air" };
    juce::StringArray seenIds;

    auto checkStep = [&] (const juce::String& ctx, const ChainStep& s)
    {
        auto* e = palette.find (s.plugin);
        if (e == nullptr)               report (ctx + ": plugin '" + s.plugin + "' is not in palette.json");
        else
        {
            if (e->vendor != s.vendor)  report (ctx + ": '" + s.plugin + "' vendor should be '" + e->vendor + "'");
            if (e->verify)              report (ctx + ": '" + s.plugin + "' is marked verify=true (availability unconfirmed)");
        }
        if (s.settings.empty())         report (ctx + ": '" + s.plugin + "' has no settings");
        if (s.purpose.isEmpty())        report (ctx + ": '" + s.plugin + "' has no purpose");
    };

    for (auto& t : lib.getTemplates())
    {
        if (seenIds.contains (t.id)) report (t.id + ": duplicate id");
        seenIds.add (t.id);
        if (t.mixTips.size() < 3)    report (t.id + ": fewer than 3 mixTips");
        if (t.genreTags.isEmpty())   report (t.id + ": no genreTags");

        for (int ri = 0; ri < numVocalRoles; ++ri)
        {
            auto& role = t.roles[(size_t) ri];
            auto ctx = t.id + "." + roleKey ((VocalRole) ri);

            int lastCore = -1;
            juce::StringArray slots;
            for (auto& s : role.chain)
            {
                checkStep (ctx, s);
                slots.add (s.slot);
                auto idx = order.indexOf (s.slot);
                if (idx >= 0)
                {
                    if (idx < lastCore) report (ctx + ": slot '" + s.slot + "' is out of canonical order");
                    lastCore = juce::jmax (lastCore, idx);
                }
                else if (! juce::StringArray { "rider", "fx", "utility" }.contains (s.slot))
                    report (ctx + ": unknown slot '" + s.slot + "'");
            }
            for (auto& req : requiredSlots)
                if (! slots.contains (req)) report (ctx + ": missing required slot '" + req + "'");

            bool hasDelay = false, hasReverb = false;
            for (auto& bus : role.sends)
            {
                hasDelay  |= bus.type == "delay";
                hasReverb |= bus.type == "reverb";
                if (bus.sendLevel.isEmpty()) report (ctx + ".sends." + bus.key + ": no sendLevel");
                for (auto& s : bus.chain) checkStep (ctx + ".sends." + bus.key, s);
            }
            if (! hasDelay)  report (ctx + ": no delay send");
            if (! hasReverb) report (ctx + ": no reverb send");

            // Resolve once to catch bad tokens.
            SessionContext sc;
            sc.role = (VocalRole) ri;
            auto r = RecipeBuilder::build (t, sc, nullptr, &palette);
            for (auto& w : r.warnings) report (ctx + ": " + w);
        }
    }

    std::cout << lib.getTemplates().size() << " template(s), " << problems << " problem(s)\n";
    return problems == 0 ? 0 : 1;
}

int main (int argc, char* argv[])
{
    juce::StringArray args;
    for (int i = 1; i < argc; ++i) args.add (juce::CharPointer_UTF8 (argv[i]));

    if (args.size() < 2)
    {
        std::cout << "usage: dgva_cli validate|print|export|list <templates.json> [palette.json] ...\n";
        return 2;
    }

    const auto cmd = args[0];
    TemplateLibrary lib;
    lib.loadFromFile (juce::File::getCurrentWorkingDirectory().getChildFile (args[1]));

    Palette palette;
    if (args.size() > 2)
    {
        juce::String err;
        if (! palette.loadFromJson (juce::File::getCurrentWorkingDirectory().getChildFile (args[2]).loadFileAsString(), err))
        {
            std::cout << err << "\n";
            return 2;
        }
    }

    if (cmd == "list")
    {
        for (auto& t : lib.getTemplates())
            std::cout << t.id << "  |  " << t.displayName << "  |  " << t.inspiredBy << "  |  " << t.genreTags.joinIntoString (", ") << "\n";
        return 0;
    }

    if (cmd == "validate")
        return validate (lib, palette);

    if ((cmd == "print" || cmd == "export") && args.size() > 3)
    {
        auto* t = lib.findById (args[3]);
        if (t == nullptr) { std::cout << "unknown template id\n"; return 2; }

        SessionContext sc;
        if (args.size() > 4) if (auto r = roleFromKey (args[4])) sc.role = *r;
        if (args.size() > 5) sc.keyIndex = juce::jmax (0, MusicTheory::keyIndexFromName (args[5]));
        if (args.size() > 6) sc.scaleIndex = juce::jmax (0, MusicTheory::scaleIndexFromName (args[6]));
        if (args.size() > 7) sc.bpm = args[7].getDoubleValue();

        auto recipe = RecipeBuilder::build (*t, sc, nullptr, &palette);

        if (cmd == "print")
        {
            std::cout << RecipeExporter::toText (recipe);
            return 0;
        }

        auto dir = juce::File::getCurrentWorkingDirectory().getChildFile (args.size() > 8 ? args[8] : juce::String ("out"));
        dir.createDirectory();
        auto base = RecipeExporter::suggestedFileName (recipe);
        dir.getChildFile (base + ".txt").replaceWithText (RecipeExporter::toText (recipe));
        dir.getChildFile (base + ".json").replaceWithText (RecipeExporter::toJson (recipe));
        auto pdf = RecipeExporter::toPdf (recipe);
        dir.getChildFile (base + ".pdf").replaceWithData (pdf.getData(), pdf.getSize());
        std::cout << "wrote " << dir.getChildFile (base).getFullPathName() << ".{txt,json,pdf}\n";
        return 0;
    }

    std::cout << "bad arguments\n";
    return 2;
}
