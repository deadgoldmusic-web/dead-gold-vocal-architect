#include "StyleBrowser.h"

namespace dg
{
juce::StringArray StyleBrowser::allTags()
{
    return { "All", "Mine", "Melodic Trap", "Rage", "R&B", "Emo-Rap", "Drill", "Pop-Rap", "Auto-Tune Classic" };
}

StyleBrowser::StyleBrowser (TemplateLibrary& lib, ArtworkCache& art) : library (lib), artwork (art)
{
    search.setTextToShowWhenEmpty ("Search artist or style...", Colours::textDim);
    search.setFont (juce::Font (juce::FontOptions (14.0f)));
    search.onTextChange = [this] { applyFilter(); };
    addAndMakeVisible (search);

    for (auto& tag : allTags())
    {
        auto* b = tagButtons.add (new juce::TextButton (tag));
        b->setClickingTogglesState (true);
        b->setRadioGroupId (2002);
        b->setToggleState (tag == "All", juce::dontSendNotification);
        b->onClick = [this, b, tag]
        {
            if (b->getToggleState())
            {
                activeTag = tag == "All" ? juce::String() : tag;
                applyFilter();
            }
        };
        addAndMakeVisible (b);
    }

    saveButton.setTooltip ("Save the current style with your card order, on/off cards and accepted AI Assistant changes (all 4 roles) as your own template");
    saveButton.onClick = [this] { if (onSaveRequested) onSaveRequested(); };
    addAndMakeVisible (saveButton);

    list.setRowHeight (62);
    list.setColour (juce::ListBox::backgroundColourId, juce::Colours::transparentBlack);
    addAndMakeVisible (list);
    applyFilter();
}

void StyleBrowser::refresh()
{
    applyFilter();
}

void StyleBrowser::setSelectedId (const juce::String& id)
{
    selectedId = id;
    list.repaint();
}

void StyleBrowser::applyFilter()
{
    filtered.clear();
    auto q = search.getText().trim();
    auto& ts = library.getTemplates();
    for (size_t i = 0; i < ts.size(); ++i)
    {
        auto& t = ts[i];
        if (activeTag == "Mine" ? ! t.userTemplate : (activeTag.isNotEmpty() && ! t.genreTags.contains (activeTag)))
            continue;
        if (q.isNotEmpty() && ! (t.displayName.containsIgnoreCase (q) || t.inspiredBy.containsIgnoreCase (q)
                                 || t.genreTags.joinIntoString (" ").containsIgnoreCase (q) || t.vibe.containsIgnoreCase (q)))
            continue;
        filtered.push_back ((int) i);
    }
    list.updateContent();
    list.repaint();
}

void StyleBrowser::paintListBoxItem (int row, juce::Graphics& g, int w, int h, bool)
{
    if (! juce::isPositiveAndBelow (row, (int) filtered.size()))
        return;
    auto& t = library.getTemplates()[(size_t) filtered[(size_t) row]];
    const bool sel = t.id == selectedId;

    auto r = juce::Rectangle<int> (0, 0, w, h).reduced (2, 3);
    if (sel)
    {
        g.setColour (Colours::cardHover);
        g.fillRoundedRectangle (r.toFloat(), 6.0f);
        g.setColour (Colours::gold);
        g.drawRoundedRectangle (r.toFloat(), 6.0f, 1.0f);
    }

    auto img = r.removeFromLeft (r.getHeight()).reduced (3);
    g.drawImage (artwork.get (t, 112), img.toFloat(), juce::RectanglePlacement::centred);

    r.removeFromLeft (8);
    auto top = r.removeFromTop (r.getHeight() / 2);
    g.setColour (Colours::text);
    g.setFont (juce::Font (juce::FontOptions (14.0f, juce::Font::bold)));
    g.drawText (t.inspiredBy.isNotEmpty() ? t.inspiredBy : t.displayName, top, juce::Justification::bottomLeft, true);
    g.setColour (sel ? Colours::gold : Colours::textDim);
    g.setFont (juce::Font (juce::FontOptions (11.5f)));
    g.drawText (t.userTemplate ? "My template - based on " + t.basedOn
                               : (t.inspiredBy.isNotEmpty() ? t.displayName : t.genreTags.joinIntoString (" / ")), r.withTrimmedTop (2),
                juce::Justification::topLeft, true);
}

void StyleBrowser::selectRow (int row)
{
    if (! juce::isPositiveAndBelow (row, (int) filtered.size()))
        return;
    selectedId = library.getTemplates()[(size_t) filtered[(size_t) row]].id;
    list.repaint();
    if (onSelect)
        onSelect (selectedId);
}

void StyleBrowser::resized()
{
    auto r = getLocalBounds();
    search.setBounds (r.removeFromTop (32));
    r.removeFromTop (8);

    // tag chips flow onto as many rows as needed
    auto chipArea = r;
    int x = chipArea.getX(), y = chipArea.getY();
    const int chipH = 24, gap = 5;
    for (auto* b : tagButtons)
    {
        auto tw = (int) juce::GlyphArrangement::getStringWidth (juce::Font (juce::FontOptions (12.0f, juce::Font::bold)), b->getButtonText()) + 18;
        if (x + tw > chipArea.getRight())
        {
            x = chipArea.getX();
            y += chipH + gap;
        }
        b->setBounds (x, y, tw, chipH);
        x += tw + gap;
    }
    r.setTop (y + chipH + 10);
    saveButton.setBounds (r.removeFromBottom (32));
    r.removeFromBottom (8);
    list.setBounds (r);
}

} // namespace dg
