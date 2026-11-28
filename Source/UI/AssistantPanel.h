#pragma once

#include "DeadGoldLookAndFeel.h"
#include "../Analysis/VocalAssistant.h"

namespace dg
{
/** Overlay listing the assistant's predicted adjustments (before -> after,
    reason, checkbox) with Apply / Cancel. */
class AssistantPanel : public juce::Component
{
public:
    AssistantPanel();

    void setReport (const VocalAssistant::Report&, const juce::String& styleName, const juce::String& roleName);

    std::function<void (const std::vector<VocalAssistant::Adjustment>& selected)> onApply;
    std::function<void()> onClose;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    class List : public juce::Component
    {
    public:
        explicit List (AssistantPanel& p) : owner (p) {}
        void paint (juce::Graphics&) override;
        void mouseUp (const juce::MouseEvent&) override;
        int layout (int width);
    private:
        AssistantPanel& owner;
        std::vector<juce::Rectangle<int>> rows;
        juce::Rectangle<int> notesArea;
    };

    VocalAssistant::Report report;
    juce::String title, subtitle;
    List list { *this };
    juce::Viewport viewport;
    juce::TextButton applyButton { "Apply selected" }, allButton { "Select all" }, cancelButton { "Close" };

    friend class List;
};

} // namespace dg
