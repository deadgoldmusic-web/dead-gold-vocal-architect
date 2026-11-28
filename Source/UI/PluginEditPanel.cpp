#include "PluginEditPanel.h"

namespace dg
{
static const juce::String sendLevelField ("__sendLevel");

//==============================================================================
/** One setting: label + sliders / choice menu / note menu / text box. */
class PluginEditPanel::SettingRow : public juce::Component
{
public:
    SettingRow (const juce::String& settingName, const juce::String& label, const juce::String& value, bool edited)
        : name (settingName), original (value), current (value), isEdited (edited)
    {
        title.setText (label, juce::dontSendNotification);
        title.setJustificationType (juce::Justification::centredLeft);
        title.setFont (juce::Font (juce::FontOptions (13.0f, juce::Font::bold)));
        title.setColour (juce::Label::textColourId, edited ? Colours::goldBright : Colours::text);
        title.setInterceptsMouseClicks (false, false);
        addAndMakeVisible (title);

        preview.setFont (juce::Font (juce::FontOptions (11.5f, juce::Font::italic)));
        preview.setColour (juce::Label::textColourId, Colours::textDim);
        preview.setInterceptsMouseClicks (false, false);
        addAndMakeVisible (preview);

        modeButton.setButtonText ("Aa");
        modeButton.setTooltip ("Type the value instead of using sliders");
        modeButton.setClickingTogglesState (true);
        modeButton.onClick = [this]
        {
            build (modeButton.getToggleState());
            if (onLayoutChanged) onLayoutChanged();
        };
        addAndMakeVisible (modeButton);

        build (false);
    }

    std::function<void (const juce::String& name, const juce::String& value)> onCommit;
    std::function<void()> onLayoutChanged;

    int idealHeight (int width) const
    {
        int h = 26;                                         // title line
        if (combo != nullptr || text != nullptr)
            h += 34;
        else
        {
            const int perLine = juce::jmax (1, controlsWidth (width) / cellMinW);
            const int lines = ((int) cells.size() + perLine - 1) / perLine;
            h += lines * cellH;
        }
        if (showPreview())
            h += 18;
        return h + 10;
    }

    void resized() override
    {
        auto r = getLocalBounds().reduced (0, 5);
        auto top = r.removeFromTop (22);
        modeButton.setBounds (top.removeFromRight (32).reduced (0, 1));
        title.setBounds (top);
        r.removeFromTop (4);

        auto controls = r.withTrimmedLeft (indent).withTrimmedRight (38);
        const bool pv = showPreview();
        preview.setVisible (pv);
        if (pv)
            preview.setBounds (controls.removeFromBottom (18));

        if (combo != nullptr)
            combo->setBounds (controls.removeFromTop (30).withWidth (juce::jmin (280, controls.getWidth())));
        else if (text != nullptr)
            text->setBounds (controls.removeFromTop (30));
        else
        {
            const int perLine = juce::jmax (1, controls.getWidth() / cellMinW);
            const int cw = controls.getWidth() / perLine;
            for (size_t i = 0; i < cells.size(); ++i)
            {
                auto cell = juce::Rectangle<int> (controls.getX() + (int) (i % (size_t) perLine) * cw,
                                                  controls.getY() + (int) (i / (size_t) perLine) * cellH, cw, cellH).reduced (4, 2);
                auto& c = cells[i];
                c.caption->setBounds (cell.removeFromTop (16));
                if (c.slider != nullptr) c.slider->setBounds (cell.removeFromTop (24));
                if (c.notes != nullptr)  c.notes->setBounds (cell.removeFromTop (24).withWidth (juce::jmin (150, cell.getWidth())));
            }
        }
    }

    void paint (juce::Graphics& g) override
    {
        g.setColour (Colours::outline.withAlpha (0.7f));
        g.drawHorizontalLine (getHeight() - 1, 0.0f, (float) getWidth());
        if (isEdited)
        {
            g.setColour (Colours::goldBright);
            g.fillEllipse ((float) getWidth() - 48.0f, 13.0f, 6.0f, 6.0f);
        }
    }

private:
    struct Cell
    {
        std::unique_ptr<juce::Label> caption;
        std::unique_ptr<juce::Slider> slider;
        std::unique_ptr<juce::ComboBox> notes;
    };

    static int controlsWidth (int width) { return width - indent - 38; }

    bool showPreview() const
    {
        // show the full text when the sliders don't cover all of it (words, units, extra numbers)
        if (combo != nullptr || text != nullptr || tokens.empty())
            return false;
        return ! (tokens.size() == 1 && tokens[0].start == 0 && tokens[0].length == original.length());
    }

    void commit()
    {
        current = SettingValue::rebuild (original, tokens);
        preview.setText (current, juce::dontSendNotification);
        if (onCommit && current != original)
            onCommit (name, current);
    }

    juce::String captionText (const SettingValue::Token& t) const
    {
        if (t.kind == SettingValue::Kind::note && ! t.dirty)
            return "NOTE   " + original.substring (t.start, t.start + t.length);   // "1/8D = 321.4 ms"
        const auto cap = t.caption.isNotEmpty() ? t.caption : juce::String ("VALUE");
        auto d = t.display();
        if (d.startsWithIgnoreCase (cap + " "))
            d = d.substring (cap.length() + 1);
        return cap + "   " + d;
    }

    void build (bool forceText)
    {
        for (auto& c : cells)
            for (juce::Component* comp : { (juce::Component*) c.caption.get(), (juce::Component*) c.slider.get(), (juce::Component*) c.notes.get() })
                if (comp != nullptr) removeChildComponent (comp);
        cells.clear();
        combo.reset();
        text.reset();
        tokens.clear();

        auto choices = forceText ? juce::StringArray() : SettingValue::choicesFor (name, current);
        if (! choices.isEmpty())
        {
            combo = std::make_unique<juce::ComboBox>();
            combo->addItemList (choices, 1);
            bool found = false;
            for (int i = 0; i < choices.size(); ++i)
                if (choices[i].equalsIgnoreCase (current.trim()))
                {
                    combo->setSelectedItemIndex (i, juce::dontSendNotification);
                    found = true;
                }
            if (! found)
                combo->setText (current, juce::dontSendNotification);
            combo->onChange = [this]
            {
                auto v = combo->getText();
                if (onCommit && v != original) onCommit (name, v);
            };
            addAndMakeVisible (*combo);
            resized();
            return;
        }

        if (! forceText)
            tokens = SettingValue::parse (current, name);

        if (tokens.empty())
        {
            text = std::make_unique<juce::TextEditor>();
            text->setText (current, false);
            text->setFont (juce::Font (juce::FontOptions (14.0f)));
            text->setColour (juce::TextEditor::backgroundColourId, juce::Colour (0xff0d0f0d));
            text->setColour (juce::TextEditor::outlineColourId, Colours::outline);
            text->setColour (juce::TextEditor::focusedOutlineColourId, Colours::gold);
            text->setIndents (8, 6);
            auto submit = [this]
            {
                auto v = text->getText().trim();
                if (onCommit && v.isNotEmpty() && v != original) { original = v; onCommit (name, v); }
            };
            text->onReturnKey = submit;
            text->onFocusLost = submit;
            addAndMakeVisible (*text);
            resized();
            return;
        }

        preview.setText (current, juce::dontSendNotification);
        for (size_t i = 0; i < tokens.size(); ++i)
        {
            Cell c;
            auto& t = tokens[i];
            c.caption = std::make_unique<juce::Label>();
            c.caption->setFont (juce::Font (juce::FontOptions (11.0f, juce::Font::bold)));
            c.caption->setColour (juce::Label::textColourId, Colours::gold);
            c.caption->setText (captionText (t), juce::dontSendNotification);
            c.caption->setInterceptsMouseClicks (false, false);
            addAndMakeVisible (*c.caption);

            if (t.kind == SettingValue::Kind::note)
            {
                c.notes = std::make_unique<juce::ComboBox>();
                auto notes = SettingValue::noteValues();
                c.notes->addItemList (notes, 1);
                const int idx = notes.indexOf (t.noteValue);
                if (idx >= 0) c.notes->setSelectedItemIndex (idx, juce::dontSendNotification);
                else          c.notes->setText (t.noteValue, juce::dontSendNotification);
                c.notes->setTooltip ("Note value: the delay time follows the song BPM");
                c.notes->onChange = [this, i]
                {
                    tokens[i].noteValue = cells[i].notes->getText();
                    tokens[i].dirty = true;
                    cells[i].caption->setText (captionText (tokens[i]), juce::dontSendNotification);
                    commit();
                };
                addAndMakeVisible (*c.notes);
            }
            else
            {
                c.slider = std::make_unique<juce::Slider> (juce::Slider::LinearHorizontal, juce::Slider::NoTextBox);
                juce::NormalisableRange<double> range (t.min, t.max, t.step > 0.0 ? t.step : 0.0);
                if (t.logScale && t.min > 0.0)
                    range.setSkewForCentre (std::sqrt (t.min * t.max));
                c.slider->setNormalisableRange (range);
                c.slider->setValue (t.value, juce::dontSendNotification);
                c.slider->setScrollWheelEnabled (false);
                c.slider->setDoubleClickReturnValue (true, t.originalValue);
                c.slider->setVelocityModeParameters (0.6, 1, 0.09, true, juce::ModifierKeys::shiftModifier);
                c.slider->setTooltip ("Drag and let go to apply. Double-click: template value.");
                c.slider->getProperties().set ("bipolar", t.min < 0.0 && t.max > 0.0);
                c.slider->onValueChange = [this, i]
                {
                    auto& tk = tokens[i];
                    tk.value = cells[i].slider->getValue();
                    tk.dirty = true;
                    cells[i].caption->setText (captionText (tk), juce::dontSendNotification);
                    preview.setText (SettingValue::rebuild (original, tokens), juce::dontSendNotification);
                    if (! cells[i].slider->isMouseButtonDown())
                        commit();   // keyboard / double-click reset
                };
                c.slider->onDragEnd = [this] { commit(); };
                addAndMakeVisible (*c.slider);
            }
            cells.push_back (std::move (c));
        }
        resized();
    }

    static constexpr int indent = 14, cellMinW = 200, cellH = 46;

    juce::String name, original, current;
    bool isEdited = false;
    juce::Label title, preview;
    juce::TextButton modeButton;
    std::vector<SettingValue::Token> tokens;
    std::vector<Cell> cells;
    std::unique_ptr<juce::ComboBox> combo;
    std::unique_ptr<juce::TextEditor> text;
};

//==============================================================================
PluginEditPanel::PluginEditPanel()
{
    viewport.setViewedComponent (&rowHolder, false);
    viewport.setScrollBarsShown (true, false);
    addAndMakeVisible (viewport);

    backButton.onClick = [this] { if (onBack) onBack(); };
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

    for (auto* b : { &backButton, &resetButton, &powerButton, &copyButton, &openButton })
        addAndMakeVisible (b);
}

PluginEditPanel::~PluginEditPanel() = default;

void PluginEditPanel::show (const RackUnitRef& r, const ResolvedStep& st, const juce::String& level, bool canOpen)
{
    const bool sameUnit = (r == ref) && ! rows.isEmpty();
    const auto scroll = viewport.getViewPosition();

    ref = r;
    step = st;
    if (r.isSend)
        step.slotLabel = st.slot == "utility" ? "Send return EQ" : "Send effect";
    sendLevel = level;

    // rows are rebuilt after every commit; deleting the row whose slider is
    // calling us is unsafe, so swap them out and delete on the next message
    const juce::ScopedValueSetter<bool> guard (rebuilding, true);   // a text box losing focus here must not re-apply
    auto* old = new juce::OwnedArray<SettingRow>();
    old->swapWith (rows);
    for (auto* row : *old)
        rowHolder.removeChildComponent (row);
    juce::MessageManager::callAsync ([old] { delete old; });

    auto addRow = [this] (const juce::String& name, const juce::String& label, const juce::String& value, bool edited)
    {
        auto* row = rows.add (new SettingRow (name, label, value, edited));
        row->onCommit = [this] (const juce::String& n, const juce::String& v)
        {
            if (onApply && ! rebuilding)
                onApply (ref, { { n, v } });
        };
        row->onLayoutChanged = [this] { layoutRows(); };
        rowHolder.addAndMakeVisible (row);
    };

    if (ref.isSend && ref.chainIndex == 0 && sendLevel.isNotEmpty())
        addRow (sendLevelField, "Send level", sendLevel, false);
    for (auto& [name, value] : step.settings)
        addRow (name, name, value, step.adjusted.contains (name));

    powerButton.setVisible (! ref.isSend);
    powerButton.setToggleState (step.enabled, juce::dontSendNotification);
    powerButton.setButtonText (step.enabled ? "ON" : "OFF");
    openButton.setVisible (canOpen);
    resized();
    if (sameUnit)
        viewport.setViewPosition (scroll);
    repaint();
}

void PluginEditPanel::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat();
    juce::ColourGradient bg (juce::Colour (0xff17171a), r.getX(), r.getY(), juce::Colour (0xff0b0b0c), r.getX(), r.getBottom(), false);
    g.setGradientFill (bg);
    g.fillRoundedRectangle (r, 8.0f);
    g.setColour (Colours::gold);
    g.drawRoundedRectangle (r.reduced (0.5f), 8.0f, 1.2f);

    auto head = getLocalBounds().reduced (16, 10).withTrimmedTop (40).removeFromTop (62);
    g.setColour (Colours::gold);
    g.setFont (juce::Font (juce::FontOptions (11.5f, juce::Font::bold)));
    g.drawText ((step.vendor + "  /  " + step.slotLabel).toUpperCase(), head.removeFromTop (16), juce::Justification::centredLeft, true);
    g.setColour (Colours::text);
    g.setFont (juce::Font (juce::FontOptions (22.0f, juce::Font::bold)));
    g.drawText (step.fullPluginName(), head.removeFromTop (28), juce::Justification::centredLeft, true);
    g.setColour (Colours::textDim);
    g.setFont (juce::Font (juce::FontOptions (12.0f, juce::Font::italic)));
    g.drawText ("Drag a slider and let go to apply  -  double-click returns it to the template  -  Aa to type",
                head, juce::Justification::centredLeft, true);
}

void PluginEditPanel::layoutRows()
{
    const int w = viewport.getMaximumVisibleWidth() - 4;
    int y = 0;
    for (auto* row : rows)
    {
        const int h = row->idealHeight (w);
        row->setBounds (0, y, w, h);
        y += h;
    }
    rowHolder.setSize (w, juce::jmax (1, y));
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
    resetButton.setBounds (bottom.removeFromRight (160));
    r.removeFromBottom (8);
    viewport.setBounds (r);
    layoutRows();
}

} // namespace dg
