#pragma once

#include "../Model/VocalTemplate.h"
#include "../Model/Palette.h"
#include "DelayCalculator.h"
#include <set>
#include <map>

namespace dg
{
/** What the user picked in the top bar. */
struct SessionContext
{
    int keyIndex = 9;        // A
    int scaleIndex = 0;      // Minor (Natural)
    double bpm = 140.0;
    VocalRole role = VocalRole::lead;
};

/** User edits on top of a template's chain (drag-reorder, on/off). */
struct ChainEdits
{
    std::vector<int> order;  // indices into the template chain; empty = authored order
    std::set<int> disabled;  // template chain indices switched off

    /** Setting overrides (e.g. accepted assistant predictions). Keys:
          "chain:<templateIndex>:<setting name>"
          "send:<busKey>:<chainIndex>:<setting name>"
          "send:<busKey>:level"
          "role:level" */
    std::map<juce::String, juce::String> overrides;

    static juce::String chainKey (int templateIndex, const juce::String& setting) { return "chain:" + juce::String (templateIndex) + ":" + setting; }
    static juce::String sendKey (const juce::String& bus, int chainIndex, const juce::String& setting) { return "send:" + bus + ":" + juce::String (chainIndex) + ":" + setting; }
    static juce::String sendLevelKey (const juce::String& bus) { return "send:" + bus + ":level"; }
    static juce::String roleLevelKey() { return "role:level"; }
};

struct ResolvedStep
{
    int templateIndex = -1;
    juce::String slot, slotLabel, vendor, plugin, container, purpose, notes;
    bool enabled = true;
    SettingList settings;
    juce::StringArray adjusted;   // setting names changed by overrides (shown highlighted)
    juce::String replaces;        // set when an owned alternative replaced a missing plugin

    juce::String fullPluginName() const;  // "Virtual Mix Rack > FG-116" or "CLA-76"
    juce::String vendorAndName() const;   // "Slate Digital Virtual Mix Rack > FG-116", no doubled vendor
    juce::String copyText() const;        // what the "Copy settings" button puts on the clipboard
};

struct ResolvedSend
{
    juce::String key, type, busName, sendLevel, purpose, notes;
    bool preFader = false;
    bool levelAdjusted = false;
    std::vector<ResolvedStep> chain;
};

struct ResolvedRecipe
{
    juce::String templateId, displayName, inspiredBy, vibe;
    juce::StringArray genreTags;
    VocalRole role = VocalRole::lead;
    juce::String roleName, level, pan, roleNotes;
    bool levelAdjusted = false;

    juce::String keyName, scaleName, tunerScale, scaleNotes, relativeKey;
    double bpm = 120.0;
    TuneSettings tune;

    std::vector<ResolvedStep> chain;
    std::vector<ResolvedSend> sends;
    std::vector<DelayTimeRow> delayTable;
    juce::StringArray mixTips;
    juce::StringArray warnings;    // unknown tokens, unknown plugins...
};

class RecipeBuilder
{
public:
    static ResolvedRecipe build (const VocalTemplate&, const SessionContext&,
                                 const ChainEdits* edits = nullptr,
                                 const Palette* palette = nullptr);

    /** Replaces {key} {scale} {bpm} {scaleNotes} {ms:1/8D} {s:1/2} {hz:1/4}. */
    static juce::String resolveTokens (const juce::String& text, const SessionContext&,
                                       juce::StringArray* warnings = nullptr);

    static const juce::String& disclaimer();
    static constexpr const char* tunePluginName = "Waves Tune Real-Time";
};

} // namespace dg
