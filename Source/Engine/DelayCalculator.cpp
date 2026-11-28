#include "DelayCalculator.h"

namespace dg
{
std::optional<NoteValue> NoteValue::parse (juce::String t)
{
    t = t.trim().toLowerCase();
    NoteValue nv;

    if (t.startsWith ("dotted"))  { nv.feel = Feel::dotted;  t = t.fromFirstOccurrenceOf ("dotted", false, false).trim(); }
    if (t.startsWith ("triplet")) { nv.feel = Feel::triplet; t = t.fromFirstOccurrenceOf ("triplet", false, false).trim(); }

    if (t.endsWithChar ('d') || t.endsWithChar ('.')) { nv.feel = Feel::dotted;  t = t.dropLastCharacters (1); }
    else if (t.endsWithChar ('t'))                    { nv.feel = Feel::triplet; t = t.dropLastCharacters (1); }

    if (! t.containsChar ('/'))
        return std::nullopt;

    auto num = t.upToFirstOccurrenceOf ("/", false, false).trim();
    auto den = t.fromFirstOccurrenceOf ("/", false, false).trim();

    if (! num.containsOnly ("0123456789") || ! den.containsOnly ("0123456789") || num.isEmpty() || den.isEmpty())
        return std::nullopt;

    nv.numerator = num.getIntValue();
    nv.denominator = den.getIntValue();
    if (nv.numerator <= 0 || nv.denominator <= 0 || nv.denominator > 256)
        return std::nullopt;

    return nv;
}

double NoteValue::beats() const
{
    double b = 4.0 * numerator / denominator;
    if (feel == Feel::dotted)  b *= 1.5;
    if (feel == Feel::triplet) b *= 2.0 / 3.0;
    return b;
}

double NoteValue::toMs (double bpm) const
{
    bpm = juce::jlimit (DelayCalculator::minBpm, DelayCalculator::maxBpm, bpm);
    return beats() * 60000.0 / bpm;
}

juce::String NoteValue::shortName() const
{
    juce::String s = juce::String (numerator) + "/" + juce::String (denominator);
    if (feel == Feel::dotted)  s << "D";
    if (feel == Feel::triplet) s << "T";
    return s;
}

juce::String NoteValue::longName() const
{
    juce::String base = juce::String (numerator) + "/" + juce::String (denominator);
    if (feel == Feel::dotted)  return "Dotted " + base;
    if (feel == Feel::triplet) return base + " Triplet";
    return base;
}

std::vector<DelayTimeRow> DelayCalculator::standardTable (double bpm)
{
    static const char* rows[] = { "1/2", "1/4D", "1/4", "1/4T", "1/8D", "1/8", "1/8T", "1/16D", "1/16", "1/16T", "1/32", "1/64" };

    std::vector<DelayTimeRow> out;
    for (auto* r : rows)
        if (auto nv = NoteValue::parse (r))
        {
            auto ms = nv->toMs (bpm);
            out.push_back ({ *nv, ms, 1000.0 / ms });
        }
    return out;
}

juce::String DelayCalculator::formatMs (double ms)
{
    return juce::String (ms, 1) + " ms";
}

juce::String DelayCalculator::formatSeconds (double ms)
{
    return juce::String (ms / 1000.0, 2) + " s";
}

juce::String DelayCalculator::formatHz (double hz)
{
    return juce::String (hz, 2) + " Hz";
}

} // namespace dg
