#include "ChainView.h"

namespace dg
{
static juce::Font bodyFont()  { return juce::Font (juce::FontOptions (13.0f)); }
static juce::Font labelFont() { return juce::Font (juce::FontOptions (12.0f)); }

//==============================================================================
ChainCard::ChainCard()
{
    powerButton.setClickingTogglesState (true);
    powerButton.setTooltip ("Switch this plugin on/off in the recipe and exports");
    powerButton.onClick = [this]
    {
        powerButton.setButtonText (powerButton.getToggleState() ? "ON" : "OFF");
        if (onToggle)
            onToggle (step.templateIndex, powerButton.getToggleState());
    };
    addAndMakeVisible (powerButton);

    copyButton.setTooltip ("Copy this plugin's settings to the clipboard");
    copyButton.onClick = [this]
    {
        juce::SystemClipboard::copyTextToClipboard (step.copyText());
        if (onStatus)
            onStatus ("Copied " + step.plugin + " settings");
    };
    addAndMakeVisible (copyButton);

    openButton.setTooltip ("Open the hosted plugin's own window");
    openButton.onClick = [this] { if (onOpen) onOpen (step.templateIndex); };
    addChildComponent (openButton);
}

void ChainCard::setStep (const ResolvedStep& s, int displayIndex, const CardBadge& b)
{
    step = s;
    badge = b;
    index = displayIndex;
    openButton.setVisible (b.canOpen);
    resized();
    powerButton.setToggleState (s.enabled, juce::dontSendNotification);
    powerButton.setButtonText (s.enabled ? "ON" : "OFF");
    repaint();
}

juce::TextLayout ChainCard::layoutValue (const juce::String& value, float width) const
{
    juce::AttributedString as;
    as.setWordWrap (juce::AttributedString::byWord);
    as.append (value, bodyFont(), Colours::text);
    juce::TextLayout tl;
    tl.createLayout (as, juce::jmax (40.0f, width));
    return tl;
}

int ChainCard::getIdealHeight (int width) const
{
    const float valueW = (float) (width - 2 * pad - nameColW);
    float h = (float) headerH + 4.0f;
    if (badge.text.isNotEmpty())
        h += layoutValue (badge.text, (float) (width - 2 * pad)).getHeight() + 8.0f;
    if (step.purpose.isNotEmpty())
        h += 20.0f;
    for (auto& kv : step.settings)
        h += juce::jmax (18.0f, layoutValue (kv.second, valueW).getHeight() + 4.0f);
    if (step.notes.isNotEmpty())
        h += layoutValue ("Note: " + step.notes, (float) (width - 2 * pad)).getHeight() + 6.0f;
    return (int) std::ceil (h + (float) pad);
}

void ChainCard::resized()
{
    auto header = getLocalBounds().removeFromTop (headerH).reduced (8, 8);
    powerButton.setBounds (header.removeFromRight (48));
    header.removeFromRight (6);
    copyButton.setBounds (header.removeFromRight (56));
    header.removeFromRight (6);
    openButton.setBounds (header.removeFromRight (56));
}

void ChainCard::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat().reduced (1.0f);
    const bool on = step.enabled;

    g.setColour (on ? Colours::card : Colours::card.withAlpha (0.55f));
    g.fillRoundedRectangle (r, 8.0f);
    g.setColour (dragHover ? Colours::goldBright : (on ? Colours::outline : Colours::outline.withAlpha (0.5f)));
    g.drawRoundedRectangle (r, 8.0f, dragHover ? 2.0f : 1.0f);

    // gold spine on the left like a rack ear
    g.setColour (on ? Colours::gold : Colours::goldDim.withAlpha (0.5f));
    g.fillRoundedRectangle (r.withWidth (4.0f), 2.0f);

    // drag handle (grip dots)
    auto handle = handleArea().toFloat();
    g.setColour (Colours::textDim);
    for (int row = 0; row < 3; ++row)
        for (int col = 0; col < 2; ++col)
            g.fillEllipse (handle.getCentreX() - 4.0f + (float) col * 6.0f, handle.getCentreY() - 7.0f + (float) row * 6.0f, 2.5f, 2.5f);

    // header text
    auto header = getLocalBounds().removeFromTop (headerH).withTrimmedLeft (28).withTrimmedRight (badge.canOpen ? 188 : 126);
    const float alpha = on ? 1.0f : 0.45f;

    g.setColour (Colours::gold.withAlpha (alpha));
    g.setFont (juce::Font (juce::FontOptions (11.0f, juce::Font::bold)));
    auto slotText = juce::String (index) + "  " + step.slotLabel.toUpperCase();
    g.drawText (slotText, header.removeFromTop (headerH / 2).withTrimmedTop (5), juce::Justification::bottomLeft, true);

    g.setColour (Colours::text.withAlpha (alpha));
    g.setFont (juce::Font (juce::FontOptions (15.0f, juce::Font::bold)));
    juce::String title = step.fullPluginName();
    g.drawText (title, header.withTrimmedBottom (2), juce::Justification::centredLeft, true);

    // vendor badge
    {
        auto titleW = juce::GlyphArrangement::getStringWidth (g.getCurrentFont(), title);
        auto vendorPill = juce::Rectangle<float> ((float) header.getX() + titleW + 10.0f, (float) header.getY() + 3.0f, 86.0f, 15.0f);
        if (vendorPill.getRight() < (float) header.getRight())
        {
            g.setColour (Colours::outline.withAlpha (alpha));
            g.fillRoundedRectangle (vendorPill, 7.0f);
            g.setColour (Colours::textDim.withAlpha (alpha));
            g.setFont (juce::Font (juce::FontOptions (10.0f, juce::Font::bold)));
            g.drawText (step.vendor.toUpperCase(), vendorPill, juce::Justification::centred);
        }
    }

    // body
    auto body = getLocalBounds().withTrimmedTop (headerH + 4).reduced (pad, 0);
    if (badge.text.isNotEmpty())
    {
        juce::AttributedString as;
        as.setWordWrap (juce::AttributedString::byWord);
        as.append (badge.text, juce::Font (juce::FontOptions (12.0f, juce::Font::bold)), badge.colour);
        juce::TextLayout tl;
        tl.createLayout (as, (float) body.getWidth() - 12.0f);
        auto pill = body.removeFromTop ((int) tl.getHeight() + 6);
        g.setColour (badge.colour.withAlpha (0.12f));
        g.fillRoundedRectangle (pill.toFloat(), 5.0f);
        tl.draw (g, pill.toFloat().reduced (6.0f, 3.0f));
        body.removeFromTop (2);
    }
    if (step.purpose.isNotEmpty())
    {
        g.setColour (Colours::textDim.withAlpha (alpha));
        g.setFont (juce::Font (juce::FontOptions (12.5f, juce::Font::italic)));
        g.drawText (step.purpose, body.removeFromTop (20), juce::Justification::topLeft, true);
    }

    const float valueW = (float) (body.getWidth() - nameColW);
    for (auto& [name, value] : step.settings)
    {
        auto tl = layoutValue (value, valueW);
        auto rowH = (int) juce::jmax (18.0f, tl.getHeight() + 4.0f);
        auto row = body.removeFromTop (rowH);

        const bool ai = step.adjusted.contains (name);
        g.setColour ((ai ? Colours::goldBright : Colours::textDim).withAlpha (alpha));
        g.setFont (ai ? juce::Font (juce::FontOptions (12.0f, juce::Font::bold)) : labelFont());
        g.drawText (ai ? juce::String (juce::CharPointer_UTF8 ("\xe2\x80\xa2 ")) + name : name, row.withWidth (nameColW - 8).withHeight (18), juce::Justification::centredLeft, true);

        g.setOpacity (alpha);
        tl.draw (g, row.withTrimmedLeft (nameColW).toFloat().withTrimmedTop (1.0f));
        g.setOpacity (1.0f);
    }

    if (step.notes.isNotEmpty())
    {
        juce::AttributedString as;
        as.setWordWrap (juce::AttributedString::byWord);
        as.append ("Note: " + step.notes, juce::Font (juce::FontOptions (12.0f, juce::Font::italic)), Colours::goldBright.withAlpha (0.85f * alpha));
        juce::TextLayout tl;
        tl.createLayout (as, (float) body.getWidth());
        tl.draw (g, body.withTrimmedTop (4).toFloat());
    }
}

void ChainCard::mouseDown (const juce::MouseEvent&) {}

void ChainCard::mouseDrag (const juce::MouseEvent& e)
{
    if (! handleArea().contains (e.getMouseDownPosition()) && e.getMouseDownY() > headerH)
        return;

    if (auto* container = juce::DragAndDropContainer::findParentDragContainerFor (this))
        if (! container->isDragAndDropActive())
            container->startDragging ("chaincard:" + juce::String (step.templateIndex), this);
}

bool ChainCard::isInterestedInDragSource (const SourceDetails& d)
{
    return d.description.toString().startsWith ("chaincard:") && d.sourceComponent.get() != this;
}

void ChainCard::itemDropped (const SourceDetails& d)
{
    dragHover = false;
    repaint();
    auto from = d.description.toString().fromFirstOccurrenceOf (":", false, false).getIntValue();
    if (onReorder && from != step.templateIndex)
        onReorder (from, step.templateIndex);
}

//==============================================================================
ChainView::ChainView() = default;

void ChainView::setRecipe (const ResolvedRecipe& recipe)
{
    // Reuse card components where possible to avoid flicker.
    while (cards.size() > (int) recipe.chain.size())
        cards.removeLast();
    while (cards.size() < (int) recipe.chain.size())
    {
        auto* c = cards.add (new ChainCard());
        c->onToggle = [this] (int idx, bool en) { if (onToggle) onToggle (idx, en); };
        c->onStatus = [this] (const juce::String& s) { if (onStatus) onStatus (s); };
        c->onOpen = [this] (int idx) { if (onOpen) onOpen (idx); };
        c->onReorder = [this] (int from, int to)
        {
            auto order = currentOrder;
            auto itFrom = std::find (order.begin(), order.end(), from);
            if (itFrom == order.end())
                return;
            order.erase (itFrom);
            auto itTo = std::find (order.begin(), order.end(), to);
            order.insert (itTo, from);   // dropped card goes before the target
            if (onReorder)
                onReorder (order);
        };
        addAndMakeVisible (c);
    }

    currentOrder.clear();
    for (size_t i = 0; i < recipe.chain.size(); ++i)
    {
        cards[(int) i]->setStep (recipe.chain[i], (int) i + 1, badgeFor ? badgeFor (recipe.chain[i]) : CardBadge {});
        currentOrder.push_back (recipe.chain[i].templateIndex);
    }
    layoutCards (getWidth());
}

void ChainView::layoutCards (int width)
{
    if (width <= 0)
        return;
    int y = 0;
    for (auto* c : cards)
    {
        auto h = c->getIdealHeight (width);
        c->setBounds (0, y, width, h);
        y += h + 8;
    }
    setSize (width, juce::jmax (y, 1));
}

} // namespace dg
