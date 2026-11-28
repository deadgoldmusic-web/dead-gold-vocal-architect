#pragma once

#include "DeadGoldLookAndFeel.h"
#include "../Engine/RecipeBuilder.h"

namespace dg
{
/** Identifies one plugin in the recipe: an insert (by template index) or a
    plugin on a send bus (by bus key + position). */
struct RackUnitRef
{
    bool isSend = false;
    int templateIndex = -1;    // inserts
    juce::String busKey;       // sends
    int chainIndex = 0;        // sends

    juce::String overrideKey (const juce::String& setting) const
    {
        return isSend ? ChainEdits::sendKey (busKey, chainIndex, setting) : ChainEdits::chainKey (templateIndex, setting);
    }
    juce::String overridePrefix() const
    {
        return isSend ? "send:" + busKey + ":" + juce::String (chainIndex) + ":" : "chain:" + juce::String (templateIndex) + ":";
    }
    bool operator== (const RackUnitRef& o) const
    {
        return isSend == o.isSend && templateIndex == o.templateIndex && busKey == o.busKey && chainIndex == o.chainIndex;
    }
};

/** The vocal rack: every plugin drawn as a 1U hardware unit (inserts in
    chain order, then each send bus). Click a unit to edit it. */
class RackView : public juce::Component
{
public:
    void setRecipe (const ResolvedRecipe&);
    void layoutUnits (int width);

    std::function<void (const RackUnitRef&)> onUnitClicked;
    std::function<bool (const ResolvedStep&)> isHosted;   // Host Mode: draws a "LOADED" lamp

    void paint (juce::Graphics&) override;
    void mouseMove (const juce::MouseEvent&) override;
    void mouseExit (const juce::MouseEvent&) override { hover = -1; repaint(); }
    void mouseUp (const juce::MouseEvent&) override;

    static constexpr int unitH = 74, headerH = 30, gap = 6;

private:
    struct Unit
    {
        RackUnitRef ref;
        ResolvedStep step;
        juce::Rectangle<int> bounds;
        int number = 0;
    };
    struct Header
    {
        juce::String text;
        juce::Rectangle<int> bounds;
    };

    void paintUnit (juce::Graphics&, const Unit&, bool hovered) const;

    std::vector<Unit> units;
    std::vector<Header> headers;
    ResolvedRecipe recipe;
    int hover = -1;
};

} // namespace dg
