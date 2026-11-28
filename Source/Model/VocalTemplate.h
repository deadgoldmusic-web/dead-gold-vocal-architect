#pragma once

#include <juce_core/juce_core.h>
#include <array>
#include <optional>
#include <vector>

namespace dg
{
//==============================================================================
enum class VocalRole { lead = 0, doubles, adlibs, bgs };

constexpr int numVocalRoles = 4;
juce::String roleKey (VocalRole);          // "lead", "doubles", ...
juce::String roleDisplayName (VocalRole);  // "Lead", "Doubles", "Adlibs", "Harmonies / BGs"
std::optional<VocalRole> roleFromKey (const juce::String&);

//==============================================================================
/** Ordered parameter list exactly as authored in JSON. */
using SettingList = std::vector<std::pair<juce::String, juce::String>>;

struct TuneSettings
{
    double speed = 20.0;
    double noteTransition = 30.0;
    double humanize = 30.0;
    juce::String notes;
};

struct ChainStep
{
    juce::String slot;      // tune, cleanupEq, comp1, comp2, toneEq, saturation, deesser, air, rider, fx, utility
    juce::String vendor;    // "Waves" | "Slate Digital"
    juce::String plugin;    // palette name, e.g. "CLA-76", "FG-116"
    juce::String purpose;
    juce::String notes;
    bool enabled = true;
    SettingList settings;
};

struct SendBus
{
    juce::String key;       // JSON key, e.g. "delay", "delay2", "reverb", "fx"
    juce::String type;      // delay | reverb | fx
    juce::String busName;
    juce::String sendLevel;
    juce::String purpose;
    juce::String notes;
    bool preFader = false;
    std::vector<ChainStep> chain;
};

struct RoleRecipe
{
    juce::String level;
    juce::String pan;
    juce::String notes;
    std::optional<juce::var> tuneOverride;  // partial override object
    std::vector<ChainStep> chain;
    std::vector<SendBus> sends;
};

struct VocalTemplate
{
    juce::String id;
    juce::String displayName;
    juce::String inspiredBy;
    juce::String vibe;
    juce::String artwork;
    juce::String accentColour;
    juce::StringArray genreTags;
    TuneSettings tune;
    std::array<RoleRecipe, numVocalRoles> roles;
    juce::StringArray mixTips;
    juce::String sourceFile;  // where it was loaded from (factory or user file)
    juce::File file;          // the JSON file it came from (empty for the embedded factory set)
    bool userTemplate = false;   // saved with "Save as My Template"
    juce::String basedOn;        // the style it was made from
    juce::var raw;               // the original JSON object (used to save derived templates)

    const RoleRecipe& role (VocalRole r) const { return roles[(size_t) r]; }

    /** Parses one template object. Structural problems are appended to `errors`
        (prefixed with the template id); returns false if the template is unusable. */
    static bool fromVar (const juce::var& v, VocalTemplate& out, juce::StringArray& errors);
};

/** Canonical slot ordering + display labels. */
juce::StringArray canonicalSlotOrder();
juce::String slotDisplayName (const juce::String& slot);
bool isCoreSlot (const juce::String& slot);

/** Applies a partial tune override object ({speed, noteTransition, humanize, notes}) to base. */
TuneSettings applyTuneOverride (TuneSettings base, const juce::var& overrideObj);

} // namespace dg
