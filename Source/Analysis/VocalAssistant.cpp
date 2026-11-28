#include "VocalAssistant.h"
#include "../Engine/MusicTheory.h"

namespace dg
{
//==============================================================================
// String helpers
static bool isNumChar (juce::juce_wchar c) { return juce::CharacterFunctions::isDigit (c) || c == '.'; }

static juce::String trimNumber (double v, int decimals)
{
    auto s = juce::String (v, decimals);
    if (s.containsChar ('.'))
        s = s.trimCharactersAtEnd ("0").trimCharactersAtEnd (".");
    return s;
}

VocalAssistant::Number VocalAssistant::findFrequency (const juce::String& s)
{
    for (int i = 0; i < s.length(); ++i)
    {
        if (! juce::CharacterFunctions::isDigit (s[i]) || (i > 0 && isNumChar (s[i - 1])))
            continue;
        int j = i;
        while (j < s.length() && isNumChar (s[j])) ++j;
        int k = j;
        while (k < s.length() && s[k] == ' ') ++k;
        auto rest = s.substring (k);
        if (rest.startsWith ("kHz") || rest.startsWith ("Hz"))
        {
            const bool khz = rest.startsWith ("kHz");
            Number n;
            n.value = s.substring (i, j).getDoubleValue() * (khz ? 1000.0 : 1.0);
            n.start = i;
            n.length = k - i + (khz ? 3 : 2);
            return n;
        }
    }
    return {};
}

juce::String VocalAssistant::formatFrequency (double hz)
{
    if (hz >= 1000.0)
        return trimNumber (std::round (hz / 100.0) / 10.0, 1) + " kHz";
    const double step = hz < 200.0 ? 5.0 : 10.0;
    return juce::String ((int) (std::round (hz / step) * step)) + " Hz";
}

juce::String VocalAssistant::replaceFrequency (const juce::String& s, double hz)
{
    auto n = findFrequency (s);
    return n.start < 0 ? s : s.replaceSection (n.start, n.length, formatFrequency (hz));
}

VocalAssistant::Number VocalAssistant::findSignedDb (const juce::String& s)
{
    for (int i = 0; i < s.length(); ++i)
    {
        if (s[i] != '-' && s[i] != '+')
            continue;
        int j = i + 1;
        if (j >= s.length() || ! juce::CharacterFunctions::isDigit (s[j]))
            continue;
        while (j < s.length() && isNumChar (s[j])) ++j;
        if (s.substring (j).trimStart().startsWith ("dB"))
        {
            Number n;
            n.value = s.substring (i, j).getDoubleValue();
            n.start = i;
            n.length = j - i;
            return n;
        }
    }
    return {};
}

juce::String VocalAssistant::replaceSignedDb (const juce::String& s, double db)
{
    auto n = findSignedDb (s);
    if (n.start < 0)
        return s;
    auto txt = (db > 0 ? "+" : db < 0 ? "-" : "") + trimNumber (std::abs (db), 1);
    return s.replaceSection (n.start, n.length, txt);
}

juce::String VocalAssistant::shiftGainReduction (const juce::String& s, double delta)
{
    auto pos = s.indexOf ("dB GR");
    if (pos < 0)
        return s;
    // walk back over "a-b " / "a+ " / "a "
    int end = pos;
    while (end > 0 && s[end - 1] == ' ') --end;
    int start = end;
    while (start > 0 && (isNumChar (s[start - 1]) || s[start - 1] == '-' || s[start - 1] == '+')) --start;
    auto token = s.substring (start, end);           // "3-5" or "10+" or "4"
    juce::StringArray parts = juce::StringArray::fromTokens (token, "-", "");
    juce::StringArray shifted;
    for (auto p : parts)
    {
        bool plus = p.endsWithChar ('+');
        auto v = juce::jmax (1.0, p.trimCharactersAtEnd ("+").getDoubleValue() + delta);
        shifted.add (trimNumber (v, 1) + (plus ? "+" : ""));
    }
    return s.replaceSection (start, end - start, shifted.joinIntoString ("-"));
}

VocalAssistant::Number VocalAssistant::findPercent (const juce::String& s)
{
    auto p = s.indexOfChar ('%');
    if (p <= 0)
        return {};
    int i = p;
    while (i > 0 && isNumChar (s[i - 1])) --i;
    if (i == p)
        return {};
    Number n;
    n.value = s.substring (i, p).getDoubleValue();
    n.start = i;
    n.length = p - i;
    return n;
}

juce::String VocalAssistant::replacePercent (const juce::String& s, double pct)
{
    auto n = findPercent (s);
    return n.start < 0 ? s : s.replaceSection (n.start, n.length, juce::String ((int) std::lround (juce::jlimit (0.0, 100.0, pct))));
}

VocalAssistant::Number VocalAssistant::findLevelDb (const juce::String& s)
{
    auto n = findSignedDb (s);
    if (n.start >= 0)
        return n;
    // "0 dB"
    if (s.trimStart().startsWith ("0 dB"))
    {
        Number z;
        z.value = 0.0;
        z.start = s.indexOf ("0 dB");
        z.length = 1;
        return z;
    }
    return {};
}

//==============================================================================
namespace
{
struct Ctx
{
    const ResolvedRecipe& recipe;
    VocalAssistant::Report& report;

    void add (const juce::String& key, const juce::String& target, const juce::String& before,
              const juce::String& after, const juce::String& reason)
    {
        if (before == after)
            return;
        VocalAssistant::Adjustment a;
        a.overrideKey = key;
        a.target = target;
        a.before = before;
        a.after = after;
        a.reason = reason;
        report.adjustments.push_back (std::move (a));
    }

    const ResolvedStep* stepFor (const juce::String& slot) const
    {
        for (auto& st : recipe.chain)
            if (st.slot == slot && st.enabled)
                return &st;
        return nullptr;
    }

    static juce::String label (const ResolvedStep& st, const juce::String& setting)
    {
        return st.slotLabel + " - " + st.plugin + " - " + setting;
    }
};

/** Loudest band (by relative level) of `a` between lo and hi Hz. */
float peakBand (const SpectrumAnalyzer::Result& a, float lo, float hi)
{
    float bestHz = lo, best = -1000.0f;
    for (size_t i = 0; i < a.bandHz.size(); ++i)
        if (a.bandHz[i] >= lo && a.bandHz[i] <= hi && a.relativeDb (i) > best)
        {
            best = a.relativeDb (i);
            bestHz = a.bandHz[i];
        }
    return bestHz;
}

float tilt (const SpectrumAnalyzer::Result& a)
{
    return a.rangeDb (6000.0f, 14000.0f) - a.rangeDb (1000.0f, 4000.0f);
}

juce::String khz (double hz) { return VocalAssistant::formatFrequency (hz); }
} // namespace

//==============================================================================
VocalAssistant::Report VocalAssistant::predict (const ResolvedRecipe& recipe,
                                                const SpectrumAnalyzer::Result& V,
                                                const std::optional<SpectrumAnalyzer::Result>& beatIn,
                                                const std::optional<KeyDetector::Result>& key,
                                                int curKey, int curScale)
{
    Report report;
    report.key = key;
    report.secondsAnalysed = V.seconds;
    const bool haveBeat = beatIn.has_value() && beatIn->valid;
    report.hadBeat = haveBeat;
    Ctx ctx { recipe, report };

    // ---- 0. Key
    if (key.has_value() && key->valid)
    {
        const int newScale = key->best.minor ? 0 : 1;
        if (key->best.keyIndex != curKey || newScale != curScale)
        {
            auto before = MusicTheory::spelledKey (curKey, curScale) + " " + MusicTheory::getScaleNames()[curScale];
            Adjustment a;
            a.overrideKey = "session:key";
            a.target = "Song Key / Tune";
            a.before = before;
            a.after = key->best.name();
            a.payload = juce::String (key->best.keyIndex) + "|" + juce::String (newScale);
            a.reason = "Detected " + key->best.name() + " (" + key->confidence + " confidence, runner-up " + key->runnerUp.name()
                     + "). Waves Tune Real-Time will snap to these notes.";
            report.adjustments.push_back (a);
        }
    }

    if (! V.valid)
    {
        report.mixNotes.add ("No vocal signal was detected on the plugin input. Play the vocal track while analysing.");
        return report;
    }

    const SpectrumAnalyzer::Result* B = haveBeat ? &*beatIn : nullptr;

    // ---- 1. Cleanup EQ: HPF from where the voice really starts
    if (auto* st = ctx.stepFor ("cleanupEq"))
    {
        float peak = -1000.0f;
        for (size_t i = 0; i < V.bandHz.size(); ++i)
            if (V.bandHz[i] >= 100.0f && V.bandHz[i] <= 1000.0f)
                peak = juce::jmax (peak, V.relativeDb (i));
        float startHz = 250.0f;
        for (size_t i = 0; i < V.bandHz.size(); ++i)
            if (V.bandHz[i] >= 60.0f && V.relativeDb (i) >= peak - 12.0f) { startHz = V.bandHz[i]; break; }
        const double hpf = juce::jlimit (60.0, 220.0, 0.75 * startHz);

        for (auto& [name, value] : st->settings)
            if (value.contains ("HPF") || name.containsIgnoreCase ("HPF"))
            {
                auto cur = findFrequency (value);
                if (cur.start >= 0 && std::abs (std::log2 (hpf / cur.value)) > 0.25)
                    ctx.add (ChainEdits::chainKey (st->templateIndex, name), Ctx::label (*st, name), value, replaceFrequency (value, hpf),
                             "The voice's low end starts around " + khz (startHz) + ". Cut below it without thinning the tone.");
                break;
            }

        // ---- 2. Low-mid clash (mud)
        float clashHz = 0.0f, clashScore = -1000.0f;
        for (size_t i = 0; i < V.bandHz.size(); ++i)
        {
            if (V.bandHz[i] < 160.0f || V.bandHz[i] > 650.0f)
                continue;
            float score = B != nullptr ? juce::jmin (V.relativeDb (i), B->relativeDb ((size_t) B->bandIndexFor (V.bandHz[i])))
                                       : V.relativeDb (i) - 0.5f * (V.relativeDb (i > 0 ? i - 1 : i) + V.relativeDb (juce::jmin (i + 1, V.bandHz.size() - 1)));
            if (score > clashScore) { clashScore = score; clashHz = V.bandHz[i]; }
        }
        if (clashHz > 0.0f && (B != nullptr || clashScore > 2.0f))
            for (auto& [name, value] : st->settings)
            {
                auto f = findFrequency (value);
                auto g = findSignedDb (value);
                if (value.contains ("bell") && f.start >= 0 && f.value >= 150.0 && f.value <= 700.0 && (g.start < 0 || g.value < 0.0))
                {
                    auto after = replaceFrequency (value, clashHz);
                    if (B != nullptr && clashScore > 3.0f && g.start >= 0)
                        after = replaceSignedDb (after, juce::jmax (-6.0, g.value - 1.0));
                    if (std::abs (std::log2 (clashHz / f.value)) > 0.15 || after != replaceFrequency (value, clashHz))
                        ctx.add (ChainEdits::chainKey (st->templateIndex, name), Ctx::label (*st, name), value, after,
                                 B != nullptr ? "Vocal and beat both pile up around " + khz (clashHz) + ". The cut goes where they fight."
                                              : "The vocal has a low-mid build-up around " + khz (clashHz) + ".");
                    break;
                }
            }

        // ---- 3. Harshness band
        const float harshHz = peakBand (V, 2000.0f, 5500.0f);
        for (auto& [name, value] : st->settings)
        {
            auto f = findFrequency (value);
            if (value.contains ("dynamic") && f.start >= 0 && f.value >= 2000.0 && f.value <= 5500.0)
            {
                if (std::abs (std::log2 (harshHz / f.value)) > 0.15)
                    ctx.add (ChainEdits::chainKey (st->templateIndex, name), Ctx::label (*st, name), value, replaceFrequency (value, harshHz),
                             "The vocal's harshest area is around " + khz (harshHz) + ". The dynamic band follows it.");
                break;
            }
        }
    }

    // ---- 4. Presence pocket in the beat
    if (B != nullptr)
    {
        float pocketHz = 3000.0f, lowest = 1000.0f;
        for (size_t i = 0; i < B->bandHz.size(); ++i)
            if (B->bandHz[i] >= 1500.0f && B->bandHz[i] <= 6000.0f && B->relativeDb (i) < lowest)
            {
                lowest = B->relativeDb (i);
                pocketHz = B->bandHz[i];
            }
        const float denseHz = peakBand (*B, 1500.0f, 6000.0f);

        if (auto* st = ctx.stepFor ("toneEq"))
            for (auto& [name, value] : st->settings)
            {
                auto f = findFrequency (value);
                auto g = findSignedDb (value);
                if (f.start >= 0 && g.start >= 0 && g.value > 0.0 && f.value >= 1200.0 && f.value <= 6000.0)
                {
                    if (std::abs (std::log2 (pocketHz / f.value)) > 0.2)
                        ctx.add (ChainEdits::chainKey (st->templateIndex, name), Ctx::label (*st, name), value, replaceFrequency (value, pocketHz),
                                 "The beat is quietest around " + khz (pocketHz) + " in the presence range, so the boost goes there.");
                    break;
                }
            }

        if (std::abs (std::log2 (denseHz / pocketHz)) > 0.5)
            report.mixNotes.add ("The beat is densest around " + khz (denseHz) + ". Dip the beat 1-2 dB there with a dynamic EQ sidechained from the vocal (an F6 band works).");
    }

    // ---- 5. De-esser frequency
    if (auto* st = ctx.stepFor ("deesser"))
    {
        const float sibHz = peakBand (V, 5500.0f, 10000.0f);
        for (auto& [name, value] : st->settings)
        {
            auto f = findFrequency (value);
            if (f.start >= 0 && f.value >= 4000.0 && (name.equalsIgnoreCase ("Frequency") || value.contains ("Threshold")))
            {
                if (std::abs (std::log2 (sibHz / f.value)) > 0.12)
                    ctx.add (ChainEdits::chainKey (st->templateIndex, name), Ctx::label (*st, name), value, replaceFrequency (value, sibHz),
                             "Sibilance on this voice peaks around " + khz (sibHz) + ".");
                break;
            }
        }
        if (V.rangeDb (5000.0f, 10000.0f) - V.rangeDb (1000.0f, 4000.0f) > -2.0f)
            report.mixNotes.add ("This voice is very sibilant. Push the de-esser for 2-3 dB more reduction than the preset suggests.");
    }

    // ---- 6. Compression amount from the vocal's dynamics
    if (auto* st = ctx.stepFor ("comp1"))
    {
        double delta = V.dynamicRangeDb > 20.0f ? 2.0 : V.dynamicRangeDb < 10.0f ? -2.0 : 0.0;
        if (std::abs (delta) > 0.5)
            for (auto& [name, value] : st->settings)
                if (value.contains ("dB GR"))
                {
                    ctx.add (ChainEdits::chainKey (st->templateIndex, name), Ctx::label (*st, name), value, shiftGainReduction (value, delta),
                             "Quiet and loud phrases are " + juce::String (V.dynamicRangeDb, 1) + " dB apart. "
                             + (delta > 0 ? "More peak control keeps it steady." : "The take is already even, so ease off to keep it natural."));
                    break;
                }
    }

    // ---- 7. Air vs the beat's brightness
    if (auto* st = ctx.stepFor ("air"))
    {
        const float vt = tilt (V);
        const float ref = B != nullptr ? tilt (*B) : -10.0f;
        double delta = vt < ref - 3.0f ? 10.0 : vt > ref + 6.0f ? -10.0 : 0.0;
        if (std::abs (delta) > 0.5)
            for (auto& [name, value] : st->settings)
            {
                auto pct = findPercent (value);
                auto db = findSignedDb (value);
                juce::String after;
                if (name.containsIgnoreCase ("High Air") && pct.start >= 0)
                    after = replacePercent (value, pct.value + delta);
                else if (name.containsIgnoreCase ("Air Band") && db.start >= 0)
                    after = replaceSignedDb (value, juce::jlimit (0.0, 5.0, db.value + delta / 10.0));
                if (after.isNotEmpty())
                {
                    ctx.add (ChainEdits::chainKey (st->templateIndex, name), Ctx::label (*st, name), value, after,
                             delta > 0 ? juce::String (B != nullptr ? "The vocal is darker than the beat up top. More air helps it cut through."
                                                                    : "The vocal is dark up top. More air helps it read.")
                                       : juce::String ("The vocal is already bright. Less air avoids harshness."));
                    break;
                }
            }
    }

    // ---- 8. Vocal level vs beat
    if (B != nullptr)
    {
        const float trim = (B->rmsDb - 2.0f) - V.rmsDb;
        if (std::abs (trim) >= 1.5f)
            ctx.add (ChainEdits::roleLevelKey(), "Vocal fader", recipe.level,
                     recipe.level.upToFirstOccurrenceOf ("  |", false, false) + "  |  trim " + (trim > 0 ? "+" : "") + juce::String (trim, 1) + " dB vs beat",
                     "Measured vocal " + juce::String (V.rmsDb, 1) + " dBFS vs beat " + juce::String (B->rmsDb, 1)
                     + " dBFS. This trim gives a starting balance; set the final level by ear.");

        // ---- 9. Space: dense beats leave less room for reverb/delay
        const double spaceDelta = B->dynamicRangeDb < 6.0f ? -2.0 : B->dynamicRangeDb > 12.0f ? 2.0 : 0.0;
        if (std::abs (spaceDelta) > 0.5)
            for (auto& bus : recipe.sends)
            {
                if (bus.type != "reverb" && bus.type != "delay")
                    continue;
                auto n = findLevelDb (bus.sendLevel);
                if (n.start < 0)
                    continue;
                auto after = replaceSignedDb (bus.sendLevel, n.value + spaceDelta);
                ctx.add (ChainEdits::sendLevelKey (bus.key), "Send - " + bus.busName, bus.sendLevel, after,
                         spaceDelta < 0 ? "The beat is dense and loud throughout. Less " + bus.type + " keeps the vocal upfront."
                                        : "The beat is sparse with lots of gaps. A bit more " + bus.type + " fills the space.");
            }
    }
    else
    {
        report.mixNotes.add ("No beat on the sidechain, so only vocal-based predictions were made. Route the beat to the plugin's sidechain input to get clash, presence-pocket, level and space predictions.");
    }

    return report;
}

} // namespace dg
