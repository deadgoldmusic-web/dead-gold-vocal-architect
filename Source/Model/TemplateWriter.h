#pragma once

#include "TemplateLibrary.h"
#include "../Engine/RecipeBuilder.h"

namespace dg
{
/** "Save as My Template": bakes the user's edits into a new template.

    Starts from the base template's original JSON (so tokens such as
    {ms:1/4} and {key} stay live), then per role:
      - applies setting overrides (accepted AI Assistant changes, send
        levels, fader level) to the matching settings,
      - marks switched-off cards "enabled": false,
      - reorders the chain to the user's card order.
    The result is a normal template file in the user Templates folder. */
class TemplateWriter
{
public:
    using RoleEdits = std::array<ChainEdits, numVocalRoles>;

    /** "user-my-vocal-01"-style id that doesn't clash with anything in the library. */
    static juce::String makeId (const juce::String& name, const TemplateLibrary&);

    static juce::var build (const VocalTemplate& base, const RoleEdits& edits,
                            const juce::String& id, const juce::String& name, const juce::String& notes);

    /** Writes { schemaVersion, templates: [ t ] } to <user Templates>/<id>.json. */
    static juce::Result save (const juce::var& templateObject, juce::File& writtenTo);

    /** Rename in place (display name only; the id and file stay). */
    static juce::Result rename (const VocalTemplate&, const juce::String& newName);
};

} // namespace dg
