#pragma once

#include "DeadGoldLookAndFeel.h"
#include "../Model/TemplateLibrary.h"

namespace dg
{
/** Left panel: search box, genre-tag chips and the list of styles with
    their black & white name covers. */
class StyleBrowser : public juce::Component,
                     private juce::ListBoxModel
{
public:
    StyleBrowser (TemplateLibrary&, ArtworkCache&);

    void refresh();                               // after the library reloads
    void setSelectedId (const juce::String& id);  // keeps the list in sync

    std::function<void (const juce::String& id)> onSelect;
    std::function<void()> onSaveRequested;
    std::function<void (const juce::String& id)> onContextMenu;   // right-click on a style

    void resized() override;

    static juce::StringArray allTags();

private:
    int getNumRows() override { return (int) filtered.size(); }
    void paintListBoxItem (int row, juce::Graphics&, int w, int h, bool selected) override;
    void listBoxItemClicked (int row, const juce::MouseEvent& e) override
    {
        if (e.mods.isPopupMenu())
        {
            if (juce::isPositiveAndBelow (row, (int) filtered.size()) && onContextMenu)
                onContextMenu (library.getTemplates()[(size_t) filtered[(size_t) row]].id);
            return;
        }
        selectRow (row);
    }
    void returnKeyPressed (int row) override { selectRow (row); }
    void selectRow (int row);

    void applyFilter();

    TemplateLibrary& library;
    ArtworkCache& artwork;
    juce::TextEditor search;
    juce::OwnedArray<juce::TextButton> tagButtons;
    juce::String activeTag;   // empty = all
    juce::ListBox list { "styles", this };
    juce::TextButton saveButton { "+  Save as My Template" };
    std::vector<int> filtered;
    juce::String selectedId;
};

} // namespace dg
