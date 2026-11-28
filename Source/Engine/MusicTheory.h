#pragma once

#include <juce_core/juce_core.h>
#include <vector>

namespace dg
{
struct ScaleDef
{
    juce::String name;          // shown in the UI
    juce::String tunerName;     // what to pick in Waves Tune Real-Time's Scale menu
    std::vector<int> intervals; // semitones from the root
    int relativeMajorOffset;    // semitones from root to the relative major (for # / b spelling)
};

class MusicTheory
{
public:
    static juce::StringArray getKeyNames();          // "C", "C# / Db", ...
    static const std::vector<ScaleDef>& getScales();
    static juce::StringArray getScaleNames();

    static bool usesFlats (int keyIndex, int scaleIndex);
    static juce::String noteName (int pitchClass, bool flats);
    static juce::String spelledKey (int keyIndex, int scaleIndex);    // e.g. "F#" or "Gb"
    static juce::String scaleNotes (int keyIndex, int scaleIndex);    // "F# G# A B C# D E"
    static juce::String relativeKeyDescription (int keyIndex, int scaleIndex); // "Relative major: A Major"

    static int keyIndexFromName (const juce::String&);   // accepts "F#", "Gb", "F# / Gb"; -1 if unknown
    static int scaleIndexFromName (const juce::String&); // -1 if unknown
};

} // namespace dg
