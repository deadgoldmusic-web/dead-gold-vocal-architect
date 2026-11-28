#pragma once

#include "RackView.h"

namespace dg
{
/** Opens when a rack unit is clicked: every setting of that plugin as an
    editable field, plus power, reset, copy and (Host Mode) the real plugin
    window. Edits are stored as overrides, so they appear on the cards, in
    exports and in "Save as My Template". */
class PluginEditPanel : public juce::Component
{
public:
    PluginEditPanel();

    /** `sendLevel` is shown (and editable) for the first plugin on a send bus. */
    void show (const RackUnitRef&, const ResolvedStep&, const juce::String& sendLevel, bool canOpenPlugin);

    const RackUnitRef& getRef() const { return ref; }

    std::function<void (const RackUnitRef&, const std::map<juce::String, juce::String>& changed)> onApply;   // setting name -> value ("__sendLevel" for the bus)
    std::function<void (const RackUnitRef&)> onReset;
    std::function<void (const RackUnitRef&, bool enabled)> onPower;
    std::function<void (const RackUnitRef&)> onOpenPlugin;
    std::function<void()> onBack;
    std::function<void (const juce::String&)> onStatus;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    struct Field
    {
        juce::String name, original;
        bool edited = false;
        std::unique_ptr<juce::Label> label;
        std::unique_ptr<juce::TextEditor> editor;
    };

    RackUnitRef ref;
    ResolvedStep step;
    juce::String sendLevel;
    std::vector<Field> fields;

    juce::Component fieldHolder;
    juce::Viewport viewport;
    juce::TextButton backButton { "<  Rack" }, applyButton { "Apply changes" }, resetButton { "Reset to template" },
                     powerButton { "ON" }, copyButton { "Copy" }, openButton { "Open plugin window" };
};

} // namespace dg
