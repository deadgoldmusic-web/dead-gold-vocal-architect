#include "PluginEditor.h"
#include "Engine/MusicTheory.h"
#include "Export/RecipeExporter.h"

using P = VocalArchitectProcessor;

//==============================================================================
namespace
{
/** One row in the cover-art dropdown. */
class StyleMenuItem : public juce::PopupMenu::CustomComponent
{
public:
    StyleMenuItem (const dg::VocalTemplate& t, juce::Image cover, bool selected)
        : name (t.displayName), inspired (t.inspiredBy), tags (t.genreTags.joinIntoString ("  /  ")),
          image (std::move (cover)), isSelected (selected) {}

    void getIdealSize (int& w, int& h) override { w = 380; h = 72; }

    void paint (juce::Graphics& g) override
    {
        auto r = getLocalBounds().reduced (6, 4);
        if (isItemHighlighted() || isSelected)
        {
            g.setColour (isItemHighlighted() ? dg::Colours::cardHover : dg::Colours::card);
            g.fillRoundedRectangle (r.toFloat(), 6.0f);
            g.setColour (dg::Colours::gold.withAlpha (isSelected ? 0.9f : 0.5f));
            g.drawRoundedRectangle (r.toFloat(), 6.0f, 1.0f);
        }

        auto imgArea = r.removeFromLeft (r.getHeight()).reduced (3);
        g.drawImage (image, imgArea.toFloat(), juce::RectanglePlacement::centred);

        r.removeFromLeft (10);
        g.setColour (dg::Colours::text);
        g.setFont (juce::Font (juce::FontOptions (15.0f, juce::Font::bold)));
        g.drawText (name, r.removeFromTop (r.getHeight() / 2).withTrimmedTop (4), juce::Justification::bottomLeft, true);
        g.setFont (juce::Font (juce::FontOptions (12.0f)));
        g.setColour (dg::Colours::gold);
        if (inspired.isNotEmpty())
            g.drawText ("Inspired by " + inspired, r.removeFromTop (16), juce::Justification::topLeft, true);
        g.setColour (dg::Colours::textDim);
        g.drawText (tags, r, juce::Justification::topLeft, true);
    }

private:
    juce::String name, inspired, tags;
    juce::Image image;
    bool isSelected;
};
} // namespace

//==============================================================================
StylePickerButton::StylePickerButton (VocalArchitectProcessor& p, dg::ArtworkCache& a) : proc (p), artwork (a)
{
    setMouseCursor (juce::MouseCursor::PointingHandCursor);
}

void StylePickerButton::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat().reduced (0.5f);
    g.setColour (isMouseOver() ? dg::Colours::cardHover : dg::Colours::card);
    g.fillRoundedRectangle (r, 8.0f);
    g.setColour (isMouseOver() ? dg::Colours::gold : dg::Colours::outline);
    g.drawRoundedRectangle (r, 8.0f, 1.0f);

    auto* t = proc.getSelectedTemplate();
    if (t == nullptr)
        return;

    auto area = getLocalBounds().reduced (6);
    auto imgArea = area.removeFromLeft (area.getHeight());
    g.drawImage (artwork.get (*t, 192), imgArea.toFloat(), juce::RectanglePlacement::centred);

    area.removeFromLeft (10);
    auto arrowArea = area.removeFromRight (20);
    juce::Path arrow;
    arrow.addTriangle ((float) arrowArea.getCentreX() - 5.0f, (float) arrowArea.getCentreY() - 3.0f,
                       (float) arrowArea.getCentreX() + 5.0f, (float) arrowArea.getCentreY() - 3.0f,
                       (float) arrowArea.getCentreX(), (float) arrowArea.getCentreY() + 4.0f);
    g.setColour (dg::Colours::gold);
    g.fillPath (arrow);

    g.setColour (dg::Colours::text);
    g.setFont (juce::Font (juce::FontOptions (17.0f, juce::Font::bold)));
    g.drawText (t->displayName, area.removeFromTop (area.getHeight() / 2), juce::Justification::bottomLeft, true);
    g.setFont (juce::Font (juce::FontOptions (13.0f)));
    g.setColour (dg::Colours::gold);
    g.drawText (t->inspiredBy.isNotEmpty() ? "Inspired by " + t->inspiredBy : t->genreTags.joinIntoString (" / "),
                area, juce::Justification::topLeft, true);
}

void StylePickerButton::mouseUp (const juce::MouseEvent& e)
{
    if (! getLocalBounds().contains (e.getPosition()))
        return;

    auto& templates = proc.getLibrary().getTemplates();
    auto* current = proc.getSelectedTemplate();

    // Group by first genre tag so the dropdown reads like a catalogue.
    juce::StringArray groups;
    for (auto& t : templates)
        groups.addIfNotAlreadyThere (t.genreTags.isEmpty() ? juce::String ("Other") : t.genreTags[0]);

    juce::PopupMenu menu;
    menu.setLookAndFeel (&getLookAndFeel());
    for (auto& group : groups)
    {
        menu.addSectionHeader (group.toUpperCase());
        for (size_t i = 0; i < templates.size(); ++i)
        {
            auto& t = templates[i];
            if ((t.genreTags.isEmpty() ? juce::String ("Other") : t.genreTags[0]) != group)
                continue;
            juce::PopupMenu::Item item;
            item.itemID = (int) i + 1;
            item.customComponent = new StyleMenuItem (t, artwork.get (t, 128), current != nullptr && current->id == t.id);
            menu.addItem (std::move (item));
        }
    }

    juce::Component::SafePointer<StylePickerButton> safe (this);
    menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this).withMinimumWidth (getWidth()).withMaximumNumColumns (2),
                        [safe] (int result)
                        {
                            if (safe == nullptr || result <= 0)
                                return;
                            auto& list = safe->proc.getLibrary().getTemplates();
                            if (result - 1 < (int) list.size() && safe->onSelect)
                                safe->onSelect (list[(size_t) result - 1].id);
                        });
}

//==============================================================================
VocalArchitectEditor::VocalArchitectEditor (VocalArchitectProcessor& p)
    : AudioProcessorEditor (&p), proc (p)
{
    setLookAndFeel (&lnf);

    stylePicker.onSelect = [this] (const juce::String& id)
    {
        proc.state.setProperty (P::idTemplate, id, nullptr);
        stylePicker.repaint();
        refresh();
    };
    addAndMakeVisible (stylePicker);

    for (int i = 0; i < dg::numVocalRoles; ++i)
    {
        auto& b = roleButtons[i];
        b.setButtonText (dg::roleDisplayName ((dg::VocalRole) i));
        b.setClickingTogglesState (true);
        b.setRadioGroupId (1001);
        b.setToggleState (proc.state.getProperty (P::idRole).toString() == dg::roleKey ((dg::VocalRole) i), juce::dontSendNotification);
        b.onClick = [this, i]
        {
            if (roleButtons[i].getToggleState())
            {
                proc.state.setProperty (P::idRole, dg::roleKey ((dg::VocalRole) i), nullptr);
                refresh();
            }
        };
        addAndMakeVisible (b);
    }

    keyBox.addItemList (dg::MusicTheory::getKeyNames(), 1);
    keyBox.setSelectedItemIndex ((int) proc.state.getProperty (P::idKey, 9), juce::dontSendNotification);
    keyBox.onChange = [this] { proc.state.setProperty (P::idKey, keyBox.getSelectedItemIndex(), nullptr); refresh(); };
    addAndMakeVisible (keyBox);

    scaleBox.addItemList (dg::MusicTheory::getScaleNames(), 1);
    scaleBox.setSelectedItemIndex ((int) proc.state.getProperty (P::idScale, 0), juce::dontSendNotification);
    scaleBox.onChange = [this] { proc.state.setProperty (P::idScale, scaleBox.getSelectedItemIndex(), nullptr); refresh(); };
    addAndMakeVisible (scaleBox);

    bpmSlider.setRange (dg::DelayCalculator::minBpm, dg::DelayCalculator::maxBpm, 0.5);
    bpmSlider.setValue ((double) proc.state.getProperty (P::idBpm, 140.0), juce::dontSendNotification);
    bpmSlider.setTextValueSuffix (" BPM");
    bpmSlider.onValueChange = [this] { proc.state.setProperty (P::idBpm, bpmSlider.getValue(), nullptr); refresh(); };
    addAndMakeVisible (bpmSlider);

    syncBpm.setToggleState ((bool) proc.state.getProperty (P::idSyncBpm, true), juce::dontSendNotification);
    syncBpm.onClick = [this] { proc.state.setProperty (P::idSyncBpm, syncBpm.getToggleState(), nullptr); refresh(); };
    addAndMakeVisible (syncBpm);

    hostBpmLabel.setColour (juce::Label::textColourId, dg::Colours::textDim);
    addAndMakeVisible (hostBpmLabel);

    recipeView.setMultiLine (true);
    recipeView.setReadOnly (true);
    recipeView.setScrollbarsShown (true);
    recipeView.setCaretVisible (false);
    recipeView.setFont (juce::Font (juce::FontOptions (juce::Font::getDefaultMonospacedFontName(), 13.0f, juce::Font::plain)));
    addAndMakeVisible (recipeView);

    copyButton.onClick = [this]
    {
        juce::SystemClipboard::copyTextToClipboard (dg::RecipeExporter::toText (buildRecipe()));
        statusLabel.setText ("Recipe copied to clipboard", juce::dontSendNotification);
    };
    txtButton.onClick  = [this] { exportAs ("txt"); };
    jsonButton.onClick = [this] { exportAs ("json"); };
    pdfButton.onClick  = [this] { exportAs ("pdf"); };
    folderButton.onClick = []
    {
        dg::TemplateLibrary::installEditableCopy (VocalArchitectProcessor::getFactoryTemplatesJson());
        dg::TemplateLibrary::getUserTemplatesFolder().startAsProcess();
    };
    reloadButton.onClick = [this]
    {
        proc.reloadTemplates();
        artwork.clear();
        stylePicker.repaint();
        refresh();
    };
    for (auto* b : { &copyButton, &txtButton, &jsonButton, &pdfButton, &folderButton, &reloadButton })
        addAndMakeVisible (b);

    statusLabel.setColour (juce::Label::textColourId, dg::Colours::textDim);
    addAndMakeVisible (statusLabel);

    setResizable (true, true);
    setResizeLimits (820, 560, 2400, 1600);
    setSize (1100, 720);

    refresh();
    startTimerHz (2);
}

VocalArchitectEditor::~VocalArchitectEditor()
{
    setLookAndFeel (nullptr);
}

dg::ResolvedRecipe VocalArchitectEditor::buildRecipe() const
{
    if (auto* t = proc.getSelectedTemplate())
    {
        auto edits = proc.getChainEdits();
        return dg::RecipeBuilder::build (*t, proc.getSessionContext(), &edits, &proc.getPalette());
    }
    return {};
}

void VocalArchitectEditor::refresh()
{
    auto ctx = proc.getSessionContext();
    lastShownBpm = ctx.bpm;
    bpmSlider.setEnabled (! syncBpm.getToggleState() || proc.getHostBpm() <= 0.0);

    hostBpmLabel.setText (proc.getHostBpm() > 0.0 ? "Host: " + juce::String (proc.getHostBpm(), 1) + " BPM" : "Host BPM: n/a",
                          juce::dontSendNotification);

    if (proc.getSelectedTemplate() == nullptr)
    {
        recipeView.setText ("No templates loaded.\n\n" + proc.getLibrary().getErrors().joinIntoString ("\n"));
        return;
    }

    recipeView.setText (dg::RecipeExporter::toText (buildRecipe()), false);

    auto errors = proc.getLibrary().getErrors();
    statusLabel.setText (errors.isEmpty() ? juce::String (proc.getLibrary().getTemplates().size()) + " styles loaded"
                                          : juce::String (errors.size()) + " template warning(s): " + errors[0],
                         juce::dontSendNotification);
}

void VocalArchitectEditor::timerCallback()
{
    if (syncBpm.getToggleState() && std::abs (proc.getSessionContext().bpm - lastShownBpm) > 0.01)
        refresh();
}

void VocalArchitectEditor::exportAs (const juce::String& ext)
{
    auto recipe = buildRecipe();
    auto start = juce::File::getSpecialLocation (juce::File::userDocumentsDirectory)
                     .getChildFile (dg::RecipeExporter::suggestedFileName (recipe) + "." + ext);

    chooser = std::make_unique<juce::FileChooser> ("Export recipe", start, "*." + ext);
    chooser->launchAsync (juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles
                              | juce::FileBrowserComponent::warnAboutOverwriting,
                          [this, recipe, ext] (const juce::FileChooser& fc)
                          {
                              auto file = fc.getResult();
                              if (file == juce::File())
                                  return;
                              file = file.withFileExtension (ext);
                              bool ok = false;
                              if (ext == "txt")       ok = file.replaceWithText (dg::RecipeExporter::toText (recipe));
                              else if (ext == "json") ok = file.replaceWithText (dg::RecipeExporter::toJson (recipe));
                              else
                              {
                                  auto data = dg::RecipeExporter::toPdf (recipe);
                                  ok = file.replaceWithData (data.getData(), data.getSize());
                              }
                              statusLabel.setText (ok ? "Saved " + file.getFileName() : "Could not write " + file.getFullPathName(),
                                                   juce::dontSendNotification);
                          });
}

//==============================================================================
void VocalArchitectEditor::paint (juce::Graphics& g)
{
    g.fillAll (dg::Colours::background);

    auto header = getLocalBounds().removeFromTop (34);
    g.setColour (dg::Colours::gold);
    g.setFont (juce::Font (juce::FontOptions (15.0f, juce::Font::bold)));
    g.drawText ("DEAD GOLD", header.reduced (14, 0), juce::Justification::centredLeft);
    g.setColour (dg::Colours::text);
    g.drawText ("VOCAL ARCHITECT", header.reduced (14, 0).withTrimmedLeft (92), juce::Justification::centredLeft);
    g.setColour (dg::Colours::goldDim);
    g.fillRect (header.removeFromBottom (1));

    auto footer = getLocalBounds().removeFromBottom (30);
    g.setColour (dg::Colours::textDim);
    g.setFont (juce::Font (juce::FontOptions (10.5f)));
    g.drawFittedText (dg::RecipeBuilder::disclaimer(), footer.reduced (14, 2), juce::Justification::centred, 2, 0.8f);
}

void VocalArchitectEditor::resized()
{
    auto r = getLocalBounds();
    r.removeFromTop (34);
    r.removeFromBottom (30);
    r.reduce (14, 10);

    auto top = r.removeFromTop (72);
    stylePicker.setBounds (top.removeFromLeft (juce::jmin (420, top.getWidth() / 2)));
    top.removeFromLeft (14);

    auto row1 = top.removeFromTop (34);
    const int roleW = juce::jmin (130, row1.getWidth() / 4);
    for (auto& b : roleButtons)
        b.setBounds (row1.removeFromLeft (roleW).reduced (2, 0));

    top.removeFromTop (6);
    auto row2 = top;
    keyBox.setBounds (row2.removeFromLeft (110).reduced (2, 0));
    scaleBox.setBounds (row2.removeFromLeft (170).reduced (2, 0));
    bpmSlider.setBounds (row2.removeFromLeft (170).reduced (2, 0));
    syncBpm.setBounds (row2.removeFromLeft (130).reduced (2, 0));
    hostBpmLabel.setBounds (row2);

    r.removeFromTop (10);
    auto bottom = r.removeFromBottom (36);
    for (auto* b : { &copyButton, &txtButton, &jsonButton, &pdfButton, &folderButton, &reloadButton })
        b->setBounds (bottom.removeFromLeft (128).reduced (3, 2));
    statusLabel.setBounds (bottom.reduced (6, 0));

    r.removeFromBottom (8);
    recipeView.setBounds (r);
}
