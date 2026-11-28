#include "PluginEditor.h"
#include "Engine/MusicTheory.h"
#include "Export/RecipeExporter.h"
#include "Model/TemplateWriter.h"

using P = VocalArchitectProcessor;

//==============================================================================
namespace
{
/** One tile in the cover-grid dropdown. */
class CoverTile : public juce::PopupMenu::CustomComponent
{
public:
    CoverTile (const dg::VocalTemplate& t, juce::Image cover, bool selected)
        : name (t.inspiredBy.isNotEmpty() ? t.inspiredBy : t.displayName),
          sub (t.userTemplate ? juce::String ("My template") : t.inspiredBy.isNotEmpty() ? t.displayName : t.genreTags.joinIntoString (" / ")),
          image (std::move (cover)), isSelected (selected) {}

    void getIdealSize (int& w, int& h) override { w = 150; h = 190; }

    void paint (juce::Graphics& g) override
    {
        auto r = getLocalBounds().reduced (6);
        if (isItemHighlighted() || isSelected)
        {
            g.setColour (isItemHighlighted() ? dg::Colours::cardHover : dg::Colours::card);
            g.fillRoundedRectangle (r.toFloat(), 8.0f);
            g.setColour (dg::Colours::gold.withAlpha (isSelected ? 1.0f : 0.6f));
            g.drawRoundedRectangle (r.toFloat(), 8.0f, isSelected ? 2.0f : 1.0f);
        }
        auto img = r.removeFromTop (r.getWidth()).reduced (6);
        g.drawImage (image, img.toFloat(), juce::RectanglePlacement::centred);

        g.setColour (dg::Colours::text);
        g.setFont (juce::Font (juce::FontOptions (13.0f, juce::Font::bold)));
        g.drawText (name, r.removeFromTop (20), juce::Justification::centred, true);
        g.setColour (dg::Colours::textDim);
        g.setFont (juce::Font (juce::FontOptions (10.5f)));
        g.drawText (sub, r.removeFromTop (16), juce::Justification::centred, true);
    }

private:
    juce::String name, sub;
    juce::Image image;
    bool isSelected;
};
} // namespace

//==============================================================================
StylePickerButton::StylePickerButton (VocalArchitectProcessor& p, dg::ArtworkCache& a) : proc (p), artwork (a)
{
    setMouseCursor (juce::MouseCursor::PointingHandCursor);
    setTooltip ("Choose a vocal style");
}

void StylePickerButton::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat().reduced (0.5f);
    g.setColour (isMouseOver() ? dg::Colours::cardHover : dg::Colours::card);
    g.fillRoundedRectangle (r, 8.0f);
    g.setColour (isMouseOver() ? dg::Colours::gold : dg::Colours::goldDim);
    g.drawRoundedRectangle (r, 8.0f, 1.0f);

    auto* t = proc.getSelectedTemplate();
    if (t == nullptr)
        return;

    auto area = getLocalBounds().reduced (5);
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
    g.drawText (t->inspiredBy.isNotEmpty() ? t->inspiredBy : t->displayName, area.removeFromTop (area.getHeight() / 2),
                juce::Justification::bottomLeft, true);
    g.setFont (juce::Font (juce::FontOptions (12.5f)));
    g.setColour (dg::Colours::gold);
    g.drawText (t->userTemplate ? "My template - based on " + t->basedOn
                                : (t->inspiredBy.isNotEmpty() ? t->displayName : t->genreTags.joinIntoString (" / ")), area,
                juce::Justification::topLeft, true);
}

void StylePickerButton::mouseUp (const juce::MouseEvent& e)
{
    if (! getLocalBounds().contains (e.getPosition()))
        return;

    auto& templates = proc.getLibrary().getTemplates();
    auto* current = proc.getSelectedTemplate();

    // Alphabetical by artist/style name; the popup fills columns top-to-bottom.
    std::vector<size_t> order (templates.size());
    for (size_t i = 0; i < order.size(); ++i) order[i] = i;
    auto nameOf = [&templates] (size_t i) { auto& t = templates[i]; return t.inspiredBy.isNotEmpty() ? t.inspiredBy : t.displayName; };
    std::sort (order.begin(), order.end(), [&] (size_t a, size_t b) { return nameOf (a).compareIgnoreCase (nameOf (b)) < 0; });

    juce::PopupMenu menu;
    menu.setLookAndFeel (&getLookAndFeel());
    for (auto i : order)
    {
        auto& t = templates[i];
        juce::PopupMenu::Item item;
        item.itemID = (int) i + 1;
        item.customComponent = new CoverTile (t, artwork.get (t, 256), current != nullptr && current->id == t.id);
        menu.addItem (std::move (item));
    }

    juce::Component::SafePointer<StylePickerButton> safe (this);
    menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this).withMaximumNumColumns (7),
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

    stylePicker.onSelect = [this] (const juce::String& id) { selectTemplate (id); };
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
    keyBox.setTooltip ("Song key: fills in Waves Tune Real-Time");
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
    syncBpm.setTooltip ("Follow the DAW tempo for all delay times");
    syncBpm.onClick = [this] { proc.state.setProperty (P::idSyncBpm, syncBpm.getToggleState(), nullptr); refresh(); };
    addAndMakeVisible (syncBpm);

    browser.onSelect = [this] (const juce::String& id) { selectTemplate (id); };
    browser.onSaveRequested = [this] { saveAsTemplate(); };

    // ---- Vocal rack view
    rackButton.setClickingTogglesState (true);
    rackButton.setTooltip ("Show the chain as a vocal rack. Click any unit to edit that plugin.");
    rackButton.onClick = [this] { setRackMode (rackButton.getToggleState()); };
    addAndMakeVisible (rackButton);
    rackViewport.setViewedComponent (&rackView, false);
    rackViewport.setScrollBarsShown (true, false);
    addChildComponent (rackViewport);
    rackView.onUnitClicked = [this] (const dg::RackUnitRef& ref) { openUnitPlugin (ref); };
    rackView.onEditValues = [this] (const dg::RackUnitRef& ref) { openUnitEditor (ref); };
    rackView.onContextMenu = [this] (const dg::RackUnitRef& ref) { showUnitMenu (ref); };
    rackView.isHosted = [this] (const dg::ResolvedStep& st) { return canOpenHosted (st); };

    editPanel.onBack = [this] { editPanel.setVisible (false); };
    editPanel.onStatus = [this] (const juce::String& m) { setStatus (m); };
    editPanel.onApply = [this] (const dg::RackUnitRef& ref, const std::map<juce::String, juce::String>& changed)
    {
        auto e = proc.getChainEdits();
        for (auto& [name, value] : changed)
            e.overrides[name == "__sendLevel" ? dg::ChainEdits::sendLevelKey (ref.busKey) : ref.overrideKey (name)] = value;
        proc.setChainEdits (e);
        refresh();
        if (changed.size() == 1)
        {
            const auto& [name, raw] = *changed.begin();
            auto shown = raw;
            dg::ResolvedStep st;
            juce::String level;
            if (name == "__sendLevel")
                shown = raw;
            else if (findUnit (ref, st, level))
                for (auto& kv : st.settings)
                    if (kv.first == name)
                        shown = kv.second;       // resolved, e.g. "1/8D = 321.4 ms"
            setStatus ((name == "__sendLevel" ? juce::String ("Send level") : name) + " -> " + shown
                       + (proc.isHostModeOn() && ! ref.isSend ? "  (applied to the loaded plugin)" : ""));
        }
        else
            setStatus ("Updated " + juce::String ((int) changed.size()) + " setting(s). Edited values show in gold everywhere.");
    };
    editPanel.onReset = [this] (const dg::RackUnitRef& ref)
    {
        auto e = proc.getChainEdits();
        for (auto it = e.overrides.begin(); it != e.overrides.end();)
            it = (it->first.startsWith (ref.overridePrefix()) || (ref.isSend && ref.chainIndex == 0 && it->first == dg::ChainEdits::sendLevelKey (ref.busKey)))
                     ? e.overrides.erase (it) : std::next (it);
        proc.setChainEdits (e);
        refresh();
        setStatus ("Plugin reset to the template values");
    };
    editPanel.onPower = [this] (const dg::RackUnitRef& ref, bool enabled)
    {
        auto e = proc.getChainEdits();
        if (enabled) e.disabled.erase (ref.templateIndex); else e.disabled.insert (ref.templateIndex);
        proc.setChainEdits (e);
        refresh();
    };
    editPanel.onOpenPlugin = [this] (const dg::RackUnitRef& ref) { openUnitPlugin (ref); };
    addChildComponent (editPanel);
    browser.onContextMenu = [this] (const juce::String& id) { showTemplateMenu (id); };
    addAndMakeVisible (browser);

    chainView.onToggle = [this] (int idx, bool enabled)
    {
        auto e = proc.getChainEdits();
        if (enabled) e.disabled.erase (idx); else e.disabled.insert (idx);
        proc.setChainEdits (e);
        refresh();
    };
    chainView.onReorder = [this] (std::vector<int> order)
    {
        auto e = proc.getChainEdits();
        e.order = std::move (order);
        proc.setChainEdits (e);
        refresh();
        setStatus ("Chain order changed (saved with your session)");
    };
    chainView.onStatus = [this] (const juce::String& s) { setStatus (s); };
    chainView.onOpen = [this] (int idx) { proc.getHost().openEditor (idx); };
    chainView.badgeFor = [this] (const dg::ResolvedStep& st) { return badgeFor (st); };
    chainViewport.setViewedComponent (&chainView, false);
    chainViewport.setScrollBarsShown (true, false);
    addAndMakeVisible (chainViewport);

    sendsPanel.onStatus = [this] (const juce::String& s) { setStatus (s); };
    sendsViewport.setViewedComponent (&sendsPanel, false);
    sendsViewport.setScrollBarsShown (true, false);
    addAndMakeVisible (sendsViewport);

    copyButton.setTooltip ("Copy the full recipe as text");
    copyButton.onClick = [this]
    {
        juce::SystemClipboard::copyTextToClipboard (dg::RecipeExporter::toText (buildRecipe()));
        setStatus ("Recipe copied to clipboard");
    };
    txtButton.setTooltip ("Export a printable text recipe");
    jsonButton.setTooltip ("Export the recipe as JSON (delay times already in ms)");
    pdfButton.setTooltip ("Export a printable PDF recipe");
    txtButton.onClick  = [this] { exportAs ("txt"); };
    jsonButton.onClick = [this] { exportAs ("json"); };
    pdfButton.onClick  = [this] { exportAs ("pdf"); };
    resetButton.setTooltip ("Restore the template: original plugin order, every card on, assistant changes removed");
    resetButton.onClick = [this] { proc.resetChainEdits(); refresh(); setStatus ("Chain reset to the template"); };
    folderButton.setTooltip ("Open your editable templates folder (copies templates.json there the first time)");
    folderButton.onClick = []
    {
        dg::TemplateLibrary::installEditableCopy (VocalArchitectProcessor::getFactoryTemplatesJson());
        dg::TemplateLibrary::getUserTemplatesFolder().startAsProcess();
    };
    reloadButton.setTooltip ("Reload templates and artwork from disk");
    reloadButton.onClick = [this]
    {
        proc.reloadTemplates();
        artwork.clear();
        browser.refresh();
        stylePicker.repaint();
        refresh();
        setStatus (juce::String (proc.getLibrary().getTemplates().size()) + " styles reloaded");
    };
    ownedOnly.setToggleState ((bool) proc.state.getProperty (P::idOwnedOnly, false), juce::dontSendNotification);
    ownedOnly.setTooltip ("Swap any plugin you don't own for the closest Waves / Slate alternative you do own (run Scan plugins first)");
    ownedOnly.onClick = [this]
    {
        proc.state.setProperty (P::idOwnedOnly, ownedOnly.getToggleState(), nullptr);
        refresh();
        setStatus (ownedOnly.getToggleState() ? "Showing only plugins you own: missing ones are swapped for the closest owned alternative"
                                              : "Showing the original recipe");
    };
    scanButton.setTooltip ("Find your installed Waves / Slate plugins (VST3, and AU on macOS). Results are cached.");
    scanButton.onClick = [this] { showScanMenu(); };
    hostButton.setClickingTogglesState (true);
    hostButton.setToggleState (proc.isHostModeOn(), juce::dontSendNotification);
    hostButton.setTooltip ("Host Mode: load this chain inside Vocal Architect using your installed plugins, with settings applied where they can be mapped");
    hostButton.onClick = [this] { toggleHostMode(); };
    proc.getInventory().addChangeListener (this);
    for (auto* c : std::initializer_list<juce::Component*> { &copyButton, &txtButton, &jsonButton, &pdfButton, &resetButton,
                                                            &folderButton, &reloadButton, &ownedOnly,
                                                            &scanButton, &hostButton })
        addAndMakeVisible (c);

    statusLabel.setColour (juce::Label::textColourId, dg::Colours::textDim);
    statusLabel.setJustificationType (juce::Justification::centredRight);
    addAndMakeVisible (statusLabel);

    detectKeyButton.setTooltip ("Listen to the song for ~12 s and set the key/scale (uses the beat on the sidechain if routed, otherwise the vocal)");
    detectKeyButton.onClick = [this] { showAnalysisMenu (dg::AnalysisService::Mode::keyOnly, detectKeyButton); };
    addAndMakeVisible (detectKeyButton);

    assistButton.setTooltip ("Predictive assistant: play ~20 s of the song (vocal on the input, beat on the sidechain). "
                             "It detects the key and predicts EQ, compression, de-ess, air, level and send changes for this preset.");
    assistButton.onClick = [this] { showAnalysisMenu (dg::AnalysisService::Mode::full, assistButton); };
    addAndMakeVisible (assistButton);

    assistantPanel.onApply = [this] (const std::vector<dg::VocalAssistant::Adjustment>& sel) { applyAdjustments (sel); };
    assistantPanel.onClose = [this] { assistantPanel.setVisible (false); };
    addChildComponent (assistantPanel);

    proc.analysis.addChangeListener (this);

    setResizable (true, true);
    setResizeLimits (1100, 760, 2600, 1700);
    setSize (1340, 900);

    if (auto* t = proc.getSelectedTemplate())
        browser.setSelectedId (t->id);
    setRackMode (proc.state.getProperty ("viewMode").toString() == "rack");
    refresh();
    startTimerHz (2);
}

VocalArchitectEditor::~VocalArchitectEditor()
{
    proc.analysis.removeChangeListener (this);
    proc.getInventory().removeChangeListener (this);
    setLookAndFeel (nullptr);
}

dg::ResolvedRecipe VocalArchitectEditor::buildRecipe() const
{
    return proc.buildCurrentRecipe();
}

void VocalArchitectEditor::selectTemplate (const juce::String& id)
{
    proc.state.setProperty (P::idTemplate, id, nullptr);
    browser.setSelectedId (id);
    stylePicker.repaint();
    refresh();
    chainViewport.setViewPosition (0, 0);
    sendsViewport.setViewPosition (0, 0);
}

void VocalArchitectEditor::setStatus (const juce::String& s)
{
    statusLabel.setText (s, juce::dontSendNotification);
}

void VocalArchitectEditor::refresh()
{
    current = buildRecipe();
    ownedOnly.setEnabled (proc.getInventory().hasScanResults());

    if (proc.getHost().isActive() && VocalArchitectProcessor::chainSignature (current) != proc.getHostSignature())
        setStatus (proc.syncHostChain());
    lastShownBpm = current.bpm;
    bpmSlider.setEnabled (! syncBpm.getToggleState() || proc.getHostBpm() <= 0.0);

    chainView.setRecipe (current);
    chainView.layoutCards (chainViewport.getMaximumVisibleWidth());
    sendsPanel.setRecipe (current);
    sendsPanel.layoutContent (sendsViewport.getMaximumVisibleWidth());
    rackView.setRecipe (current);
    rackView.layoutUnits (rackViewport.getMaximumVisibleWidth());
    if (editPanel.isVisible())
    {
        dg::ResolvedStep st;
        juce::String level;
        if (findUnit (editPanel.getRef(), st, level))
            editPanel.show (editPanel.getRef(), st, level, ! editPanel.getRef().isSend);
        else
            editPanel.setVisible (false);
    }

    auto errors = proc.getLibrary().getErrors();
    if (! errors.isEmpty())
        setStatus (juce::String (errors.size()) + " template warning(s): " + errors[0]);
    repaint();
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
                              setStatus (ok ? "Saved " + file.getFileName() : "Could not write " + file.getFullPathName());
                          });
}

//==============================================================================
void VocalArchitectEditor::paint (juce::Graphics& g)
{
    // acoustic foam walls
    if (foam.isValid())
        g.drawImage (foam, getLocalBounds().toFloat());
    else
        g.fillAll (dg::Colours::background);

    // ---- header: booth sign
    {
        auto h = headerArea.toFloat();
        g.setColour (juce::Colours::black.withAlpha (0.6f));
        g.fillRect (h);
        g.setColour (dg::Colours::goldDim);
        g.fillRect (h.removeFromBottom (1.0f));

        auto r = headerArea.reduced (14, 6);
        dg::Booth::drawMic (g, r.removeFromLeft (30).toFloat(), juce::Colour (0xff9a9a9a), dg::Colours::gold);
        r.removeFromLeft (10);
        g.setColour (dg::Colours::gold);
        g.setFont (juce::Font (juce::FontOptions (19.0f, juce::Font::bold)));
        g.drawText ("DEAD GOLD", r.removeFromLeft (118), juce::Justification::centredLeft);
        g.setColour (dg::Colours::text);
        g.setFont (juce::Font (juce::FontOptions (19.0f)));
        g.drawText ("VOCAL ARCHITECT", r.removeFromLeft (200), juce::Justification::centredLeft);

        auto light = r.removeFromRight (150).toFloat().withSizeKeepingCentre (150.0f, 26.0f);
        if (proc.analysis.isCapturing())
            dg::Booth::drawOnAirLight (g, light, (juce::Time::getMillisecondCounter() / 500) % 2 == 0,
                                       "LISTENING " + juce::String ((int) (proc.analysis.getProgress() * 100.0)) + "%");
        else
            dg::Booth::drawOnAirLight (g, light, true, "ON AIR  " + current.roleName.toUpperCase());

        r.removeFromRight (16);
        g.setColour (dg::Colours::textDim);
        g.setFont (juce::Font (juce::FontOptions (12.5f)));
        auto bpmText = proc.getHostBpm() > 0.0 ? "HOST " + juce::String (proc.getHostBpm(), 1) + " BPM" : juce::String ("HOST BPM --");
        g.drawText (bpmText + (proc.getHost().isActive() ? "     HOST MODE" : "     RECIPE MODE"), r, juce::Justification::centredRight);
    }

    dg::Booth::drawBoothFrame (g, getLocalBounds().toFloat());

    // ---- the booth window: mic + pop filter under a spotlight
    dg::Booth::drawMicScene (g, micArea.toFloat());

    // ---- glass panels
    dg::Booth::drawGlassPanel (g, topBarArea.toFloat());
    dg::Booth::drawGlassPanel (g, leftPanel.toFloat(), "Vocal Styles");
    dg::Booth::drawGlassPanel (g, centrePanel.toFloat(), "Vocal Chain");
    dg::Booth::drawGlassPanel (g, rightPanel.toFloat(), "Sends & FX");
    dg::Booth::drawGlassPanel (g, bottomBar.toFloat());

    // ---- recipe header inside the chain panel
    {
        auto r = recipeHeaderArea;
        g.setColour (dg::Colours::textDim);
        g.setFont (juce::Font (juce::FontOptions (12.0f, juce::Font::bold)));
        juce::String meta = current.roleName.toUpperCase() + "   |   LEVEL " + current.level + "   |   PAN " + current.pan
                          + "   |   TUNE " + current.keyName + " " + current.tunerScale + ", SPEED " + juce::String (current.tune.speed)
                          + ", TRANSITION " + juce::String (current.tune.noteTransition) + ", HUMANIZE " + juce::String (current.tune.humanize) + "%";
        g.drawText (meta, r.removeFromTop (18), juce::Justification::centredLeft, true);

        juce::AttributedString as;
        as.setWordWrap (juce::AttributedString::byWord);
        as.append (current.vibe, juce::Font (juce::FontOptions (13.0f)), dg::Colours::text);
        if (current.roleNotes.isNotEmpty())
            as.append ("\n" + current.roleNotes, juce::Font (juce::FontOptions (12.0f, juce::Font::italic)), dg::Colours::goldBright.withAlpha (0.9f));
        juce::TextLayout tl;
        tl.createLayout (as, (float) r.getWidth());
        tl.draw (g, r.toFloat());
    }

    // ---- footer disclaimer
    g.setColour (dg::Colours::textDim);
    g.setFont (juce::Font (juce::FontOptions (10.5f)));
    g.drawFittedText (dg::RecipeBuilder::disclaimer(), footerArea.reduced (14, 2), juce::Justification::centred, 2, 0.8f);
}

void VocalArchitectEditor::resized()
{
    auto scale = (float) juce::jmax (1.0, juce::Desktop::getInstance().getDisplays().getPrimaryDisplay() != nullptr
                                              ? juce::Desktop::getInstance().getDisplays().getPrimaryDisplay()->scale : 1.0);
    foam = dg::Booth::renderFoam ({ getWidth(), getHeight() }, juce::jmin (2.0f, scale));

    auto r = getLocalBounds();
    headerArea = r.removeFromTop (48);
    footerArea = r.removeFromBottom (28);
    r.reduce (18, 0);
    r.removeFromTop (12);

    // top row: the mic in the booth + the control desk
    auto topRow = r.removeFromTop (120);
    micArea = topRow.removeFromLeft (150);
    topRow.removeFromLeft (14);
    topBarArea = topRow.withSizeKeepingCentre (topRow.getWidth(), 84);
    {
        auto t = topBarArea.reduced (10, 10);
        stylePicker.setBounds (t.removeFromLeft (330));
        t.removeFromLeft (16);
        auto row1 = t.removeFromTop (30);
        assistButton.setBounds (row1.removeFromRight (juce::jmin (150, row1.getWidth() / 5)).reduced (3, 0));
        const int roleW = juce::jmin (140, row1.getWidth() / 4);
        for (auto& b : roleButtons)
            b.setBounds (row1.removeFromLeft (roleW).reduced (3, 0));
        t.removeFromTop (6);
        auto row2 = t;
        keyBox.setBounds (row2.removeFromLeft (118).reduced (3, 0));
        scaleBox.setBounds (row2.removeFromLeft (190).reduced (3, 0));
        bpmSlider.setBounds (row2.removeFromLeft (180).reduced (3, 0));
        syncBpm.setBounds (row2.removeFromLeft (110).reduced (3, 0));
        detectKeyButton.setBounds (row2.removeFromRight (juce::jmin (150, juce::jmax (100, row2.getWidth()))).reduced (3, 0));
    }
    r.removeFromTop (12);

    // bottom bar
    bottomBar = r.removeFromBottom (46);
    r.removeFromBottom (12);
    {
        auto b = bottomBar.reduced (10, 8);
        copyButton.setBounds (b.removeFromLeft (116).reduced (3, 0));
        txtButton.setBounds (b.removeFromLeft (64).reduced (3, 0));
        jsonButton.setBounds (b.removeFromLeft (64).reduced (3, 0));
        pdfButton.setBounds (b.removeFromLeft (64).reduced (3, 0));
        b.removeFromLeft (10);
        resetButton.setBounds (b.removeFromLeft (104).reduced (3, 0));
        folderButton.setBounds (b.removeFromLeft (132).reduced (3, 0));
        reloadButton.setBounds (b.removeFromLeft (74).reduced (3, 0));
        b.removeFromLeft (10);
        scanButton.setBounds (b.removeFromLeft (116).reduced (3, 0));
        ownedOnly.setBounds (b.removeFromLeft (160));
        hostButton.setBounds (b.removeFromLeft (112).reduced (3, 0));
        statusLabel.setBounds (b);
    }

    // three columns
    leftPanel = r.removeFromLeft (juce::jlimit (240, 320, r.getWidth() / 5));
    r.removeFromLeft (14);
    rightPanel = r.removeFromRight (juce::jlimit (280, 420, r.getWidth() / 3));
    r.removeFromRight (14);
    centrePanel = r;

    browser.setBounds (leftPanel.reduced (10).withTrimmedTop (24));
    sendsViewport.setBounds (rightPanel.reduced (10).withTrimmedTop (24));

    auto c = centrePanel.reduced (10).withTrimmedTop (24);
    recipeHeaderArea = c.removeFromTop (70);
    c.removeFromTop (6);
    chainViewport.setBounds (c);

    chainView.layoutCards (chainViewport.getMaximumVisibleWidth());
    sendsPanel.layoutContent (sendsViewport.getMaximumVisibleWidth());

    rackButton.setBounds (centrePanel.getRight() - 96, centrePanel.getY() + 4, 86, 22);
    rackViewport.setBounds (chainViewport.getBounds());
    rackView.layoutUnits (rackViewport.getMaximumVisibleWidth());
    editPanel.setBounds (centrePanel.reduced (6));

    assistantPanel.setBounds (getLocalBounds().withTrimmedTop (headerArea.getBottom()));
}

//==============================================================================
void VocalArchitectEditor::startAnalysis (dg::AnalysisService::Mode mode)
{
    assistantPanel.setVisible (false);
    const bool full = mode == dg::AnalysisService::Mode::full;
    proc.analysis.start (mode, full ? 20.0 : 12.0);
    analysisHandled = false;
    detectKeyButton.setButtonText (full ? "Detect Key" : "Stop");
    assistButton.setButtonText (full ? "Stop" : "AI Assistant");
    setStatus (juce::String (proc.hasSidechain() ? "Listening to vocal + beat (sidechain)" : "Listening to the input (no sidechain beat routed)")
               + ". Play the song...");
}

void VocalArchitectEditor::changeListenerCallback (juce::ChangeBroadcaster* source)
{
    if (source == &proc.getInventory())
    {
        auto& inv = proc.getInventory();
        if (inv.isScanning())
        {
            scanButton.setButtonText ("Stop scan");
            setStatus ("Scanning " + juce::String ((int) (inv.getProgress() * 100.0f)) + "%  " + inv.getCurrentFile());
        }
        else
        {
            scanButton.setButtonText ("Scan plugins");
            auto owned = inv.getOwnedPaletteNames();
            setStatus ("Scan complete: " + juce::String (owned.size()) + " of the Waves / Slate plugins used by the templates are installed");
            refresh();
        }
        return;
    }

    auto& a = proc.analysis;
    if (a.isCapturing())
    {
        setStatus ("Listening... " + juce::String (a.getElapsedAudioSeconds(), 1) + " s of audio  ("
                   + juce::String ((int) (a.getProgress() * 100.0)) + "%). Play the song.");
        repaint (headerArea);
        return;
    }

    detectKeyButton.setButtonText ("Detect Key");
    assistButton.setButtonText ("AI Assistant");
    repaint (headerArea);

    if (a.isFinished() && ! analysisHandled)
    {
        analysisHandled = true;
        handleAnalysisFinished();
    }
}

void VocalArchitectEditor::handleAnalysisFinished()
{
    auto& a = proc.analysis;

    if (a.getMode() == dg::AnalysisService::Mode::keyOnly)
    {
        if (! a.keyResult.has_value())
        {
            setStatus ("No tonal audio heard. Play the song (beat on the sidechain, or the vocal) and try again.");
            return;
        }
        auto& k = *a.keyResult;
        keyBox.setSelectedItemIndex (k.best.keyIndex, juce::sendNotification);
        scaleBox.setSelectedItemIndex (k.best.minor ? 0 : 1, juce::sendNotification);
        setStatus ("Key: " + k.best.name() + " (" + k.confidence + " confidence, from the " + a.keySource
                   + "). Runner-up: " + k.runnerUp.name());
        return;
    }

    auto report = dg::VocalAssistant::predict (current, a.vocalResult, a.beatResult, a.keyResult,
                                               keyBox.getSelectedItemIndex(), scaleBox.getSelectedItemIndex());
    auto* t = proc.getSelectedTemplate();
    assistantPanel.setReport (report, t != nullptr ? (t->inspiredBy.isNotEmpty() ? t->inspiredBy : t->displayName) : juce::String(),
                              current.roleName);
    assistantPanel.setVisible (true);
    assistantPanel.toFront (true);
    setStatus ("Assistant: " + juce::String ((int) report.adjustments.size()) + " predicted adjustment(s). Review and apply.");
}

void VocalArchitectEditor::applyAdjustments (const std::vector<dg::VocalAssistant::Adjustment>& sel)
{
    auto e = proc.getChainEdits();
    int applied = 0;
    for (auto& adj : sel)
    {
        if (adj.overrideKey == "session:key")
        {
            auto parts = juce::StringArray::fromTokens (adj.payload, "|", "");
            if (parts.size() == 2)
            {
                keyBox.setSelectedItemIndex (parts[0].getIntValue(), juce::sendNotification);
                scaleBox.setSelectedItemIndex (parts[1].getIntValue(), juce::sendNotification);
                ++applied;
            }
            continue;
        }
        e.overrides[adj.overrideKey] = adj.after;
        ++applied;
    }
    proc.setChainEdits (e);
    assistantPanel.setVisible (false);
    refresh();
    setStatus ("Applied " + juce::String (applied) + " assistant change(s). Changed settings show in gold. Reset chain undoes them.");
}

void VocalArchitectEditor::showAnalysisMenu (dg::AnalysisService::Mode mode, juce::Component& target)
{
    if (proc.analysis.isCapturing())
    {
        proc.analysis.cancel();
        setStatus ("Analysis cancelled");
        return;
    }

    const bool full = mode == dg::AnalysisService::Mode::full;
    juce::PopupMenu m;
    m.setLookAndFeel (&lnf);
    m.addSectionHeader (full ? "AI ASSISTANT" : "DETECT KEY");
    m.addItem (1, "Listen live: play the song now" + juce::String (full ? " (vocal on input, beat on sidechain)" : ""));
    m.addItem (2, full ? "Analyse audio files... (vocal stem + beat stem)" : "Analyse an audio file... (beat or full song)");

    juce::Component::SafePointer<VocalArchitectEditor> safe (this);
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&target), [safe, mode, full] (int r)
    {
        if (safe == nullptr || r == 0)
            return;
        if (r == 1)
        {
            safe->startAnalysis (mode);
            return;
        }

        auto formats = juce::String ("*.wav;*.aif;*.aiff;*.flac;*.mp3;*.ogg");
        safe->chooser = std::make_unique<juce::FileChooser> (full ? "Choose the VOCAL stem" : "Choose the song or beat", juce::File(), formats);
        safe->chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
                                    [safe, mode, full, formats] (const juce::FileChooser& fc)
        {
            if (safe == nullptr || fc.getResult() == juce::File())
                return;
            auto first = fc.getResult();
            if (! full)
            {
                // For key detection a single file is treated as the "vocal" input (it may be a full mix).
                if (! safe->proc.analysis.analyseFiles (mode, first, {}))
                    safe->setStatus ("Could not read " + first.getFileName());
                else
                    safe->analysisHandled = false, safe->changeListenerCallback (nullptr);
                return;
            }
            safe->chooser = std::make_unique<juce::FileChooser> ("Choose the BEAT stem (Cancel for vocal-only analysis)", first.getParentDirectory(), formats);
            safe->chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
                                        [safe, mode, first] (const juce::FileChooser& fc2)
            {
                if (safe == nullptr)
                    return;
                safe->setStatus ("Analysing " + first.getFileName() + "...");
                if (! safe->proc.analysis.analyseFiles (mode, first, fc2.getResult()))
                    safe->setStatus ("Could not read " + first.getFileName());
                else
                    safe->analysisHandled = false, safe->changeListenerCallback (nullptr);
            });
        });
    });
}

//==============================================================================
void VocalArchitectEditor::showScanMenu()
{
    auto& inv = proc.getInventory();
    if (inv.isScanning())
    {
        inv.cancelScan();
        return;
    }
    juce::PopupMenu m;
    m.setLookAndFeel (&lnf);
    m.addSectionHeader ("SCAN INSTALLED PLUGINS");
    m.addItem (1, "Quick scan: Waves & Slate files only (recommended)");
    m.addItem (2, "Full scan: every plugin in the standard folders");
    m.addSeparator();
    m.addItem (3, "Reveal plugin cache file", dg::PluginInventory::getCacheFile().existsAsFile());
    juce::Component::SafePointer<VocalArchitectEditor> safe (this);
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&scanButton), [safe] (int r)
    {
        if (safe == nullptr || r == 0)
            return;
        if (r == 3) { dg::PluginInventory::getCacheFile().revealToUser(); return; }
        safe->proc.getInventory().startScan (r == 1);
        safe->setStatus ("Scanning... WaveShell files can take a minute or two the first time.");
    });
}

void VocalArchitectEditor::toggleHostMode()
{
    if (hostButton.getToggleState())
    {
        if (! proc.getInventory().hasScanResults())
        {
            hostButton.setToggleState (false, juce::dontSendNotification);
            setStatus ("Run Scan plugins first so Host Mode knows which Waves / Slate plugins you own");
            return;
        }
        setStatus (proc.loadHostChain());
    }
    else
    {
        proc.unloadHost();
        setStatus ("Host Mode off: recipe only, audio passes through untouched");
    }
    refresh();
    repaint (headerArea);
}

dg::CardBadge VocalArchitectEditor::badgeFor (const dg::ResolvedStep& st) const
{
    dg::CardBadge b;
    const auto green = juce::Colour (0xff7fc98f), amber = dg::Colours::goldBright, red = juce::Colour (0xffe07b6a);

    auto& host = proc.getHost();
    if (host.isActive())
    {
        auto& infos = host.getStepInfo();
        auto it = infos.find (st.templateIndex);
        if (it != infos.end())
        {
            using S = dg::HostStepInfo::State;
            auto& si = it->second;
            b.text = si.text;
            if (si.state == S::loaded || si.state == S::substitute)
            {
                b.canOpen = true;
                b.colour = si.manual.isEmpty() ? green : amber;
                if (! si.manual.isEmpty())
                    b.text = b.text.trimCharactersAtEnd (".") + ". Set by hand: " + si.manual.joinIntoString (", ");
            }
            else
                b.colour = si.state == S::notLoaded ? dg::Colours::textDim : red;
            return b;
        }
    }

    auto& inv = proc.getInventory();
    if (! inv.hasScanResults())
        return b;
    if (st.replaces.isNotEmpty())
    {
        b.text = "You own " + st.plugin + ": shown in place of " + st.replaces + " (not installed)";
        b.colour = amber;
    }
    else if (inv.isOwned (st.plugin))
    {
        b.text = "Installed";
        b.colour = green;
    }
    else
    {
        auto alt = proc.getPalette().closestOwnedAlternative (st.plugin, st.slot, [&inv] (const juce::String& n) { return inv.isOwned (n); });
        b.text = "Not installed" + (alt.isNotEmpty() ? ". Closest you own: " + alt + " (turn on Only plugins I own)" : juce::String (". No owned alternative found"));
        b.colour = red;
    }
    return b;
}

//==============================================================================
// My Templates
void VocalArchitectEditor::reloadLibraryAndSelect (const juce::String& id)
{
    proc.reloadTemplates();
    artwork.clear();
    browser.refresh();
    selectTemplate (id.isNotEmpty() && proc.getLibrary().findById (id) != nullptr
                        ? id : (proc.getLibrary().getTemplates().empty() ? juce::String() : proc.getLibrary().getTemplates().front().id));
}

void VocalArchitectEditor::saveAsTemplate()
{
    auto* t = proc.getSelectedTemplate();
    if (t == nullptr)
        return;

    dialog = std::make_unique<juce::AlertWindow> ("Save as My Template",
        "Saves \"" + t->displayName + "\" with your card order, switched-off cards and accepted AI Assistant changes "
        "for all 4 roles. Delay and reverb times stay synced to the song BPM.",
        juce::MessageBoxIconType::NoIcon, this);
    dialog->setLookAndFeel (&lnf);
    dialog->addTextEditor ("name", t->userTemplate ? t->displayName : t->displayName + " (my version)", "Template name");
    dialog->addTextEditor ("notes", {}, "Notes / vibe (optional)");
    dialog->addButton ("Save as new", 1, juce::KeyPress (juce::KeyPress::returnKey));
    if (t->userTemplate)
        dialog->addButton ("Update this template", 2);
    dialog->addButton ("Cancel", 0, juce::KeyPress (juce::KeyPress::escapeKey));

    juce::Component::SafePointer<VocalArchitectEditor> safe (this);
    dialog->enterModalState (true, juce::ModalCallbackFunction::create ([safe] (int r)
    {
        if (safe != nullptr)
            safe->finishSave (r);
    }), false);
}

void VocalArchitectEditor::finishSave (int result)
{
    auto name = dialog != nullptr ? dialog->getTextEditorContents ("name").trim() : juce::String();
    auto notes = dialog != nullptr ? dialog->getTextEditorContents ("notes").trim() : juce::String();
    juce::MessageManager::callAsync ([safe = juce::Component::SafePointer<VocalArchitectEditor> (this)]
    {
        if (safe != nullptr) safe->dialog.reset();
    });

    auto* t = proc.getSelectedTemplate();
    if (result == 0 || t == nullptr)
        return;
    if (name.isEmpty())
    {
        setStatus ("Template not saved: it needs a name");
        return;
    }

    dg::TemplateWriter::RoleEdits edits;
    for (int i = 0; i < dg::numVocalRoles; ++i)
        edits[(size_t) i] = proc.getChainEditsFor (t->id, dg::roleKey ((dg::VocalRole) i));

    const bool update = result == 2 && t->userTemplate;
    const auto id = update ? t->id : dg::TemplateWriter::makeId (name, proc.getLibrary());
    auto tmpl = dg::TemplateWriter::build (*t, edits, id, name, notes);

    juce::File written;
    auto res = dg::TemplateWriter::save (tmpl, written);
    if (res.failed())
    {
        setStatus ("Could not save: " + res.getErrorMessage());
        return;
    }
    if (update)
        proc.clearAllEditsFor (id);   // the edits are now part of the template itself

    reloadLibraryAndSelect (id);
    setStatus ((update ? "Updated \"" : "Saved \"") + name + "\" to My Templates  (" + written.getFileName() + ")");
}

void VocalArchitectEditor::showTemplateMenu (const juce::String& id)
{
    auto* t = proc.getLibrary().findById (id);
    if (t == nullptr)
        return;

    juce::PopupMenu m;
    m.setLookAndFeel (&lnf);
    m.addSectionHeader (t->displayName.toUpperCase());
    if (t->userTemplate)
    {
        m.addItem (1, "Rename...");
        m.addItem (2, "Delete");
        m.addItem (3, "Show file", t->file.existsAsFile());
    }
    else
    {
        m.addItem (4, "Save a copy as My Template...");
    }

    juce::Component::SafePointer<VocalArchitectEditor> safe (this);
    m.showMenuAsync ({}, [safe, id] (int r)
    {
        if (safe == nullptr || r == 0)
            return;
        auto* tm = safe->proc.getLibrary().findById (id);
        if (tm == nullptr)
            return;

        if (r == 4)
        {
            safe->selectTemplate (id);
            safe->saveAsTemplate();
        }
        else if (r == 3)
        {
            tm->file.revealToUser();
        }
        else if (r == 1)
        {
            safe->dialog = std::make_unique<juce::AlertWindow> ("Rename template", juce::String(), juce::MessageBoxIconType::NoIcon, safe.getComponent());
            safe->dialog->setLookAndFeel (&safe->lnf);
            safe->dialog->addTextEditor ("name", tm->displayName, "New name");
            safe->dialog->addButton ("Rename", 1, juce::KeyPress (juce::KeyPress::returnKey));
            safe->dialog->addButton ("Cancel", 0, juce::KeyPress (juce::KeyPress::escapeKey));
            safe->dialog->enterModalState (true, juce::ModalCallbackFunction::create ([safe, id] (int res)
            {
                if (safe == nullptr)
                    return;
                auto newName = safe->dialog->getTextEditorContents ("name").trim();
                juce::MessageManager::callAsync ([safe] { if (safe != nullptr) safe->dialog.reset(); });
                auto* t2 = safe->proc.getLibrary().findById (id);
                if (res == 0 || t2 == nullptr || newName.isEmpty())
                    return;
                auto rr = dg::TemplateWriter::rename (*t2, newName);
                safe->reloadLibraryAndSelect (id);
                safe->setStatus (rr.wasOk() ? "Renamed to \"" + newName + "\"" : rr.getErrorMessage());
            }), false);
        }
        else if (r == 2)
        {
            auto file = tm->file;
            auto title = tm->displayName;
            juce::AlertWindow::showOkCancelBox (juce::MessageBoxIconType::WarningIcon, "Delete template",
                "Delete \"" + title + "\"? Its file will be moved to the trash.", "Delete", "Cancel", safe.getComponent(),
                juce::ModalCallbackFunction::create ([safe, file, title, id] (int ok)
                {
                    if (safe == nullptr || ok == 0)
                        return;
                    if (! file.moveToTrash())
                        file.deleteFile();
                    safe->proc.clearAllEditsFor (id);
                    safe->reloadLibraryAndSelect ({});
                    safe->setStatus ("Deleted \"" + title + "\"");
                }));
        }
    });
}

//==============================================================================
// Vocal rack
void VocalArchitectEditor::setRackMode (bool rack)
{
    rackButton.setToggleState (rack, juce::dontSendNotification);
    proc.state.setProperty ("viewMode", rack ? "rack" : "cards", nullptr);
    chainViewport.setVisible (! rack);
    rackViewport.setVisible (rack);
    if (! rack)
        editPanel.setVisible (false);
    rackView.layoutUnits (rackViewport.getMaximumVisibleWidth());
}

bool VocalArchitectEditor::findUnit (const dg::RackUnitRef& ref, dg::ResolvedStep& out, juce::String& sendLevel) const
{
    if (! ref.isSend)
    {
        for (auto& st : current.chain)
            if (st.templateIndex == ref.templateIndex) { out = st; return true; }
        return false;
    }
    for (auto& bus : current.sends)
        if (bus.key == ref.busKey && juce::isPositiveAndBelow (ref.chainIndex, (int) bus.chain.size()))
        {
            out = bus.chain[(size_t) ref.chainIndex];
            sendLevel = bus.sendLevel;
            return true;
        }
    return false;
}

bool VocalArchitectEditor::canOpenHosted (const dg::ResolvedStep& st) const
{
    auto& host = proc.getHost();
    if (! host.isActive())
        return false;
    auto it = host.getStepInfo().find (st.templateIndex);
    return it != host.getStepInfo().end()
        && (it->second.state == dg::HostStepInfo::State::loaded || it->second.state == dg::HostStepInfo::State::substitute);
}

void VocalArchitectEditor::openUnitEditor (const dg::RackUnitRef& ref)
{
    dg::ResolvedStep st;
    juce::String level;
    if (! findUnit (ref, st, level))
        return;
    editPanel.show (ref, st, level, ! ref.isSend);
    editPanel.setVisible (true);
    editPanel.toFront (true);
}

void VocalArchitectEditor::openUnitPlugin (const dg::RackUnitRef& ref)
{
    dg::ResolvedStep st;
    juce::String level;
    if (! findUnit (ref, st, level))
        return;

    if (ref.isSend)
    {
        openUnitEditor (ref);
        setStatus ("Send effects run on your DAW's aux tracks: load " + st.plugin + " on the " + st.slotLabel.toLowerCase()
                   + " aux and use these values");
        return;
    }

    auto& inv = proc.getInventory();
    if (! proc.getHost().isActive())
    {
        if (! inv.hasScanResults())
        {
            openUnitEditor (ref);
            setStatus ("To open the real plugins, click Scan plugins once. Showing the values for now.");
            return;
        }
        if (! inv.isOwned (st.plugin))
        {
            openUnitEditor (ref);
            setStatus (st.plugin + " isn't installed. Turn on Only plugins I own to use your closest alternative.");
            return;
        }
        // Switch Host Mode on automatically so the plugin can open with the recipe applied.
        setStatus (proc.loadHostChain());
        hostButton.setToggleState (true, juce::dontSendNotification);
        refresh();
        repaint (headerArea);
        if (! findUnit (ref, st, level))
            return;
    }

    if (! canOpenHosted (st))
    {
        openUnitEditor (ref);
        auto it = proc.getHost().getStepInfo().find (st.templateIndex);
        setStatus (it != proc.getHost().getStepInfo().end() ? it->second.text : st.plugin + " could not be loaded");
        return;
    }

    proc.getHost().openEditor (ref.templateIndex);
    auto& si = proc.getHost().getStepInfo().at (st.templateIndex);
    setStatus ("Opened " + si.loadedName + " with the recipe applied (" + juce::String (si.applied) + "/" + juce::String (si.total) + " settings)"
               + (si.manual.isEmpty() ? juce::String() : ". Set by ear: " + si.manual.joinIntoString (", ")));
}

void VocalArchitectEditor::showUnitMenu (const dg::RackUnitRef& ref)
{
    dg::ResolvedStep st;
    juce::String level;
    if (! findUnit (ref, st, level))
        return;
    juce::PopupMenu m;
    m.setLookAndFeel (&lnf);
    m.addSectionHeader (st.plugin.toUpperCase());
    if (! ref.isSend)
        m.addItem (1, "Open plugin (recipe applied)");
    m.addItem (2, "Edit values...");
    if (! ref.isSend)
        m.addItem (3, st.enabled ? "Switch off" : "Switch on");
    m.addItem (4, "Copy settings");
    juce::Component::SafePointer<VocalArchitectEditor> safe (this);
    m.showMenuAsync ({}, [safe, ref, st] (int r)
    {
        if (safe == nullptr) return;
        if (r == 1) safe->openUnitPlugin (ref);
        if (r == 2) safe->openUnitEditor (ref);
        if (r == 3)
        {
            auto e = safe->proc.getChainEdits();
            if (st.enabled) e.disabled.insert (ref.templateIndex); else e.disabled.erase (ref.templateIndex);
            safe->proc.setChainEdits (e);
            safe->refresh();
        }
        if (r == 4)
        {
            juce::SystemClipboard::copyTextToClipboard (st.copyText());
            safe->setStatus ("Copied " + st.plugin + " settings");
        }
    });
}
