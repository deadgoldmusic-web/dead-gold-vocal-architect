#include "MusicTheory.h"

namespace dg
{
static const char* sharpNames[] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
static const char* flatNames[]  = { "C", "Db", "D", "Eb", "E", "F", "Gb", "G", "Ab", "A", "Bb", "B" };

juce::StringArray MusicTheory::getKeyNames()
{
    juce::StringArray k;
    for (int i = 0; i < 12; ++i)
        k.add (juce::String (sharpNames[i]) == flatNames[i]
                   ? juce::String (sharpNames[i])
                   : juce::String (sharpNames[i]) + " / " + flatNames[i]);
    return k;
}

const std::vector<ScaleDef>& MusicTheory::getScales()
{
    static const std::vector<ScaleDef> scales {
        { "Minor (Natural)",  "Minor",      { 0, 2, 3, 5, 7, 8, 10 }, 3 },
        { "Major",            "Major",      { 0, 2, 4, 5, 7, 9, 11 }, 0 },
        { "Harmonic Minor",   "Chromatic (custom notes)", { 0, 2, 3, 5, 7, 8, 11 }, 3 },
        { "Melodic Minor",    "Chromatic (custom notes)", { 0, 2, 3, 5, 7, 9, 11 }, 3 },
        { "Dorian",           "Chromatic (custom notes)", { 0, 2, 3, 5, 7, 9, 10 }, 10 },
        { "Phrygian",         "Chromatic (custom notes)", { 0, 1, 3, 5, 7, 8, 10 }, 8 },
        { "Lydian",           "Chromatic (custom notes)", { 0, 2, 4, 6, 7, 9, 11 }, 7 },
        { "Mixolydian",       "Chromatic (custom notes)", { 0, 2, 4, 5, 7, 9, 10 }, 5 },
        { "Minor Pentatonic", "Chromatic (custom notes)", { 0, 3, 5, 7, 10 }, 3 },
        { "Major Pentatonic", "Chromatic (custom notes)", { 0, 2, 4, 7, 9 }, 0 },
        { "Blues",            "Chromatic (custom notes)", { 0, 3, 5, 6, 7, 10 }, 3 },
        { "Chromatic",        "Chromatic",  { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11 }, 0 },
    };
    return scales;
}

juce::StringArray MusicTheory::getScaleNames()
{
    juce::StringArray names;
    for (auto& s : getScales())
        names.add (s.name);
    return names;
}

bool MusicTheory::usesFlats (int keyIndex, int scaleIndex)
{
    auto& scales = getScales();
    if (! juce::isPositiveAndBelow (scaleIndex, (int) scales.size()))
        return false;

    const int relMajor = (keyIndex + scales[(size_t) scaleIndex].relativeMajorOffset) % 12;
    // Major keys written with flats: F Bb Eb Ab Db Gb
    return relMajor == 5 || relMajor == 10 || relMajor == 3 || relMajor == 8 || relMajor == 1 || relMajor == 6;
}

juce::String MusicTheory::noteName (int pc, bool flats)
{
    pc = ((pc % 12) + 12) % 12;
    return flats ? flatNames[pc] : sharpNames[pc];
}

juce::String MusicTheory::spelledKey (int keyIndex, int scaleIndex)
{
    return noteName (keyIndex, usesFlats (keyIndex, scaleIndex));
}

juce::String MusicTheory::scaleNotes (int keyIndex, int scaleIndex)
{
    auto& scales = getScales();
    if (! juce::isPositiveAndBelow (scaleIndex, (int) scales.size()))
        return {};

    const bool flats = usesFlats (keyIndex, scaleIndex);
    juce::StringArray notes;
    for (auto i : scales[(size_t) scaleIndex].intervals)
        notes.add (noteName (keyIndex + i, flats));
    return notes.joinIntoString (" ");
}

juce::String MusicTheory::relativeKeyDescription (int keyIndex, int scaleIndex)
{
    auto& scales = getScales();
    if (! juce::isPositiveAndBelow (scaleIndex, (int) scales.size()))
        return {};

    auto& s = scales[(size_t) scaleIndex];
    if (s.name == "Minor (Natural)")
        return "Relative major: " + noteName (keyIndex + 3, usesFlats (keyIndex, scaleIndex)) + " Major";
    if (s.name == "Major")
        return "Relative minor: " + noteName (keyIndex + 9, usesFlats (keyIndex, scaleIndex)) + " Minor";
    return {};
}

int MusicTheory::keyIndexFromName (const juce::String& nameIn)
{
    auto name = nameIn.upToFirstOccurrenceOf ("/", false, false).trim();
    for (int i = 0; i < 12; ++i)
        if (name.equalsIgnoreCase (sharpNames[i]) || name.equalsIgnoreCase (flatNames[i]))
            return i;
    return -1;
}

int MusicTheory::scaleIndexFromName (const juce::String& name)
{
    auto& scales = getScales();
    for (size_t i = 0; i < scales.size(); ++i)
        if (scales[i].name.equalsIgnoreCase (name) || scales[i].name.startsWithIgnoreCase (name))
            return (int) i;
    return -1;
}

} // namespace dg
