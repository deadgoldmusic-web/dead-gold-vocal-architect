#pragma once

#include "RackView.h"
#include "../Model/SettingValue.h"

namespace dg
{
/** Opens from a rack unit's VALUES button: every setting of that plugin as a
    row of gold sliders (one per number in the value: FREQ / GAIN / Q / GR /
    time / % / pan...), a menu for fixed choices (Bluey/Blacky, 4:1/8:1...),
    a note-value menu for synced delay times, or a text box for descriptions.
    Changes apply as soon as a slider is released, and go straight into the
    loaded plugin in Host Mode. "Aa" on a row switches it to typing. */
class PluginEditPanel : public juce::Component
{
public:
    PluginEditPanel();
    ~PluginEditPanel() override;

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

    class SettingRow;

private:
    void layoutRows();

    RackUnitRef ref;
    ResolvedStep step;
    juce::String sendLevel;
    bool rebuilding = false;
    static constexpr int lunchboxPad = 14;
    juce::OwnedArray<SettingRow> rows;

    juce::Component rowHolder;
    juce::Viewport viewport;
    juce::TextButton backButton { "<  Rack" }, resetButton { "Reset to template" },
                     powerButton { "ON" }, copyButton { "Copy" }, openButton { "Open plugin window" };
};

} // namespace dg
