#include "PluginEditPanel.h"

namespace dg
{
static const juce::String sendLevelField ("__sendLevel");

PluginEditPanel::PluginEditPanel()
{
    viewport.setViewedComponent (&fieldHolder, false);
    viewport.setScrollBarsShown (true, false);
    addAndMakeVisible (viewport);

    backButton.onClick = [this] { if (onBack) onBack(); };
    applyButton.onClick = [this]
    {
        std::map<juce::String, juce::String> changed;
        for (auto& f : fields)
        {
            auto v = f.editor->getText().trim();
            if (v != f.original)
                changed[f.name] = v;
        }
        if (changed.empty())
        {
            if (onStatus) onStatus ("No changes to apply");
            return;
        }
        if (onApply) onApply (ref, changed);
    };
    resetButton.setTooltip ("Remove your edits (and accepted AI changes) on this plugin and go back to the template values");
    resetButton.onClick = [this] { if (onReset) onReset (ref); };
    powerButton.setClickingTogglesState (true);
    powerButton.onClick = [this] { if (onPower) onPower (ref, powerButton.getToggleState()); };
    copyButton.onClick = [this]
    {
        juce::SystemClipboard::copyTextToClipboard (step.copyText());
        if (onStatus) onStatus ("Copied " + step.plugin + " settings");
    };
    openButton.onClick = [this] { if (onOpenPlugin) onOpenPlugin (ref); };

    for (auto* b : { &backButton, &applyButton, &resetButton, &powerButton, &copyButton, &openButton })
        addAndMakeVisible (b);
}

void PluginEditPanel::show (const RackUnitRef& r, const ResolvedStep& st, const juce::String& level, bool canOpen)
{
    ref = r;
    step = st;
    if (r.isSend && st.slot != "utility")
        step.slotLabel = "Send effect";
    else if (r.isSend)
        step.slotLabel = "Send return EQ";
    sendLevel = level;
    fields.clear();
    fieldHolder.removeAllChildren();

    auto addField = [this] (const juce::String& name, const juce::String& label, const juce::String& value, bool edited)
    {
        Field f;
        f.name = name;
        f.original = value;
        f.edited = edited;
        f.label = std::make_unique<juce::Label> (juce::String(), label);
        f.label->setColour (juce::Label::textColourId, edited ? Colours::goldBright : Colours::textDim);
        f.label->setFont (juce::Font (juce::FontOptions (13.0f, edited ? juce::Font::bold : juce::Font::plain)));
        f.label->setJustificationType (juce::Justification::centredRight);
        f.editor = std::make_unique<juce::TextEditor>();
        f.editor->setText (value, false);
        f.editor->setFont (juce::Font (juce::FontOptions (14.0f)));
        f.editor->setColour (juce::TextEditor::textColourId, edited ? Colours::goldBright : Colours::text);
        f.editor->setColour (juce::TextEditor::backgroundColourId, juce::Colour (0xff0d0f0d));
        f.editor->setIndents (8, 6);
        f.editor->onReturnKey = [this] { applyButton.triggerClick(); };
        fieldHolder.addAndMakeVisible (*f.label);
        fieldHolder.addAndMakeVisible (*f.editor);
        fields.push_back (std::move (f));
    };

    if (ref.isSend && ref.chainIndex == 0 && sendLevel.isNotEmpty())
        addField (sendLevelField, "Send level", sendLevel, false);
    for (auto& [name, value] : step.settings)
        addField (name, name, value, step.adjusted.contains (name));

    powerButton.setVisible (! ref.isSend);
    powerButton.setToggleState (step.enabled, juce::dontSendNotification);
    powerButton.setButtonText (step.enabled ? "ON" : "OFF");
    openButton.setVisible (canOpen);
    resized();
    repaint();
}

void PluginEditPanel::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat();
    g.setColour (juce::Colour (0xff0c0c0e));
    g.fillRoundedRectangle (r, 8.0f);
    g.setColour (Colours::gold);
    g.drawRoundedRectangle (r.reduced (0.5f), 8.0f, 1.2f);

    auto head = getLocalBounds().reduced (16, 10).withTrimmedTop (40).removeFromTop (62);
    g.setColour (Colours::gold);
    g.setFont (juce::Font (juce::FontOptions (11.5f, juce::Font::bold)));
    g.drawText ((step.vendor + "  /  " + step.slotLabel).toUpperCase(),
                head.removeFromTop (16), juce::Justification::centredLeft, true);
    g.setColour (Colours::text);
    g.setFont (juce::Font (juce::FontOptions (22.0f, juce::Font::bold)));
    g.drawText (step.fullPluginName(), head.removeFromTop (28), juce::Justification::centredLeft, true);
    g.setColour (Colours::textDim);
    g.setFont (juce::Font (juce::FontOptions (12.5f, juce::Font::italic)));
    g.drawText (step.purpose + "   |   Gold = edited. Changes are saved with the session, exports and My Templates.",
                head, juce::Justification::centredLeft, true);
}

void PluginEditPanel::resized()
{
    auto r = getLocalBounds().reduced (16, 10);
    auto top = r.removeFromTop (32);
    backButton.setBounds (top.removeFromLeft (96));
    if (powerButton.isVisible())
        powerButton.setBounds (top.removeFromRight (58));
    top.removeFromRight (6);
    copyButton.setBounds (top.removeFromRight (64));
    if (openButton.isVisible())
    {
        top.removeFromRight (6);
        openButton.setBounds (top.removeFromRight (160));
    }

    r.removeFromTop (8 + 62 + 6);
    auto bottom = r.removeFromBottom (36);
    applyButton.setBounds (bottom.removeFromRight (150));
    bottom.removeFromRight (8);
    resetButton.setBounds (bottom.removeFromRight (150));
    r.removeFromBottom (8);
    viewport.setBounds (r);

    const int w = viewport.getMaximumVisibleWidth();
    const int labelW = juce::jmin (160, w / 3);
    int y = 0;
    for (auto& f : fields)
    {
        f.label->setBounds (0, y, labelW - 8, 30);
        f.editor->setBounds (labelW, y, w - labelW - 4, 30);
        y += 36;
    }
    fieldHolder.setSize (w, juce::jmax (1, y));
}

} // namespace dg
