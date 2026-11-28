#include "PluginEditPanel.h"

namespace dg
{
static const juce::String sendLevelField ("__sendLevel");

//==============================================================================
namespace Console
{
    const juce::Colour tape     { 0xffe8e0c6 };
    const juce::Colour tapeInk  { 0xff1f1c16 };
    const juce::Colour ledBg    { 0xff0a0806 };
    const juce::Colour led      { 0xffffb347 };
    const juce::Colour tick     { 0xffcfd2d6 };

    /** 500-series module faces, like a mixed lunchbox. */
    struct Face { juce::Colour plate, ink, accent; };
    static Face faceFor (int index)
    {
        static const Face faces[] = {
            { juce::Colour (0xff161618), juce::Colour (0xfff2efe6), juce::Colour (0xffe6b84a) },   // black
            { juce::Colour (0xff2b62a6), juce::Colour (0xfff4f4f2), juce::Colour (0xffffd23f) },   // API-style blue
            { juce::Colour (0xffe9e3d0), juce::Colour (0xff1e1d1a), juce::Colour (0xffb0302a) },   // cream
            { juce::Colour (0xff1c2d63), juce::Colour (0xffe9edf5), juce::Colour (0xffc9d3ea) },   // navy
            { juce::Colour (0xffd6d8d6), juce::Colour (0xff151515), juce::Colour (0xff2f4a8a) },   // silver
            { juce::Colour (0xffdc6a24), juce::Colour (0xff121212), juce::Colour (0xfff6f1e6) },   // orange
            { juce::Colour (0xff5d6166), juce::Colour (0xfff4f4f2), juce::Colour (0xff9fe0d0) },   // grey
        };
        return faces[(size_t) juce::jmax (0, index) % (sizeof (faces) / sizeof (faces[0]))];
    }

    /** Painted steel faceplate with bevelled edges and black rack screws. */
    static juce::Image renderPlate (int w, int h, float scale, juce::Colour paint)
    {
        const int pw = juce::jmax (1, juce::roundToInt ((float) w * scale)), ph = juce::jmax (1, juce::roundToInt ((float) h * scale));
        juce::Image img (juce::Image::ARGB, pw, ph, true);
        juce::Graphics g (img);
        g.addTransform (juce::AffineTransform::scale (scale));
        auto r = juce::Rectangle<float> (0.0f, 0.0f, (float) w, (float) h);

        juce::ColourGradient base (paint.brighter (0.10f), 0.0f, 0.0f, paint.darker (0.22f), 0.0f, (float) h, false);
        g.setGradientFill (base);
        g.fillRoundedRectangle (r, 2.5f);

        juce::Random rng (w * 131 + h);           // fine powder-coat speckle
        const auto speck = paint.getPerceivedBrightness() > 0.5f ? juce::Colours::black : juce::Colours::white;
        for (int k = 0; k < w * h / 40; ++k)
        {
            g.setColour (speck.withAlpha (0.03f + rng.nextFloat() * 0.03f));
            g.fillRect ((float) rng.nextInt (juce::jmax (1, w)), (float) rng.nextInt (juce::jmax (1, h)), 1.0f, 1.0f);
        }

        g.setColour (juce::Colours::white.withAlpha (0.25f));     // bevel
        g.drawLine (2.0f, 0.8f, (float) w - 2.0f, 0.8f, 1.0f);
        g.drawLine (0.8f, 2.0f, 0.8f, (float) h - 2.0f, 1.0f);
        g.setColour (juce::Colours::black.withAlpha (0.75f));
        g.drawLine (2.0f, (float) h - 0.8f, (float) w - 2.0f, (float) h - 0.8f, 1.4f);
        g.drawLine ((float) w - 0.8f, 2.0f, (float) w - 0.8f, (float) h - 2.0f, 1.4f);

        auto screw = [&g] (float cx, float cy)
        {
            g.setColour (juce::Colour (0xff1a1a1a));
            g.fillEllipse (cx - 5.0f, cy - 5.0f, 10.0f, 10.0f);
            juce::ColourGradient sg (juce::Colour (0xff4a4a4e), cx - 3.0f, cy - 3.0f, juce::Colour (0xff070707), cx + 3.0f, cy + 3.0f, false);
            g.setGradientFill (sg);
            g.fillEllipse (cx - 3.6f, cy - 3.6f, 7.2f, 7.2f);
            g.setColour (juce::Colours::black);
            g.fillEllipse (cx - 1.5f, cy - 1.5f, 3.0f, 3.0f);
            g.setColour (juce::Colours::white.withAlpha (0.2f));
            g.drawEllipse (cx - 3.6f, cy - 3.6f, 7.2f, 7.2f, 0.6f);
        };
        screw ((float) w * 0.5f, 8.0f);
        screw ((float) w * 0.5f, (float) h - 8.0f);
        return img;
    }

    static juce::String shortNumber (double v, SettingValue::Kind kind)
    {
        if (kind == SettingValue::Kind::frequency && std::abs (v) >= 1000.0)
        {
            auto k = v / 1000.0;
            return (std::abs (k - std::round (k)) < 0.05 ? juce::String ((int) std::lround (k)) : juce::String (k, 1)) + "k";
        }
        if (std::abs (v) >= 20.0 || std::abs (v - std::round (v)) < 0.05)
            return juce::String ((int) std::lround (v));
        return juce::String (v, 1);
    }
}

/** A lit console switch (one per choice). */
class ConsoleSwitch : public juce::Button
{
public:
    explicit ConsoleSwitch (const juce::String& t) : juce::Button (t) {}

    void paintButton (juce::Graphics& g, bool over, bool down) override
    {
        auto r = getLocalBounds().toFloat().reduced (1.5f);
        const bool on = getToggleState();
        g.setColour (juce::Colours::black.withAlpha (0.6f));
        g.fillRoundedRectangle (r.translated (0.0f, 1.5f), 3.0f);
        juce::ColourGradient cap (on ? Colours::goldBright : juce::Colour (over ? 0xff4a4c50 : 0xff3a3c40), r.getX(), r.getY(),
                                  on ? Colours::goldDim : juce::Colour (0xff1c1d20), r.getX(), r.getBottom(), false);
        g.setGradientFill (cap);
        g.fillRoundedRectangle (down ? r.translated (0.0f, 1.0f) : r, 3.0f);
        if (on)
        {
            g.setColour (Colours::goldBright.withAlpha (0.25f));
            g.drawRoundedRectangle (r.expanded (1.0f), 4.0f, 2.0f);
        }
        g.setColour (juce::Colours::black.withAlpha (0.8f));
        g.drawRoundedRectangle (r, 3.0f, 0.8f);
        g.setColour (on ? juce::Colour (0xff1a1406) : juce::Colour (0xffd8d4c8));
        g.setFont (juce::Font (juce::FontOptions (11.5f, juce::Font::bold)));
        g.drawFittedText (getButtonText(), getLocalBounds().reduced (4, 0), juce::Justification::centred, 1, 0.8f);
    }
};

//==============================================================================
/** One setting as a mixing-console module in a metal frame: a vertical fader
    per number (FREQ / GAIN / Q / GR / NOTE...), lit switches for fixed choices,
    or a scribble strip for descriptive text. */
class PluginEditPanel::SettingRow : public juce::Component
{
public:
    SettingRow (const juce::String& settingName, const juce::String& labelText, const juce::String& value, bool edited, int faceIndex)
        : name (settingName), label (labelText), original (value), current (value), isEdited (edited), face (Console::faceFor (faceIndex))
    {
        modeButton.setButtonText ("Aa");
        modeButton.setTooltip ("Type the value instead of using faders");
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

    int idealWidth() const
    {
        if (text != nullptr)   return 210;
        if (combo != nullptr)  return 150;
        if (! switches.empty()) return 120;
        int w = (int) faders.size() * channelW + 2 * framePad;
        if (showPreview())
            w = juce::jmax (w, 150);
        return juce::jmax (w, 104);
    }

    void resized() override
    {
        plate = {};
        auto r = getLocalBounds().reduced (framePad, framePad + 12);
        auto head = r.removeFromTop (26);
        modeButton.setBounds (head.removeFromRight (26).reduced (1, 3));
        nameArea = head.withTrimmedRight (2);
        r.removeFromTop (6);

        if (combo != nullptr)
        {
            combo->setBounds (r.removeFromTop (30));
            return;
        }
        if (text != nullptr)
        {
            text->setBounds (r.removeFromTop (juce::jmin (r.getHeight(), 132)));
            return;
        }
        if (! switches.empty())
        {
            const int h = juce::jmin (34, (r.getHeight() - 10) / (int) switches.size());
            for (auto& s : switches)
                s->setBounds (r.removeFromTop (h).reduced (4, 3));
            return;
        }

        previewArea = showPreview() ? r.removeFromBottom (34) : juce::Rectangle<int>();
        const int x0 = getWidth() / 2 - (int) faders.size() * channelW / 2;
        for (size_t i = 0; i < faders.size(); ++i)
        {
            auto& f = faders[i];
            auto col = juce::Rectangle<int> (x0 + (int) i * channelW, r.getY(), channelW, r.getHeight()).reduced (4, 0);
            f.readout = col.removeFromTop (24);
            col.removeFromTop (4);
            f.caption = col.removeFromBottom (20);
            col.removeFromBottom (4);
            f.slider->setBounds (col.withTrimmedLeft (22).withWidth (36));
        }
    }

    void paint (juce::Graphics& g) override
    {
        const float scale = g.getInternalContext().getPhysicalPixelScaleFactor();
        if (! plate.isValid() || std::abs (plateScale - scale) > 0.001f)
        {
            plate = Console::renderPlate (getWidth(), getHeight(), scale, face.plate);
            plateScale = scale;
        }
        g.drawImage (plate, getLocalBounds().toFloat());

        // silkscreened module name with an accent rule
        auto np = nameArea.toFloat();
        g.setColour (face.ink);
        g.setFont (juce::Font (juce::FontOptions (12.5f, juce::Font::bold)));
        auto nameText = np.reduced (4.0f, 0.0f);
        if (isEdited)
        {
            g.setColour (Colours::goldBright);
            g.fillEllipse (np.getRight() - 9.0f, np.getCentreY() - 3.0f, 6.0f, 6.0f);
            g.setColour (juce::Colours::black.withAlpha (0.6f));
            g.drawEllipse (np.getRight() - 9.0f, np.getCentreY() - 3.0f, 6.0f, 6.0f, 0.6f);
            nameText.removeFromRight (10.0f);
            g.setColour (face.ink);
        }
        g.drawFittedText (label.toUpperCase(), nameText.toNearestInt(), juce::Justification::centredLeft, 1, 0.7f);
        g.setColour (face.accent);
        g.fillRect (np.getX() + 4.0f, np.getBottom() - 2.0f, np.getWidth() - 8.0f, 2.0f);

        for (size_t i = 0; i < faders.size(); ++i)
            paintChannel (g, faders[i], tokens[i]);

        if (! previewArea.isEmpty())
        {
            auto pa = previewArea.toFloat().reduced (2.0f, 4.0f);
            g.setColour (Console::tape);
            g.fillRoundedRectangle (pa, 2.0f);
            g.setColour (Console::tapeInk);
            g.setFont (juce::Font (juce::FontOptions (11.0f, juce::Font::italic)));
            g.drawFittedText (previewText, pa.reduced (5.0f, 1.0f).toNearestInt(), juce::Justification::centred, 2, 0.8f);
        }
    }

private:
    struct Fader
    {
        std::unique_ptr<juce::Slider> slider;
        juce::Rectangle<int> readout, caption;
    };

    bool showPreview() const
    {
        if (tokens.empty())
            return false;
        return ! (tokens.size() == 1 && tokens[0].start == 0 && tokens[0].length == original.length());
    }

    juce::String readoutText (const SettingValue::Token& t) const
    {
        if (t.kind == SettingValue::Kind::note && ! t.dirty)
            return original.substring (t.start, t.start + t.length).replace (" = ", " ").replace (" ms", "ms");
        auto d = t.display();
        if (d.startsWithIgnoreCase (t.caption + " "))
            d = d.substring (t.caption.length() + 1);
        return d.replace (" steady", "").replace (" GR", "");
    }

    void paintChannel (juce::Graphics& g, const Fader& f, const SettingValue::Token& t)
    {
        // LED readout
        auto ro = f.readout.toFloat();
        g.setColour (Console::ledBg);
        g.fillRoundedRectangle (ro, 3.0f);
        g.setColour (juce::Colours::black);
        g.drawRoundedRectangle (ro, 3.0f, 1.0f);
        g.setColour (Console::led.withAlpha (0.12f));
        g.fillRoundedRectangle (ro.reduced (2.0f), 2.0f);
        g.setColour (Console::led);
        g.setFont (juce::Font (juce::FontOptions (juce::Font::getDefaultMonospacedFontName(), 12.0f, juce::Font::bold)));
        g.drawFittedText (readoutText (t), f.readout.reduced (3, 0), juce::Justification::centred, 1, 0.6f);

        // scale beside the fader slot
        auto& s = *f.slider;
        const auto sb = s.getBounds();
        const float top = (float) sb.getY() + 18.0f, bottom = (float) sb.getBottom() - 18.0f;
        const float slotX = (float) sb.getCentreX();
        g.setFont (juce::Font (juce::FontOptions (9.0f)));
        const int ticks = 10;
        for (int k = 0; k <= ticks; ++k)
        {
            const float y = bottom - (bottom - top) * (float) k / (float) ticks;
            const bool major = k % 5 == 0;
            g.setColour (face.ink.withAlpha (major ? 0.75f : 0.38f));
            g.drawLine (slotX - (major ? 14.0f : 10.0f), y, slotX - 6.0f, y, 1.0f);
            g.drawLine (slotX + 6.0f, y, slotX + (major ? 14.0f : 10.0f), y, 1.0f);
        }
        auto labelAt = [&] (double proportion, const juce::String& txt)
        {
            const float y = bottom - (bottom - top) * (float) proportion;
            g.setColour (face.ink.withAlpha (0.85f));
            g.drawText (txt, juce::Rectangle<float> ((float) sb.getX() - 26.0f, y - 6.0f, 30.0f, 12.0f), juce::Justification::centredRight, false);
        };
        if (t.kind == SettingValue::Kind::note)
        {
            auto notes = SettingValue::noteValues();
            const int n = notes.size();
            for (auto nv : { "1/1", "1/4", "1/16", "1/128" })
                labelAt ((double) (n - 1 - notes.indexOf (nv)) / (double) (n - 1), nv);
        }
        else
            for (double p : { 0.0, 0.5, 1.0 })
                labelAt (p, Console::shortNumber (s.proportionOfLengthToValue (p), t.kind));

        // tape caption
        auto cap = f.caption.toFloat();
        g.setColour (Console::tape);
        g.fillRoundedRectangle (cap, 2.0f);
        g.setColour (Console::tapeInk);
        g.setFont (juce::Font (juce::FontOptions (11.0f, juce::Font::bold)));
        g.drawFittedText (t.caption.isNotEmpty() ? t.caption : juce::String ("VALUE"), f.caption.reduced (2, 0), juce::Justification::centred, 1, 0.5f);
    }

    void commit()
    {
        current = SettingValue::rebuild (original, tokens);
        if (onCommit && current != original)
            onCommit (name, current);
    }

    void build (bool forceText)
    {
        for (auto& f : faders) removeChildComponent (f.slider.get());
        for (auto& s : switches) removeChildComponent (s.get());
        faders.clear();
        switches.clear();
        combo.reset();
        text.reset();
        tokens.clear();
        previewText = current;

        auto choices = forceText ? juce::StringArray() : SettingValue::choicesFor (name, current);
        if (choices.size() > 0 && choices.size() <= 8)
        {
            for (auto& c : choices)
            {
                auto sw = std::make_unique<ConsoleSwitch> (c);
                sw->setToggleState (c.equalsIgnoreCase (current.trim()), juce::dontSendNotification);
                sw->onClick = [this, c]
                {
                    for (auto& o : switches)
                        o->setToggleState (o->getButtonText() == c, juce::dontSendNotification);
                    if (onCommit && c != original) onCommit (name, c);
                };
                addAndMakeVisible (*sw);
                switches.push_back (std::move (sw));
            }
            resized();
            return;
        }
        if (! choices.isEmpty())
        {
            combo = std::make_unique<juce::ComboBox>();
            combo->addItemList (choices, 1);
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
            text->setMultiLine (true, true);
            text->setReturnKeyStartsNewLine (false);
            text->setFont (juce::Font (juce::FontOptions (13.5f, juce::Font::italic)));
            text->setColour (juce::TextEditor::backgroundColourId, Console::tape);
            text->setColour (juce::TextEditor::textColourId, Console::tapeInk);
            text->setColour (juce::TextEditor::highlightColourId, Colours::gold.withAlpha (0.4f));
            text->setColour (juce::CaretComponent::caretColourId, Console::tapeInk);
            text->setColour (juce::TextEditor::outlineColourId, juce::Colours::black.withAlpha (0.6f));
            text->setColour (juce::TextEditor::focusedOutlineColourId, Colours::gold);
            text->setIndents (8, 6);
            text->setText (current, false);
            text->applyColourToAllText (Console::tapeInk);
            text->setTooltip ("Scribble strip: type, then press Return to apply");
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

        const auto notes = SettingValue::noteValues();
        for (size_t i = 0; i < tokens.size(); ++i)
        {
            auto& t = tokens[i];
            Fader f;
            f.slider = std::make_unique<juce::Slider> (juce::Slider::LinearVertical, juce::Slider::NoTextBox);
            auto& s = *f.slider;
            if (t.kind == SettingValue::Kind::note)
            {
                // up = longer note; one detent per note value
                const int n = notes.size();
                s.setRange (0.0, (double) (n - 1), 1.0);
                const int idx = juce::jmax (0, notes.indexOf (t.noteValue));
                s.setValue ((double) (n - 1 - idx), juce::dontSendNotification);
                s.setDoubleClickReturnValue (true, (double) (n - 1 - idx));
                s.setTooltip ("Note value: the delay time follows the song BPM");
            }
            else
            {
                juce::NormalisableRange<double> range (t.min, t.max, t.step > 0.0 ? t.step : 0.0);
                if (t.logScale && t.min > 0.0)
                    range.setSkewForCentre (std::sqrt (t.min * t.max));
                s.setNormalisableRange (range);
                s.setValue (t.value, juce::dontSendNotification);
                s.setDoubleClickReturnValue (true, t.originalValue);
                s.setTooltip ("Push the fader and let go to apply. Double-click: template value. Shift-drag: fine.");
                s.getProperties().set ("bipolar", t.min < 0.0 && t.max > 0.0);
            }
            s.setSliderSnapsToMousePosition (false);
            s.setScrollWheelEnabled (false);
            s.setVelocityModeParameters (0.6, 1, 0.09, true, juce::ModifierKeys::shiftModifier);
            s.onValueChange = [this, i, notes]
            {
                auto& tk = tokens[i];
                const double v = faders[i].slider->getValue();
                if (tk.kind == SettingValue::Kind::note)
                    tk.noteValue = notes[notes.size() - 1 - juce::roundToInt (v)];
                else
                    tk.value = v;
                tk.dirty = true;
                previewText = SettingValue::rebuild (original, tokens);
                repaint();
                if (! faders[i].slider->isMouseButtonDown())
                    commit();   // keyboard / double-click reset
            };
            s.onDragEnd = [this] { commit(); };
            addAndMakeVisible (s);
            faders.push_back (std::move (f));
        }
        resized();
    }

    static constexpr int channelW = 84, framePad = 6;

    juce::String name, label, original, current, previewText;
    bool isEdited = false;
    juce::TextButton modeButton;
    std::vector<SettingValue::Token> tokens;
    std::vector<Fader> faders;
    std::vector<std::unique_ptr<ConsoleSwitch>> switches;
    std::unique_ptr<juce::ComboBox> combo;
    std::unique_ptr<juce::TextEditor> text;
    juce::Rectangle<int> nameArea, previewArea;
    juce::Image plate;
    float plateScale = 0.0f;
    Console::Face face;
};

//==============================================================================
PluginEditPanel::PluginEditPanel()
{
    viewport.setViewedComponent (&rowHolder, false);
    viewport.setScrollBarsShown (false, true);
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
        auto* row = rows.add (new SettingRow (name, label, value, edited, rows.size() + (int) (step.plugin.hashCode() & 7)));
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

    // 500-series lunchbox: birch-ply case, black rails behind the modules
    {
        auto box = viewport.getBounds().toFloat().expanded ((float) lunchboxPad);
        g.setColour (juce::Colours::black.withAlpha (0.5f));
        g.fillRoundedRectangle (box.translated (0.0f, 4.0f), 4.0f);
        const float t = (float) lunchboxPad;
        Booth::drawPlyEdge (g, box.withWidth (t), true);
        Booth::drawPlyEdge (g, box.withLeft (box.getRight() - t), true);
        Booth::drawPlyEdge (g, box.withHeight (t), false);
        Booth::drawPlyEdge (g, box.withTop (box.getBottom() - t), false);
        auto inside = box.reduced (t);
        g.setColour (juce::Colour (0xff0a0a0a));
        g.fillRect (inside);
        g.setColour (juce::Colour (0xff1c1c1e));
        g.fillRect (inside.withHeight (16.0f));
        g.fillRect (inside.withTop (inside.getBottom() - 16.0f));
        g.setColour (juce::Colours::black.withAlpha (0.6f));
        g.drawRect (inside, 1.5f);
    }

    auto head = getLocalBounds().reduced (16, 10).withTrimmedTop (40).removeFromTop (62);
    g.setColour (Colours::gold);
    g.setFont (juce::Font (juce::FontOptions (11.5f, juce::Font::bold)));
    g.drawText ((step.vendor + "  /  " + step.slotLabel).toUpperCase(), head.removeFromTop (16), juce::Justification::centredLeft, true);
    g.setColour (Colours::text);
    g.setFont (juce::Font (juce::FontOptions (22.0f, juce::Font::bold)));
    g.drawText (step.fullPluginName(), head.removeFromTop (28), juce::Justification::centredLeft, true);
    g.setColour (Colours::textDim);
    g.setFont (juce::Font (juce::FontOptions (12.0f, juce::Font::italic)));
    g.drawText ("Push a fader and let go to apply  -  double-click returns it to the template  -  Aa to type  -  scroll for more",
                head, juce::Justification::centredLeft, true);
}

void PluginEditPanel::layoutRows()
{
    // modules side by side like a console; scroll sideways
    const int h = juce::jmax (200, viewport.getMaximumVisibleHeight());
    int x = 0;
    for (auto* row : rows)
    {
        const int w = row->idealWidth();
        row->setBounds (x, 0, w, h);
        x += w + 4;
    }
    rowHolder.setSize (juce::jmax (1, x - 4), h);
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
    viewport.setBounds (r.reduced (lunchboxPad));
    layoutRows();
}

} // namespace dg
