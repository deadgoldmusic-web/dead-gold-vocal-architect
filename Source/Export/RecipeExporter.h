#pragma once

#include "../Engine/RecipeBuilder.h"

namespace dg
{
class RecipeExporter
{
public:
    /** Plain-text recipe (also used for the on-screen preview). */
    static juce::String toText (const ResolvedRecipe&);

    /** Resolved recipe as JSON (delay times in ms already computed). */
    static juce::var toVar (const ResolvedRecipe&);
    static juce::String toJson (const ResolvedRecipe&);

    /** Printable PDF. */
    static juce::MemoryBlock toPdf (const ResolvedRecipe&);

    /** Suggested file name: "Dead Gold - <style> - Lead - F# Minor - 140bpm" */
    static juce::String suggestedFileName (const ResolvedRecipe&);
};

} // namespace dg
