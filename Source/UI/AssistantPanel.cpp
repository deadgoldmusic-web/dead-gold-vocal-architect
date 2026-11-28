#include "AssistantPanel.h"

namespace dg
{
static constexpr int kRowPad = 10, kCheck = 18;

static juce::TextLayout makeText (const juce::String& s, float w, juce::Font f, juce::Colour c)
{
    juce::AttributedString as;
    as.setWordWrap (juce::AttributedString::byWord);
    as.append (s, f, c);
    juce::TextLayout tl;
    tl.createLayout (as, juce::jmax (40.0f, w));
    return tl;
}

AssistantPanel::AssistantPanel()
{
    viewport.setViewedComponent (&list, false);
    viewport.setScrollBarsShown (true, false);
    addAndMakeVisible (viewport);

    applyButton.onClick = [this]
    {
        std::vector<VocalAssistant::Adjustment> sel;
        for (auto& a : report.adjustments)
            if (a.selected)
                sel.push_back (a);
        if (onApply)
            onApply (sel);
    };
    allButton.onClick = [this]
    {
        bool any = false;
        for (auto& a : report.adjustments) any |= ! a.selected;
        for (auto& a : report.adjustments) a.selected = any;
        list.repaint();
    };
    cancelButton.onClick = [this] { if (onClose) onClose(); };
    for (auto* b : { &applyButton, &allButton, &cancelButton })
        addAndMakeVisible (b);
}

void AssistantPanel::setReport (const VocalAssistant::Report& r, const juce::String& styleName, const juce::String& roleName)
{
    report = r;
    title = "VOCAL ASSISTANT - " + juce::String ((int) report.adjustments.size()) + " PREDICTED ADJUSTMENTS";
    subtitle = styleName + " / " + roleName + "   |   analysed " + juce::String (report.secondsAnalysed, 1) + " s of "
             + (report.hadBeat ? "vocal + beat" : "vocal only (no beat)");
    applyButton.setEnabled (! report.adjustments.empty());
    resized();
    repaint();
}

void AssistantPanel::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colours::black.withAlpha (0.55f));   // dim the booth behind
    auto box = getLocalBounds().reduced (30, 24).toFloat();
    Booth::drawGlassPanel (g, box);
    g.setColour (juce::Colour (0xf20c0c0e));
    g.fillRoundedRectangle (box.reduced (1.0f), 10.0f);
    g.setColour (Colours::gold);
    g.drawRoundedRectangle (box, 10.0f, 1.5f);

    auto head = box.reduced (18.0f, 12.0f).removeFromTop (44.0f);
    g.setFont (juce::Font (juce::FontOptions (15.0f, juce::Font::bold)));
    g.drawText (title, head.removeFromTop (22.0f), juce::Justification::centredLeft);
    g.setColour (Colours::textDim);
    g.setFont (juce::Font (juce::FontOptions (12.5f)));
    g.drawText (subtitle, head, juce::Justification::centredLeft);
}

void AssistantPanel::resized()
{
    auto box = getLocalBounds().reduced (30, 24).reduced (18, 12);
    box.removeFromTop (50);
    auto buttons = box.removeFromBottom (36);
    cancelButton.setBounds (buttons.removeFromRight (100));
    buttons.removeFromRight (8);
    applyButton.setBounds (buttons.removeFromRight (150));
    buttons.removeFromRight (8);
    allButton.setBounds (buttons.removeFromRight (110));
    box.removeFromBottom (8);
    viewport.setBounds (box);
    list.setSize (viewport.getMaximumVisibleWidth(), list.layout (viewport.getMaximumVisibleWidth()));
}

//==============================================================================
int AssistantPanel::List::layout (int width)
{
    rows.clear();
    const float textW = (float) (width - kCheck - 3 * kRowPad);
    int y = 0;
    for (auto& a : owner.report.adjustments)
    {
        auto before = makeText (a.before, textW * 0.5f - 20.0f, juce::Font (juce::FontOptions (13.0f)), Colours::textDim);
        auto after  = makeText (a.after,  textW * 0.5f - 20.0f, juce::Font (juce::FontOptions (13.0f, juce::Font::bold)), Colours::goldBright);
        auto reason = makeText (a.reason, textW, juce::Font (juce::FontOptions (12.0f, juce::Font::italic)), Colours::text);
        int h = 22 + (int) juce::jmax (before.getHeight(), after.getHeight()) + 4 + (int) reason.getHeight() + 2 * kRowPad;
        rows.emplace_back (0, y, width, h);
        y += h + 6;
    }

    juce::String notes;
    for (auto& n : owner.report.mixNotes)
        notes << "-  " << n << "\n";
    if (owner.report.adjustments.empty())
        notes = "No changes predicted: this preset already fits the analysed vocal and beat.\n" + notes;
    auto tl = makeText (notes.trimEnd(), (float) (width - 2 * kRowPad), juce::Font (juce::FontOptions (12.5f)), Colours::text);
    notesArea = { 0, y + 4, width, notes.isEmpty() ? 0 : (int) tl.getHeight() + 34 };
    return notesArea.getBottom() + 4;
}

void AssistantPanel::List::paint (juce::Graphics& g)
{
    const float textW = (float) (getWidth() - kCheck - 3 * kRowPad);
    for (size_t i = 0; i < rows.size() && i < owner.report.adjustments.size(); ++i)
    {
        auto& a = owner.report.adjustments[i];
        auto r = rows[i];
        g.setColour (a.selected ? Colours::card : Colours::card.withAlpha (0.5f));
        g.fillRoundedRectangle (r.toFloat(), 8.0f);
        g.setColour (a.selected ? Colours::goldDim : Colours::outline);
        g.drawRoundedRectangle (r.toFloat().reduced (0.5f), 8.0f, 1.0f);

        auto inner = r.reduced (kRowPad);
        auto check = inner.removeFromLeft (kCheck).removeFromTop (kCheck).toFloat();
        g.setColour (a.selected ? Colours::gold : Colours::outline);
        g.fillRoundedRectangle (check, 4.0f);
        if (a.selected)
        {
            juce::Path tick;
            tick.startNewSubPath (check.getX() + 4.0f, check.getCentreY());
            tick.lineTo (check.getX() + 8.0f, check.getBottom() - 4.0f);
            tick.lineTo (check.getRight() - 3.0f, check.getY() + 4.0f);
            g.setColour (Colours::background);
            g.strokePath (tick, juce::PathStrokeType (2.0f));
        }
        inner.removeFromLeft (kRowPad);

        g.setColour (Colours::gold);
        g.setFont (juce::Font (juce::FontOptions (12.0f, juce::Font::bold)));
        g.drawText (a.target.toUpperCase(), inner.removeFromTop (20), juce::Justification::centredLeft, true);

        auto before = makeText (a.before, textW * 0.5f - 20.0f, juce::Font (juce::FontOptions (13.0f)), Colours::textDim);
        auto after  = makeText (a.after,  textW * 0.5f - 20.0f, juce::Font (juce::FontOptions (13.0f, juce::Font::bold)), Colours::goldBright);
        const int vh = (int) juce::jmax (before.getHeight(), after.getHeight());
        auto valueRow = inner.removeFromTop (vh + 4);
        auto left = valueRow.removeFromLeft ((int) (textW * 0.5f) - 20);
        before.draw (g, left.toFloat());
        auto arrow = valueRow.removeFromLeft (40);
        g.setColour (Colours::gold);
        g.setFont (juce::Font (juce::FontOptions (14.0f, juce::Font::bold)));
        g.drawText ("->", arrow.withHeight (18), juce::Justification::centred);
        after.draw (g, valueRow.toFloat());

        auto reason = makeText (a.reason, textW, juce::Font (juce::FontOptions (12.0f, juce::Font::italic)), Colours::text);
        reason.draw (g, inner.toFloat());
    }

    if (notesArea.getHeight() > 0)
    {
        auto r = notesArea;
        g.setColour (Colours::card.withAlpha (0.6f));
        g.fillRoundedRectangle (r.toFloat(), 8.0f);
        r.reduce (kRowPad, 8);
        g.setColour (Colours::gold);
        g.setFont (juce::Font (juce::FontOptions (12.0f, juce::Font::bold)));
        g.drawText ("MIX NOTES", r.removeFromTop (18), juce::Justification::centredLeft);
        juce::String notes;
        for (auto& n : owner.report.mixNotes)
            notes << "-  " << n << "\n";
        if (owner.report.adjustments.empty())
            notes = "No changes predicted: this preset already fits the analysed vocal and beat.\n" + notes;
        makeText (notes.trimEnd(), (float) r.getWidth(), juce::Font (juce::FontOptions (12.5f)), Colours::text).draw (g, r.toFloat());
    }
}

void AssistantPanel::List::mouseUp (const juce::MouseEvent& e)
{
    for (size_t i = 0; i < rows.size() && i < owner.report.adjustments.size(); ++i)
        if (rows[i].contains (e.getPosition()))
        {
            owner.report.adjustments[i].selected = ! owner.report.adjustments[i].selected;
            repaint();
            return;
        }
}

} // namespace dg
