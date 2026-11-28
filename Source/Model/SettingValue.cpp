#include "SettingValue.h"

namespace dg
{
using Kind = SettingValue::Kind;

static bool isDigit (juce::juce_wchar c) { return juce::CharacterFunctions::isDigit (c); }
static bool isAlpha (juce::juce_wchar c) { return juce::CharacterFunctions::isLetter (c); }

static juce::String trimNum (double v, int decimals)
{
    auto s = juce::String (v, decimals);
    if (s.containsChar ('.'))
        s = s.trimCharactersAtEnd ("0").trimCharactersAtEnd (".");
    if (s == "-0") s = "0";
    return s;
}

juce::StringArray SettingValue::noteValues()
{
    return { "1/1", "1/2", "1/2D", "1/4D", "1/4", "1/4T", "1/8D", "1/8", "1/8T", "1/16D", "1/16", "1/16T", "1/32", "1/64", "1/128" };
}

juce::String SettingValue::Token::format() const
{
    switch (kind)
    {
        case Kind::frequency:
            if (value >= 1000.0) return trimNum (std::round (value / 100.0) / 10.0, 1) + " kHz";
            return juce::String ((int) (std::round (value / (value < 200.0 ? 5.0 : 10.0)) * (value < 200.0 ? 5.0 : 10.0))) + " Hz";
        case Kind::gain:
        {
            auto v = std::round (value * 2.0) / 2.0;
            auto txt = trimNum (std::abs (v), 1);
            return ((v > 0.0 && explicitSign) ? "+" : v < 0.0 ? "-" : "") + txt + " dB";
        }
        case Kind::percent:       return juce::String ((int) std::lround (value)) + "%";
        case Kind::seconds:       return trimNum (std::round (value * 10.0) / 10.0, 1) + " s";
        case Kind::millis:        return juce::String ((int) std::lround (value)) + " ms";
        case Kind::q:             return trimNum (std::round (value * 10.0) / 10.0, 1);
        case Kind::ratio:         return trimNum (std::round (value * 2.0) / 2.0, 1) + ":1";
        case Kind::gainReduction:
        {
            const double d = std::round (value - originalValue);
            const auto lo = juce::jmax (0.0, grLow + d), hi = juce::jmax (lo, grHigh + d);
            juce::String txt = trimNum (lo, 1);
            if (grPlus)              txt << "+";
            else if (hi > lo + 1e-9) txt << "-" << trimNum (hi, 1);
            return txt + " " + grTail;
        }
        case Kind::cents:         return (value > 0 ? "+" : "") + juce::String ((int) std::lround (value)) + " cents";
        case Kind::slope:         return juce::String ((int) (std::round (value / 6.0) * 6.0)) + " dB/oct";
        case Kind::pan:
        {
            auto p = (int) std::lround (value);
            return p == 0 ? juce::String ("C") : (p < 0 ? "L" : "R") + juce::String (std::abs (p));
        }
        case Kind::note:          return noteValue + " = {ms:" + noteValue + "}";
        case Kind::plain:
        default:                  return trimNum (step >= 1.0 ? std::round (value) : std::round (value * 10.0) / 10.0, 1);
    }
}

juce::String SettingValue::Token::display() const
{
    if (kind == Kind::note)          return noteValue;
    if (kind == Kind::q)             return "Q " + format();
    if (kind == Kind::gainReduction) return format();
    return format();
}

//==============================================================================
juce::StringArray SettingValue::choicesFor (const juce::String& name, const juce::String& value)
{
    static const juce::StringArray sets[] = {
        { "On", "Off" }, { "Compress", "Limit" }, { "Split", "Wide" }, { "Bluey", "Blacky" },
        { "Highpass", "Bandpass" }, { "Black (E)", "Brown (G)" }, { "Plate", "Hall", "Room", "Chamber" },
        { "Vintage", "Phaser" }, { "7.5 ips", "15 ips", "30 ips" }, { "Dist 2", "Dist 3" }, { "Host", "Free" },
        { "Doubler2", "Doubler4" }, { "Off", "50Hz", "60Hz" }
    };
    const auto v = value.trim();
    if (name.equalsIgnoreCase ("Ratio"))
    {
        juce::StringArray fet { "4:1", "8:1", "12:1", "20:1", "All" };
        if (fet.contains (v, true))
            return fet;
        juce::StringArray stress { "1:1", "2:1", "3:1", "4:1", "6:1", "10:1", "20:1", "Nuke" };
        if (v.equalsIgnoreCase ("Nuke") || (v == "1:1" || v == "10:1" || v == "6:1"))
            return stress;
    }
    for (auto& s : sets)
        if (s.contains (v, true))
            return s;
    return {};
}

//==============================================================================
static juce::String wordBefore (const juce::String& s, int pos)
{
    int i = pos - 1;
    while (i >= 0 && (s[i] == ' ' || s[i] == ':' || s[i] == '~' || s[i] == '('))
        --i;
    int end = i + 1;
    while (i >= 0 && (isAlpha (s[i]) || s[i] == '-'))
        --i;
    return s.substring (i + 1, end).trim();
}

std::vector<SettingValue::Token> SettingValue::parse (const juce::String& s, const juce::String& name)
{
    std::vector<Token> out;
    const int n = s.length();
    const bool hpf = s.containsIgnoreCase ("HPF") || name.containsIgnoreCase ("HPF");
    const bool lpf = s.containsIgnoreCase ("LPF") || name.containsIgnoreCase ("LPF");

    for (int i = 0; i < n; ++i)
    {
        // pan: L60 / R100 (standalone word)
        if ((s[i] == 'L' || s[i] == 'R') && i + 1 < n && isDigit (s[i + 1]) && (i == 0 || ! isAlpha (s[i - 1])))
        {
            int j = i + 1;
            while (j < n && isDigit (s[j])) ++j;
            if (j == n || ! isAlpha (s[j]))
            {
                Token t;
                t.kind = Kind::pan; t.start = i; t.length = j - i;
                t.value = s.substring (i + 1, j).getDoubleValue() * (s[i] == 'L' ? -1.0 : 1.0);
                t.min = -100; t.max = 100; t.step = 1; t.caption = "PAN";
                out.push_back (t);
                i = j - 1;
                continue;
            }
        }

        if (! isDigit (s[i]) || (i > 0 && (isDigit (s[i - 1]) || s[i - 1] == '.')))
            continue;

        // number (with optional sign directly before it)
        int start = i;
        bool sign = false;
        if (i > 0 && (s[i - 1] == '-' || s[i - 1] == '+') && (i == 1 || s[i - 2] == ' ' || s[i - 2] == '(' || s[i - 2] == ','))
        {
            start = i - 1;
            sign = true;
        }
        int j = i;
        while (j < n && (isDigit (s[j]) || s[j] == '.')) ++j;
        double v = s.substring (start, j).getDoubleValue();
        auto rest = s.substring (j);
        auto restTrim = rest.trimStart();
        const int restOffset = j + (rest.length() - restTrim.length());

        // note value: "1/8D = 321.4 ms"
        if (rest.startsWith ("/"))
        {
            int k = j + 1;
            while (k < n && isDigit (s[k])) ++k;
            if (k < n && (s[k] == 'D' || s[k] == 'T')) ++k;
            auto nv = s.substring (i, k);
            auto after = s.substring (k).trimStart();
            if (noteValues().contains (nv) && after.startsWith ("="))
            {
                int m = s.indexOf (k, "ms");
                if (m > 0)
                {
                    Token t;
                    t.kind = Kind::note; t.start = i; t.length = m + 2 - i; t.noteValue = nv; t.caption = "NOTE";
                    out.push_back (t);
                    i = m + 1;
                    continue;
                }
            }
            i = k - 1;   // a plain fraction / list ("10/16/23 ms"): leave it as text
            continue;
        }
        if (rest.startsWith (":") && ! rest.startsWith (":1"))   // "Tap 1:" labels
            continue;

        Token t;
        t.start = start;
        t.value = v;
        t.explicitSign = sign;
        auto word = wordBefore (s, start);
        t.caption = word.toUpperCase();

        // GR range "3-5 dB GR" / "10+ dB GR" / "4 dB GR"
        {
            int k = j;
            double hi = v;
            if (k < n && s[k] == '-' && k + 1 < n && isDigit (s[k + 1]))
            {
                int m = k + 1;
                while (m < n && (isDigit (s[m]) || s[m] == '.')) ++m;
                hi = s.substring (k + 1, m).getDoubleValue();
                k = m;
            }
            bool plus = false;
            if (k < n && s[k] == '+' && std::abs (hi - v) < 1e-9)
            {
                plus = true;
                ++k;
            }
            auto tail = s.substring (k).trimStart();
            const int grPos = s.indexOf (k, "GR");
            if (tail.startsWith ("dB") && grPos > 0 && grPos - k <= 14)
            {
                t.kind = Kind::gainReduction;
                t.value = t.originalValue = (v + hi) * 0.5;
                t.grLow = v; t.grHigh = hi; t.grPlus = plus;
                t.grTail = s.substring (s.indexOf (k, "dB"), grPos + 2);
                t.length = grPos + 2 - start;
                t.min = 0; t.max = 24; t.step = 1; t.caption = "GR";
                out.push_back (t);
                i = start + t.length - 1;
                continue;
            }
        }

        if (restTrim.startsWith ("kHz") || restTrim.startsWith ("Hz"))
        {
            t.kind = Kind::frequency;
            t.value = v * (restTrim.startsWith ("kHz") ? 1000.0 : 1.0);
            t.length = restOffset + (restTrim.startsWith ("kHz") ? 3 : 2) - start;
            t.logScale = true;
            t.min = hpf && t.value < 1000 ? 20.0 : lpf && t.value >= 1000 ? 1000.0 : 20.0;
            t.max = hpf && t.value < 1000 ? 600.0 : 20000.0;
            if (t.caption.isEmpty() || t.caption == "BAND") t.caption = hpf && t.value < 1000 ? "HPF" : lpf ? "LPF" : "FREQ";
        }
        else if (restTrim.startsWith ("dB/oct"))
        {
            t.kind = Kind::slope; t.length = restOffset + 6 - start; t.min = 6; t.max = 48; t.step = 6; t.caption = "SLOPE";
        }
        else if (restTrim.startsWith ("dB"))
        {
            t.kind = Kind::gain;
            t.length = restOffset + 2 - start;
            const auto ctx = (word + " " + name).toLowerCase();
            if (name == "__sendLevel" || name.containsIgnoreCase ("send") || (name.containsIgnoreCase ("level") && v <= -6.0))
                { t.min = -40; t.max = 0; t.caption = "LEVEL"; }
            else if (ctx.contains ("range") || ctx.contains ("threshold"))
                { t.min = -24; t.max = 0; }
            else if (ctx.contains ("drive") || ctx.contains ("input") || ctx.contains ("record"))
                { t.min = -6; t.max = 18; t.explicitSign = true; }
            else
                { t.min = -12; t.max = 12; }
            t.step = 0.5;
            if (t.caption.isEmpty() || t.caption == "BELL" || t.caption == "SHELF") t.caption = "GAIN";
        }
        else if (restTrim.startsWith ("%"))
        {
            t.kind = Kind::percent; t.length = restOffset + 1 - start; t.min = 0; t.max = 100; t.step = 1;
            if (t.caption.isEmpty()) t.caption = "AMOUNT";
        }
        else if (restTrim.startsWith ("ms"))
        {
            t.kind = Kind::millis; t.length = restOffset + 2 - start; t.min = 0; t.max = juce::jmax (200.0, v * 2.0); t.step = 1;
            if (t.caption.isEmpty()) t.caption = "TIME";
        }
        else if (restTrim.startsWith ("s") && (restTrim.length() == 1 || ! isAlpha (restTrim[1])))
        {
            t.kind = Kind::seconds; t.length = restOffset + 1 - start; t.min = 0.1; t.max = 10; t.step = 0.1;
            if (t.caption.isEmpty()) t.caption = "TIME";
        }
        else if (restTrim.startsWith ("cents"))
        {
            t.kind = Kind::cents; t.length = restOffset + 5 - start; t.min = -50; t.max = 50; t.step = 1; t.caption = "DETUNE";
        }
        else if (rest.startsWith (":1"))
        {
            t.kind = Kind::ratio; t.length = j + 2 - start; t.min = 1; t.max = 20; t.step = 0.5; t.caption = "RATIO";
        }
        else if (word.equalsIgnoreCase ("Q"))
        {
            t.kind = Kind::q; t.length = j - start; t.min = 0.1; t.max = 10; t.step = 0.1; t.caption = "Q";
        }
        else if (restTrim.startsWith ("ips") || restTrim.startsWith ("nWb"))
        {
            i = j;   // tape speed / flux: not a slider
            continue;
        }
        else
        {
            t.kind = Kind::plain;
            t.length = j - start;
            const auto nm = name.toLowerCase();
            const bool integer = std::abs (v - std::round (v)) < 1e-9;
            if ((nm == "attack" || nm == "release") && integer && v <= 7) { t.min = 1; t.max = 7; t.step = 1; }
            else if (nm.contains ("speed") || nm.contains ("transition") || nm.contains ("reduction") || nm.contains ("humanize")
                     || nm.contains ("gain") || nm.contains ("mix")) { t.min = 0; t.max = 100; t.step = 1; }
            else { t.min = 0; t.max = juce::jmax (10.0, std::ceil (v * 2.0)); t.step = integer ? 1.0 : 0.1; }
            if (t.caption.isEmpty()) t.caption = name.toUpperCase();
        }

        if (t.length <= 0)
            continue;
        t.min = juce::jmin (t.min, t.value);
        t.max = juce::jmax (t.max, t.value);
        t.originalValue = t.value;
        out.push_back (t);
        i = start + t.length - 1;
    }
    return out;
}

juce::String SettingValue::rebuild (const juce::String& original, const std::vector<Token>& tokens)
{
    juce::String out;
    int pos = 0;
    for (auto& t : tokens)
    {
        out << original.substring (pos, t.start) << (t.dirty ? t.format() : original.substring (t.start, t.start + t.length));
        pos = t.start + t.length;
    }
    out << original.substring (pos);
    return out;
}

} // namespace dg
