#pragma once

#include "DeadGoldLookAndFeel.h"
#include "../Engine/RecipeBuilder.h"

namespace dg
{
/** Right-hand panel: every send bus (delay / reverb / FX) with its plugins,
    settings and send level, plus the BPM-synced delay-time table. */
class SendsPanel : public juce::Component
{
public:
    SendsPanel();

    void setRecipe (const ResolvedRecipe&);
    void layoutContent (int width);

    std::function<void (const juce::String&)> onStatus;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    struct Block
    {
        int y = 0, h = 0;
        std::unique_ptr<juce::TextButton> copy;
    };

    juce::TextLayout makeLayout (const juce::String& text, float width, juce::Font, juce::Colour) const;
    int measureBus (const ResolvedSend&, int width) const;

    ResolvedRecipe recipe;
    std::vector<Block> blocks;
    int tableY = 0;
};

} // namespace dg
