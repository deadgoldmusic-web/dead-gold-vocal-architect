#pragma once

#include <juce_core/juce_core.h>
#include <optional>
#include <vector>

namespace dg
{
/** A musical note length such as 1/4, 1/8D (dotted) or 1/16T (triplet). */
struct NoteValue
{
    enum class Feel { straight, dotted, triplet };

    int numerator = 1;
    int denominator = 4;
    Feel feel = Feel::straight;

    /** Accepts "1/4", "1/8D", "1/8.", "1/8d", "1/16T", "dotted 1/8", "triplet 1/4", "2/1". */
    static std::optional<NoteValue> parse (juce::String text);

    double beats() const;                  // length in quarter-note beats
    double toMs (double bpm) const;
    juce::String shortName() const;        // "1/8D"
    juce::String longName() const;         // "Dotted 1/8"
};

struct DelayTimeRow
{
    NoteValue note;
    double ms = 0.0;
    double hz = 0.0;   // 1000 / ms : LFO rate that completes one cycle in that note length
};

class DelayCalculator
{
public:
    /** Standard table shown in the Sends panel and in exports. */
    static std::vector<DelayTimeRow> standardTable (double bpm);

    static juce::String formatMs (double ms);       // "321.4 ms"
    static juce::String formatSeconds (double ms);  // "1.29 s"
    static juce::String formatHz (double hz);       // "1.56 Hz"

    static constexpr double minBpm = 40.0, maxBpm = 240.0;
};

} // namespace dg
