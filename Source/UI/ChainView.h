#pragma once

#include "DeadGoldLookAndFeel.h"
#include "../Engine/RecipeBuilder.h"

namespace dg
{
/** One plugin in the insert chain: header, purpose, every setting, on/off,
    copy-to-clipboard and a drag handle for reordering. */
class ChainCard : public juce::Component,
                  public juce::DragAndDropTarget
{
public:
    ChainCard();

    void setStep (const ResolvedStep&, int displayIndex);
    int getIdealHeight (int width) const;
    int getTemplateIndex() const { return step.templateIndex; }

    std::function<void (int templateIndex, bool enabled)> onToggle;
    std::function<void (int fromTemplateIndex, int toTemplateIndex)> onReorder;
    std::function<void (const juce::String&)> onStatus;

    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;

    bool isInterestedInDragSource (const SourceDetails&) override;
    void itemDragEnter (const SourceDetails&) override { dragHover = true; repaint(); }
    void itemDragExit (const SourceDetails&) override  { dragHover = false; repaint(); }
    void itemDropped (const SourceDetails&) override;

    static constexpr int headerH = 40, nameColW = 128, pad = 12;

private:
    juce::TextLayout layoutValue (const juce::String& value, float width) const;
    juce::Rectangle<int> handleArea() const { return { 0, 0, 26, headerH }; }

    ResolvedStep step;
    int index = 0;
    bool dragHover = false;
    juce::TextButton powerButton { "ON" }, copyButton { "Copy" };
};

/** Scrollable column of ChainCards for the current recipe. */
class ChainView : public juce::Component
{
public:
    ChainView();

    void setRecipe (const ResolvedRecipe&);
    void layoutCards (int width);

    std::function<void (int templateIndex, bool enabled)> onToggle;
    std::function<void (std::vector<int> newOrder)> onReorder;
    std::function<void (const juce::String&)> onStatus;

private:
    juce::OwnedArray<ChainCard> cards;
    std::vector<int> currentOrder;
};

} // namespace dg
