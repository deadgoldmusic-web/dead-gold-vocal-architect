#pragma once

#include "KeyDetector.h"
#include "SpectrumAnalyzer.h"
#include "../Engine/RecipeBuilder.h"
#include <optional>

namespace dg
{
/** Predictive mix assistant.

    Takes measurements of the vocal (and, when routed to the sidechain, the
    beat) and predicts concrete changes to the currently loaded preset:
    HPF point, where the vocal and beat clash in the low-mids, where the
    harsh/sibilant peaks are, where the beat leaves a presence pocket,
    how hard to compress, how bright to make the air, vocal level vs beat,
    and how much space (reverb/delay) a dense or sparse beat leaves room for.

    Every prediction is an Adjustment with before -> after and the reason.
    Accepted adjustments become overrides (see ChainEdits::overrides), so
    they show on the cards and in every export. Rule-based DSP analysis:
    runs offline, inside the plugin. */
class VocalAssistant
{
public:
    struct Adjustment
    {
        juce::String overrideKey;    // ChainEdits override key, or "session:key"
        juce::String target;         // "Cleanup EQ - F6 - Band 2"
        juce::String before, after;
        juce::String reason;
        juce::String payload;        // machine-readable data ("session:key": "<keyIndex>|<scaleIndex>")
        bool selected = true;
    };

    struct Report
    {
        std::optional<KeyDetector::Result> key;
        std::vector<Adjustment> adjustments;
        juce::StringArray mixNotes;   // advice that isn't a single setting (e.g. "dip the beat at 3 kHz")
        bool hadBeat = false;
        double secondsAnalysed = 0.0;
    };

    static Report predict (const ResolvedRecipe& current,
                           const SpectrumAnalyzer::Result& vocal,
                           const std::optional<SpectrumAnalyzer::Result>& beat,
                           const std::optional<KeyDetector::Result>& key,
                           int currentKeyIndex, int currentScaleIndex);

    // String helpers (public for tests)
    struct Number { double value = 0.0; int start = -1, length = 0; };
    static Number findFrequency (const juce::String&);                  // "3.1 kHz" / "240 Hz" -> Hz
    static juce::String formatFrequency (double hz);
    static juce::String replaceFrequency (const juce::String&, double hz);
    static Number findSignedDb (const juce::String&);                   // "-2.5 dB"
    static juce::String replaceSignedDb (const juce::String&, double db);
    static juce::String shiftGainReduction (const juce::String&, double deltaDb); // "3-5 dB GR" -> "5-7 dB GR"
    static Number findPercent (const juce::String&);
    static juce::String replacePercent (const juce::String&, double pct);
    static Number findLevelDb (const juce::String&);                    // "-18 dB" (send levels)
};

} // namespace dg
