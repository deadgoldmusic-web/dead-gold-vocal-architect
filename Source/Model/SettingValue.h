#pragma once

#include <juce_core/juce_core.h>
#include <vector>

namespace dg
{
/** Turns a recipe setting string into slider-able numbers and back.

    "240 Hz bell, -2.5 dB, Q 1.2 (static)"  -> FREQ 240 Hz | GAIN -2.5 dB | Q 1.2
    "Drive until loud words show 3-5 dB GR" -> GR 4 dB (writes "3-5 dB GR")
    "1/4 = 428.6 ms"                         -> NOTE 1/4 (writes "1/4 = {ms:1/4}", stays BPM-synced)
    The words around the numbers are kept exactly as written. */
struct SettingValue
{
    enum class Kind { frequency, gain, percent, seconds, millis, q, ratio, gainReduction, plain, cents, slope, pan, note };

    struct Token
    {
        Kind kind = Kind::plain;
        int start = 0, length = 0;    // span in the original string
        double value = 0.0;
        double min = 0.0, max = 1.0, step = 0.0;
        bool logScale = false;
        bool explicitSign = false;
        juce::String caption;          // "FREQ", "GAIN", "RANGE", "ATTACK"...
        juce::String noteValue;        // for Kind::note: "1/8D"
        bool dirty = false;            // only moved tokens are rewritten; untouched text stays as written
        double grLow = 0.0, grHigh = 0.0, originalValue = 0.0;   // gain-reduction range as written
        bool grPlus = false;           // "10+ dB GR"
        juce::String grTail;           // "dB GR" / "dB steady GR"

        juce::String format() const;   // text written back for this token
        juce::String display() const;  // short readout for the UI
    };

    static std::vector<Token> parse (const juce::String& value, const juce::String& settingName);
    static juce::String rebuild (const juce::String& original, const std::vector<Token>&);

    /** Discrete choices when the value is one of a known set (Bluey/Blacky, On/Off, 4:1/8:1/...). */
    static juce::StringArray choicesFor (const juce::String& settingName, const juce::String& value);

    static juce::StringArray noteValues();
};

} // namespace dg
