#pragma once

#include "PluginProcessor.h"
#include "UI/DeadGoldLookAndFeel.h"
#include "UI/StyleBrowser.h"
#include "UI/ChainView.h"
#include "UI/SendsPanel.h"
#include "UI/AssistantPanel.h"
#include "UI/RackView.h"
#include "UI/PluginEditPanel.h"

/** Shows the loaded style's black & white name cover; click opens the cover-grid dropdown. */
class StylePickerButton : public juce::Component,
                          public juce::SettableTooltipClient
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
/** Recipe Mode editor, styled as a vocal booth:
      header  : booth sign, ON AIR light, host tempo
      top bar : style cover dropdown, role, key, scale, BPM
      left    : searchable style list with genre chips
      centre  : chain cards (drag to reorder, on/off, copy)
      right   : sends & delay times
      bottom  : exports, ownership filter (Host Mode), status, disclaimer */
class VocalArchitectEditor : public juce::AudioProcessorEditor,
                             public juce::DragAndDropContainer,
                             private juce::Timer,
                             private juce::ChangeListener
{
public:
    explicit VocalArchitectEditor (VocalArchitectProcessor&);
    ~VocalArchitectEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    void changeListenerCallback (juce::ChangeBroadcaster*) override;
    void startAnalysis (dg::AnalysisService::Mode);
    void showAnalysisMenu (dg::AnalysisService::Mode, juce::Component& target);
    void handleAnalysisFinished();
    void applyAdjustments (const std::vector<dg::VocalAssistant::Adjustment>&);
    void refresh();
    void selectTemplate (const juce::String& id);
    void exportAs (const juce::String& extension);
    void setStatus (const juce::String&);
    dg::ResolvedRecipe buildRecipe() const;

    VocalArchitectProcessor& proc;
    dg::DeadGoldLookAndFeel lnf;
    dg::ArtworkCache artwork;
    juce::TooltipWindow tooltips { this, 500 };

    // booth graphics
    juce::Image foam;
    juce::Rectangle<int> headerArea, micArea, topBarArea, leftPanel, centrePanel, rightPanel, bottomBar, footerArea, recipeHeaderArea;
    dg::ResolvedRecipe current;

    // top bar
    StylePickerButton stylePicker { proc, artwork };
    juce::TextButton roleButtons[dg::numVocalRoles];
    juce::ComboBox keyBox, scaleBox;
    juce::Slider bpmSlider { juce::Slider::IncDecButtons, juce::Slider::TextBoxLeft };
    juce::ToggleButton syncBpm { "Sync host" };
    juce::TextButton detectKeyButton { "Detect Key" }, assistButton { "AI Assistant" };
    bool analysisHandled = true;
    dg::AssistantPanel assistantPanel;

    // panels
    dg::StyleBrowser browser { proc.getLibrary(), artwork };
    juce::Viewport chainViewport, sendsViewport;
    dg::ChainView chainView;
    dg::SendsPanel sendsPanel;
    juce::TextButton rackButton { "RACK" };
    juce::Viewport rackViewport;
    dg::RackView rackView;
    dg::PluginEditPanel editPanel;

    // bottom bar
    juce::TextButton copyButton { "Copy recipe" }, txtButton { "TXT" }, jsonButton { "JSON" }, pdfButton { "PDF" },
                     resetButton { "Reset chain" }, folderButton { "Templates folder" }, reloadButton { "Reload" };
    juce::ToggleButton ownedOnly { "Only plugins I own" };
    juce::TextButton scanButton { "Scan plugins" }, hostButton { "HOST MODE" };
    void showScanMenu();
    void setRackMode (bool);
    bool findUnit (const dg::RackUnitRef&, dg::ResolvedStep&, juce::String& sendLevel) const;
    void openUnitEditor (const dg::RackUnitRef&);
    void openUnitPlugin (const dg::RackUnitRef&);
    void showUnitMenu (const dg::RackUnitRef&);
    bool canOpenHosted (const dg::ResolvedStep&) const;
    void saveAsTemplate();
    void finishSave (int result);
    void showTemplateMenu (const juce::String& id);
    void reloadLibraryAndSelect (const juce::String& id);
    std::unique_ptr<juce::AlertWindow> dialog;
    void toggleHostMode();
    dg::CardBadge badgeFor (const dg::ResolvedStep&) const;
    juce::Label statusLabel;

    std::unique_ptr<juce::FileChooser> chooser;
    double lastShownBpm = 0.0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (VocalArchitectEditor)
};
