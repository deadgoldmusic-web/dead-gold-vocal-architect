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

/** The vocal rack, drawn as a birch-ply studio rack cabinet: every insert is a
    rack unit in chain order, followed by each send bus.

    Click a unit to open the real plugin (Host Mode) with the recipe applied;
    the VALUES button (or right-click) opens the numbers instead. */
class RackView : public juce::Component
{
public:
    void setRecipe (const ResolvedRecipe&);
    void layoutUnits (int width);

    std::function<void (const RackUnitRef&)> onUnitClicked;     // open the plugin
    std::function<void (const RackUnitRef&)> onEditValues;      // open the values panel
    std::function<void (const RackUnitRef&)> onContextMenu;
    std::function<bool (const ResolvedStep&)> isHosted;         // Host Mode: plugin loaded

    void paint (juce::Graphics&) override;
    void resized() override { woodCache = {}; }
    void mouseMove (const juce::MouseEvent&) override;
    void mouseExit (const juce::MouseEvent&) override { hover = -1; repaint(); }
    void mouseUp (const juce::MouseEvent&) override;

    static constexpr int unitH = 86, headerH = 34, gap = 3, cheekW = 26, capH = 26, railW = 16, feetH = 8;

private:
    struct Unit
    {
        RackUnitRef ref;
        ResolvedStep step;
        juce::String busType;
        juce::Rectangle<int> bounds, valuesButton;
        int number = 0;
    };
    struct Header
    {
        juce::String text;
        juce::Rectangle<int> bounds;
    };

    void paintCase (juce::Graphics&);
    void paintUnit (juce::Graphics&, const Unit&, bool hovered) const;
    void paintHeader (juce::Graphics&, const Header&) const;

    std::vector<Unit> units;
    std::vector<Header> headers;
    ResolvedRecipe recipe;
    int hover = -1;
    juce::Image woodCache;
};

} // namespace dg
