// dgva_cli - validate templates.json and print/export recipes without a DAW.
//
//   dgva_cli validate <templates.json> <palette.json>
//   dgva_cli print    <templates.json> <palette.json> <id> [role] [key] [scale] [bpm]
//   dgva_cli export   <templates.json> <palette.json> <id> <role> <key> <scale> <bpm> <outDir>
//   dgva_cli list     <templates.json>
//   dgva_cli keytest                      (synthetic accuracy test over all 24 keys)
//   dgva_cli detectkey <audio file>        (wav/aiff/flac)
//   dgva_cli assist <templates.json> <palette.json> <id> <role> <vocal file> [beat file]

#include "Model/TemplateLibrary.h"
#include "Model/Palette.h"
#include "Engine/RecipeBuilder.h"
#include "Engine/MusicTheory.h"
#include "Export/RecipeExporter.h"
#include "Analysis/KeyDetector.h"
#include "Analysis/VocalAssistant.h"
#include "Model/TemplateWriter.h"
#include <juce_audio_formats/juce_audio_formats.h>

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
                    if (idx < lastCore && ! t.userTemplate)   // your own templates may use any order
                        report (ctx + ": slot '" + s.slot + "' is out of canonical order");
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

// Renders a 4-chord progression in the given key: triads with harmonics + bass.
static std::vector<float> synthProgression (int tonic, bool minor, double sr, double secondsPerChord, juce::Random& rnd)
{
    // typical loops that return to the tonic: i-VI-i-VII (minor) / I-IV-I-V (major)
    const int  rootsMin[4] = { 0, 8, 0, 10 };  const bool minorChordMin[4] = { true, false, true, false };
    const int  rootsMaj[4] = { 0, 5, 0, 7 };   const bool minorChordMaj[4] = { false, false, false, false };
    std::vector<float> out;
    const int perChord = (int) (sr * secondsPerChord);
    for (int rep = 0; rep < 2; ++rep)
        for (int c = 0; c < 4; ++c)
        {
            int root = tonic + (minor ? rootsMin[c] : rootsMaj[c]);
            bool mc = minor ? minorChordMin[c] : minorChordMaj[c];
            int notes[4] = { root + 48, root + 60, root + 60 + (mc ? 3 : 4), root + 67 };   // bass, root, 3rd, 5th
            for (int i = 0; i < perChord; ++i)
            {
                double t = i / sr, env = std::exp (-1.2 * t) * 0.8 + 0.2, v = 0.0;
                for (int n = 0; n < 4; ++n)
                {
                    double f = 440.0 * std::pow (2.0, (notes[n] - 69) / 12.0);
                    for (int h = 1; h <= 5; ++h)
                        v += std::sin (2.0 * juce::MathConstants<double>::pi * f * h * t) / (h * h) * (n == 0 ? 1.3 : 1.0);
                }
                v += (rnd.nextFloat() - 0.5) * 0.02;   // a little noise
                out.push_back ((float) (0.08 * env * v));
            }
        }
    return out;
}

static bool readMono (const juce::File& f, std::vector<float>& out, double& sr)
{
    juce::AudioFormatManager fm;
    fm.registerBasicFormats();
    std::unique_ptr<juce::AudioFormatReader> reader (fm.createReaderFor (f));
    if (reader == nullptr)
        return false;
    sr = reader->sampleRate;
    juce::AudioBuffer<float> buf ((int) reader->numChannels, (int) reader->lengthInSamples);
    reader->read (&buf, 0, (int) reader->lengthInSamples, 0, true, true);
    out.assign ((size_t) buf.getNumSamples(), 0.0f);
    for (int ch = 0; ch < buf.getNumChannels(); ++ch)
        for (int i = 0; i < buf.getNumSamples(); ++i)
            out[(size_t) i] += buf.getSample (ch, i) / (float) buf.getNumChannels();
    return true;
}

int main (int argc, char* argv[])
{
    juce::StringArray args;
    for (int i = 1; i < argc; ++i) args.add (juce::CharPointer_UTF8 (argv[i]));

    if (args.isEmpty() || (args.size() < 2 && args[0] != "keytest"))
    {
        std::cout << "usage: dgva_cli validate|print|export|list <templates.json> [palette.json] ...\n";
        return 2;
    }

    const auto cmd = args[0];

    if (cmd == "detectkey")
    {
        juce::AudioFormatManager fm;
        fm.registerBasicFormats();
        std::unique_ptr<juce::AudioFormatReader> reader (fm.createReaderFor (juce::File::getCurrentWorkingDirectory().getChildFile (args[1])));
        if (reader == nullptr) { std::cout << "cannot read audio file\n"; return 2; }
        KeyDetector kd;
        kd.reset (reader->sampleRate);
        juce::AudioBuffer<float> buf ((int) reader->numChannels, 65536);
        std::vector<float> mono (65536);
        for (juce::int64 pos = 0; pos < reader->lengthInSamples; pos += 65536)
        {
            auto n = (int) juce::jmin<juce::int64> (65536, reader->lengthInSamples - pos);
            reader->read (&buf, 0, n, pos, true, true);
            for (int i = 0; i < n; ++i)
            {
                float v = 0; for (int ch = 0; ch < buf.getNumChannels(); ++ch) v += buf.getSample (ch, i);
                mono[(size_t) i] = v / (float) buf.getNumChannels();
            }
            kd.pushSamples (mono.data(), n);
        }
        auto r = kd.getResult();
        if (! r.valid) { std::cout << "no tonal content found\n"; return 1; }
        std::cout << "Key: " << r.best.name() << "  (confidence " << r.confidence << ", r=" << juce::String (r.best.correlation, 2)
                  << ", runner-up " << r.runnerUp.name() << ", " << juce::String (r.secondsAnalysed, 1) << " s analysed)\n";
        return 0;
    }
    if (cmd == "keytest")
    {
        juce::Random rnd (42);
        int correct = 0, relative = 0, total = 0;
        for (int key = 0; key < 12; ++key)
            for (int m = 0; m < 2; ++m)
            {
                auto audio = synthProgression (key, m == 1, 44100.0, 2.0, rnd);
                KeyDetector kd;
                kd.reset (44100.0);
                kd.pushSamples (audio.data(), (int) audio.size());
                auto r = kd.getResult();
                KeyDetector::Candidate truth; truth.keyIndex = key; truth.minor = m == 1;
                bool ok = r.best.keyIndex == key && r.best.minor == (m == 1);
                int relKey = m == 1 ? (key + 3) % 12 : (key + 9) % 12;
                bool rel = ! ok && r.best.keyIndex == relKey && r.best.minor != (m == 1);
                correct += ok ? 1 : 0; relative += rel ? 1 : 0; ++total;
                std::cout << truth.name().paddedRight (' ', 10) << " -> " << r.best.name().paddedRight (' ', 10)
                          << " r=" << juce::String (r.best.correlation, 2) << " (" << r.confidence << ", runner-up "
                          << r.runnerUp.name() << ")" << (ok ? "" : rel ? "  [relative]" : "  [WRONG]") << "\n";
            }
        std::cout << correct << "/" << total << " exact, " << relative << " relative major/minor\n";
        return correct == total ? 0 : 1;
    }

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

    if (cmd == "assist" && args.size() > 5)
    {
        auto* t = lib.findById (args[3]);
        if (t == nullptr) { std::cout << "unknown template id\n"; return 2; }
        SessionContext sc;
        if (auto r = roleFromKey (args[4])) sc.role = *r;
        auto recipe = RecipeBuilder::build (*t, sc, nullptr, &palette);

        auto cwd = juce::File::getCurrentWorkingDirectory();
        std::vector<float> vocal, beat;
        double srV = 44100, srB = 44100;
        if (! readMono (cwd.getChildFile (args[5]), vocal, srV)) { std::cout << "cannot read vocal\n"; return 2; }

        SpectrumAnalyzer va; va.reset (srV); va.pushSamples (vocal.data(), (int) vocal.size());
        std::optional<SpectrumAnalyzer::Result> beatRes;
        KeyDetector kd;
        if (args.size() > 6 && readMono (cwd.getChildFile (args[6]), beat, srB))
        {
            SpectrumAnalyzer ba; ba.reset (srB); ba.pushSamples (beat.data(), (int) beat.size());
            beatRes = ba.getResult();
            kd.reset (srB); kd.pushSamples (beat.data(), (int) beat.size());
        }
        else
        {
            kd.reset (srV); kd.pushSamples (vocal.data(), (int) vocal.size());
        }

        auto report = VocalAssistant::predict (recipe, va.getResult(), beatRes, kd.getResult(), sc.keyIndex, sc.scaleIndex);
        std::cout << "Analysed " << juce::String (report.secondsAnalysed, 1) << " s of vocal" << (report.hadBeat ? " + beat" : "") << "\n\n";
        for (auto& a : report.adjustments)
            std::cout << "* " << a.target << "\n    " << a.before << "  ->  " << a.after
                      << "\n    why: " << a.reason << "\n";
        for (auto& n : report.mixNotes)
            std::cout << "note: " << n << "\n";
        return 0;
    }

    if (cmd == "mktemplate" && args.size() > 4)
    {
        // Simulates "Save as My Template" with typical edits on the lead role.
        auto* base = lib.findById (args[3]);
        if (base == nullptr) { std::cout << "unknown template id\n"; return 2; }
        TemplateWriter::RoleEdits edits;
        auto& lead = edits[0];
        lead.order = { 1, 0 };                                    // cleanup EQ before tune
        lead.disabled.insert ((int) base->role (VocalRole::lead).chain.size() - 1);   // last card off
        lead.overrides[ChainEdits::chainKey (2, "Ratio")] = "8:1";
        lead.overrides[ChainEdits::sendLevelKey ("reverb")] = "-25 dB";
        lead.overrides[ChainEdits::roleLevelKey()] = "0 dB (reference)  |  trim +1.5 dB vs beat";

        auto id = TemplateWriter::makeId (args[4], lib);
        auto t = TemplateWriter::build (*base, edits, id, args[4], "My test notes");
        juce::File written;
        auto res = TemplateWriter::save (t, written);
        if (res.failed()) { std::cout << res.getErrorMessage() << "\n"; return 1; }
        std::cout << "wrote " << written.getFullPathName() << "\n";

        TemplateLibrary mine;
        mine.loadFromFile (written);
        for (auto& e : mine.getErrors()) std::cout << "  ! " << e << "\n";
        auto* loaded = mine.findById (id);
        if (loaded == nullptr) { std::cout << "reload failed\n"; return 1; }
        SessionContext sc; sc.bpm = 120.0;
        auto r = RecipeBuilder::build (*loaded, sc, nullptr, &palette);
        std::cout << "loaded '" << loaded->displayName << "' user=" << (loaded->userTemplate ? "yes" : "no")
                  << " basedOn='" << loaded->basedOn << "' level='" << r.level << "'\n";
        for (auto& st : r.chain)
        {
            std::cout << "  " << st.slotLabel << " - " << st.plugin << (st.enabled ? "" : " (OFF)");
            for (auto& kv : st.settings) if (kv.first == "Ratio") std::cout << "  Ratio=" << kv.second;
            std::cout << "\n";
        }
        for (auto& b : r.sends)
            std::cout << "  send " << b.key << " " << b.sendLevel << "  first setting: "
                      << (b.chain.empty() || b.chain[0].settings.empty() ? juce::String() : b.chain[0].settings[1].second) << "\n";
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
