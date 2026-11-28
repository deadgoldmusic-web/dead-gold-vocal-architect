#include "SendsPanel.h"

namespace dg
{
static constexpr int kPad = 10, kHeader = 44, kRowGap = 2, kTableRowH = 18;

SendsPanel::SendsPanel() = default;

juce::TextLayout SendsPanel::makeLayout (const juce::String& text, float width, juce::Font f, juce::Colour c) const
{
    juce::AttributedString as;
    as.setWordWrap (juce::AttributedString::byWord);
    as.append (text, f, c);
    juce::TextLayout tl;
    tl.createLayout (as, juce::jmax (40.0f, width));
    return tl;
}

static juce::String settingsLine (const ResolvedStep& st)
{
    juce::StringArray parts;
    for (auto& [k, v] : st.settings)
        parts.add (k + ": " + v);
    return parts.joinIntoString ("  |  ");
}

int SendsPanel::measureBus (const ResolvedSend& bus, int width) const
{
    const float w = (float) (width - 2 * kPad);
    float h = (float) kHeader;
    if (bus.purpose.isNotEmpty())
        h += makeLayout (bus.purpose, w, juce::Font (juce::FontOptions (12.0f, juce::Font::italic)), Colours::textDim).getHeight() + 4.0f;
    for (auto& st : bus.chain)
    {
        h += 18.0f;
        h += makeLayout (settingsLine (st), w, juce::Font (juce::FontOptions (12.0f)), Colours::text).getHeight() + 6.0f;
    }
    if (bus.notes.isNotEmpty())
        h += makeLayout ("Note: " + bus.notes, w, juce::Font (juce::FontOptions (11.5f, juce::Font::italic)), Colours::goldBright).getHeight() + 4.0f;
    return (int) std::ceil (h + (float) kPad);
}

void SendsPanel::setRecipe (const ResolvedRecipe& r)
{
    recipe = r;
    blocks.clear();
    for (size_t i = 0; i < recipe.sends.size(); ++i)
    {
        Block b;
        b.copy = std::make_unique<juce::TextButton> ("Copy");
        b.copy->setTooltip ("Copy this send's plugins and settings");
        b.copy->onClick = [this, i]
        {
            auto& bus = recipe.sends[i];
            juce::String s;
            s << bus.busName << " (" << bus.type << ", send " << bus.sendLevel << ")\n";
            if (bus.purpose.isNotEmpty()) s << bus.purpose << "\n";
            for (auto& st : bus.chain)
                s << st.copyText();
            juce::SystemClipboard::copyTextToClipboard (s);
            if (onStatus) onStatus ("Copied " + bus.busName);
        };
        addAndMakeVisible (*b.copy);
        blocks.push_back (std::move (b));
    }
    layoutContent (getWidth());
    repaint();
}

void SendsPanel::layoutContent (int width)
{
    if (width <= 0)
        return;
    int y = 0;
    for (size_t i = 0; i < recipe.sends.size(); ++i)
    {
        blocks[i].y = y;
        blocks[i].h = measureBus (recipe.sends[i], width);
        y += blocks[i].h + 8;
    }
    tableY = y;
    y += 30 + (int) recipe.delayTable.size() * kTableRowH + kPad;
    setSize (width, y);
    resized();
}

void SendsPanel::resized()
{
    for (auto& b : blocks)
        if (b.copy != nullptr)
            b.copy->setBounds (getWidth() - kPad - 52, b.y + 8, 52, 24);
}

void SendsPanel::paint (juce::Graphics& g)
{
    const float w = (float) (getWidth() - 2 * kPad);

    for (size_t i = 0; i < recipe.sends.size(); ++i)
    {
        auto& bus = recipe.sends[i];
        auto area = juce::Rectangle<int> (0, blocks[i].y, getWidth(), blocks[i].h);

        g.setColour (Colours::card);
        g.fillRoundedRectangle (area.toFloat().reduced (0.5f), 8.0f);
        g.setColour (Colours::outline);
        g.drawRoundedRectangle (area.toFloat().reduced (0.5f), 8.0f, 1.0f);

        // type tag colour
        auto typeCol = bus.type == "delay" ? Colours::gold : bus.type == "reverb" ? juce::Colour (0xff8fa8c8) : juce::Colour (0xffc88fc0);
        g.setColour (typeCol);
        g.fillRoundedRectangle (area.toFloat().withWidth (4.0f).reduced (0.0f, 1.0f), 2.0f);

        auto inner = area.reduced (kPad, 6);
        auto head = inner.removeFromTop (kHeader - 6).withTrimmedRight (60);
        g.setColour (bus.levelAdjusted ? Colours::goldBright : typeCol);
        g.setFont (juce::Font (juce::FontOptions (10.5f, juce::Font::bold)));
        g.drawText (bus.type.toUpperCase() + "  /  SEND " + bus.sendLevel + (bus.preFader ? "  PRE" : "") + (bus.levelAdjusted ? "  (edited)" : ""),
                    head.removeFromTop (16), juce::Justification::centredLeft, true);
        g.setColour (Colours::text);
        g.setFont (juce::Font (juce::FontOptions (14.0f, juce::Font::bold)));
        g.drawText (bus.busName, head, juce::Justification::centredLeft, true);

        if (bus.purpose.isNotEmpty())
        {
            auto tl = makeLayout (bus.purpose, w, juce::Font (juce::FontOptions (12.0f, juce::Font::italic)), Colours::textDim);
            tl.draw (g, inner.removeFromTop ((int) tl.getHeight() + 4).toFloat());
        }

        for (auto& st : bus.chain)
        {
            g.setColour (Colours::goldBright);
            g.setFont (juce::Font (juce::FontOptions (12.5f, juce::Font::bold)));
            g.drawText (st.vendorAndName(), inner.removeFromTop (18), juce::Justification::centredLeft, true);
            auto tl = makeLayout (settingsLine (st), w, juce::Font (juce::FontOptions (12.0f)), Colours::text);
            tl.draw (g, inner.removeFromTop ((int) tl.getHeight() + 6).toFloat());
        }

        if (bus.notes.isNotEmpty())
        {
            auto tl = makeLayout ("Note: " + bus.notes, w, juce::Font (juce::FontOptions (11.5f, juce::Font::italic)), Colours::goldBright);
            tl.draw (g, inner.removeFromTop ((int) tl.getHeight() + 4).toFloat());
        }
    }

    // Delay-time table
    auto t = juce::Rectangle<int> (0, tableY, getWidth(), getHeight() - tableY);
    g.setColour (Colours::card);
    g.fillRoundedRectangle (t.toFloat().reduced (0.5f), 8.0f);
    auto ti = t.reduced (kPad, 6);
    g.setColour (Colours::gold);
    g.setFont (juce::Font (juce::FontOptions (11.0f, juce::Font::bold)));
    g.drawText ("DELAY TIMES @ " + juce::String (recipe.bpm, 1) + " BPM", ti.removeFromTop (22), juce::Justification::centredLeft);

    g.setFont (juce::Font (juce::FontOptions (12.5f)));
    for (auto& row : recipe.delayTable)
    {
        auto r = ti.removeFromTop (kTableRowH);
        g.setColour (Colours::text);
        g.drawText (row.note.longName(), r.removeFromLeft (r.getWidth() / 2), juce::Justification::centredLeft);
        g.setColour (Colours::goldBright);
        g.drawText (DelayCalculator::formatMs (row.ms), r.removeFromLeft (r.getWidth() * 3 / 5), juce::Justification::centredRight);
        g.setColour (Colours::textDim);
        g.drawText (DelayCalculator::formatHz (row.hz), r, juce::Justification::centredRight);
    }
    juce::ignoreUnused (kRowGap);
}

} // namespace dg
