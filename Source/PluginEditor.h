#pragma once

#include "PluginProcessor.h"
#include "UI/DeadGoldLookAndFeel.h"

/** Shows the selected style's cover art + name; click opens the cover-art dropdown. */
class StylePickerButton : public juce::Component
{
public:
    StylePickerButton (VocalArchitectProcessor&, dg::ArtworkCache&);
    void paint (juce::Graphics&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseEnter (const juce::MouseEvent&) override { repaint(); }
    void mouseExit (const juce::MouseEvent&) override { repaint(); }

    std::function<void (const juce::String& templateId)> onSelect;

private:
    VocalArchitectProcessor& proc;
    dg::ArtworkCache& artwork;
};

//==============================================================================
/** Phase-1 editor: picker, top bar, live recipe preview and exports.
    (The full card-based UI with drag-to-reorder lands in the UI phase.) */
class VocalArchitectEditor : public juce::AudioProcessorEditor,
                             private juce::Timer
{
public:
    explicit VocalArchitectEditor (VocalArchitectProcessor&);
    ~VocalArchitectEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    void refresh();
    void exportAs (const juce::String& extension);
    dg::ResolvedRecipe buildRecipe() const;

    VocalArchitectProcessor& proc;
    dg::DeadGoldLookAndFeel lnf;
    dg::ArtworkCache artwork;

    StylePickerButton stylePicker { proc, artwork };
    juce::TextButton roleButtons[dg::numVocalRoles];
    juce::ComboBox keyBox, scaleBox;
    juce::Slider bpmSlider { juce::Slider::IncDecButtons, juce::Slider::TextBoxLeft };
    juce::ToggleButton syncBpm { "Sync host BPM" };
    juce::Label hostBpmLabel;

    juce::TextEditor recipeView;
    juce::TextButton copyButton { "Copy recipe" }, txtButton { "Export TXT" }, jsonButton { "Export JSON" },
                     pdfButton { "Export PDF" }, folderButton { "Templates folder" }, reloadButton { "Reload" };
    juce::Label statusLabel;

    std::unique_ptr<juce::FileChooser> chooser;
    double lastShownBpm = 0.0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (VocalArchitectEditor)
};
