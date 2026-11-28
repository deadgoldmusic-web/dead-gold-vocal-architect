#include "DeadGoldLookAndFeel.h"
#include "../Model/TemplateLibrary.h"

namespace dg
{
DeadGoldLookAndFeel::DeadGoldLookAndFeel()
{
    setColourScheme ({ Colours::background, Colours::panel, Colours::card, Colours::outline,
                       Colours::text, Colours::gold, Colours::background, Colours::goldDim, Colours::text });

    setColour (juce::ResizableWindow::backgroundColourId, Colours::background);
    setColour (juce::TextButton::buttonColourId, Colours::card);
    setColour (juce::TextButton::buttonOnColourId, Colours::gold);
    setColour (juce::TextButton::textColourOffId, Colours::text);
    setColour (juce::TextButton::textColourOnId, Colours::background);
    setColour (juce::ComboBox::backgroundColourId, Colours::card);
    setColour (juce::ComboBox::outlineColourId, Colours::outline);
    setColour (juce::ComboBox::textColourId, Colours::text);
    setColour (juce::ComboBox::arrowColourId, Colours::gold);
    setColour (juce::PopupMenu::backgroundColourId, Colours::panel);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, Colours::goldDim);
    setColour (juce::PopupMenu::textColourId, Colours::text);
    setColour (juce::PopupMenu::highlightedTextColourId, Colours::text);
    setColour (juce::TextEditor::backgroundColourId, Colours::panel);
    setColour (juce::TextEditor::textColourId, Colours::text);
    setColour (juce::TextEditor::outlineColourId, Colours::outline);
    setColour (juce::TextEditor::focusedOutlineColourId, Colours::gold);
    setColour (juce::TextEditor::highlightColourId, Colours::goldDim);
    setColour (juce::Label::textColourId, Colours::text);
    setColour (juce::Slider::thumbColourId, Colours::gold);
    setColour (juce::Slider::trackColourId, Colours::goldDim);
    setColour (juce::Slider::textBoxTextColourId, Colours::text);
    setColour (juce::Slider::textBoxOutlineColourId, Colours::outline);
    setColour (juce::Slider::textBoxBackgroundColourId, Colours::card);
    setColour (juce::ToggleButton::tickColourId, Colours::gold);
    setColour (juce::ToggleButton::textColourId, Colours::text);
    setColour (juce::ScrollBar::thumbColourId, Colours::goldDim);
}

void DeadGoldLookAndFeel::drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour&, bool highlighted, bool down)
{
    auto r = b.getLocalBounds().toFloat().reduced (0.5f);
    auto on = b.getToggleState();
    auto fill = on ? Colours::gold : (down ? Colours::goldDim : highlighted ? Colours::cardHover : Colours::card);
    g.setColour (fill);
    g.fillRoundedRectangle (r, 6.0f);
    g.setColour (on || highlighted ? Colours::gold : Colours::outline);
    g.drawRoundedRectangle (r, 6.0f, 1.0f);
}

void DeadGoldLookAndFeel::drawComboBox (juce::Graphics& g, int w, int h, bool, int, int, int, int, juce::ComboBox& box)
{
    auto r = juce::Rectangle<float> (0, 0, (float) w, (float) h).reduced (0.5f);
    g.setColour (Colours::card);
    g.fillRoundedRectangle (r, 6.0f);
    g.setColour (box.hasKeyboardFocus (true) ? Colours::gold : Colours::outline);
    g.drawRoundedRectangle (r, 6.0f, 1.0f);

    juce::Path arrow;
    const float ax = (float) w - 16.0f, ay = (float) h * 0.5f;
    arrow.addTriangle (ax - 4.0f, ay - 2.0f, ax + 4.0f, ay - 2.0f, ax, ay + 3.0f);
    g.setColour (Colours::gold);
    g.fillPath (arrow);
}

juce::Font DeadGoldLookAndFeel::getComboBoxFont (juce::ComboBox&)
{
    return juce::Font (juce::FontOptions (14.0f));
}

juce::Font DeadGoldLookAndFeel::getTextButtonFont (juce::TextButton&, int h)
{
    return juce::Font (juce::FontOptions (juce::jmin (14.0f, (float) h * 0.5f), juce::Font::bold));
}

void DeadGoldLookAndFeel::drawPopupMenuBackground (juce::Graphics& g, int w, int h)
{
    g.fillAll (Colours::panel);
    g.setColour (Colours::goldDim);
    g.drawRect (0, 0, w, h, 1);
}

//==============================================================================
juce::File ArtworkCache::findUserArtwork (const VocalTemplate& t)
{
    auto folder = TemplateLibrary::getUserArtworkFolder();

    if (t.artwork.isNotEmpty())
    {
        auto f = juce::File::isAbsolutePath (t.artwork) ? juce::File (t.artwork) : folder.getChildFile (t.artwork);
        if (f.existsAsFile())
            return f;
    }
    for (auto ext : { ".png", ".jpg", ".jpeg" })
    {
        auto f = folder.getChildFile (t.id + ext);
        if (f.existsAsFile())
            return f;
    }
    return {};
}

juce::Image ArtworkCache::get (const VocalTemplate& t, int size)
{
    auto key = t.id + "@" + juce::String (size);
    if (auto it = cache.find (key); it != cache.end())
        return it->second;

    juce::Image img;
    if (auto f = findUserArtwork (t); f.existsAsFile())
    {
        auto src = juce::ImageFileFormat::loadFrom (f);
        if (src.isValid())
        {
            // centre-crop to a square, then scale
            auto side = juce::jmin (src.getWidth(), src.getHeight());
            auto crop = src.getClippedImage ({ (src.getWidth() - side) / 2, (src.getHeight() - side) / 2, side, side });
            img = crop.rescaled (size, size, juce::Graphics::highResamplingQuality);
        }
    }
    if (! img.isValid())
        img = generateCover (t, size);

    cache[key] = img;
    return img;
}

juce::Image ArtworkCache::generateCover (const VocalTemplate& t, int size)
{
    juce::Image img (juce::Image::ARGB, size, size, true);
    juce::Graphics g (img);
    const auto s = (float) size;

    auto accent = t.accentColour.isNotEmpty() ? juce::Colour::fromString ("ff" + t.accentColour.trimCharactersAtStart ("#"))
                                              : Colours::gold;

    // background: accent glow fading into black
    juce::ColourGradient grad (accent.withMultipliedBrightness (0.9f), s * 0.25f, s * 0.2f,
                               Colours::background, s, s, true);
    g.setGradientFill (grad);
    g.fillRoundedRectangle (0, 0, s, s, s * 0.08f);

    // gold frame
    g.setColour (Colours::gold.withAlpha (0.85f));
    g.drawRoundedRectangle (s * 0.04f, s * 0.04f, s * 0.92f, s * 0.92f, s * 0.06f, juce::jmax (1.0f, s * 0.012f));

    // initials
    auto source = t.inspiredBy.isNotEmpty() ? t.inspiredBy : t.displayName;
    juce::String initials;
    for (auto& w : juce::StringArray::fromTokens (source, " -", ""))
        if (w.isNotEmpty() && initials.length() < 2 && juce::CharacterFunctions::isLetterOrDigit (w[0]))
            initials << w.substring (0, 1).toUpperCase();

    g.setColour (Colours::text);
    g.setFont (juce::Font (juce::FontOptions (s * 0.38f, juce::Font::bold)));
    g.drawText (initials, juce::Rectangle<float> (0, s * 0.12f, s, s * 0.55f), juce::Justification::centred);

    // label strip
    g.setColour (Colours::gold);
    g.setFont (juce::Font (juce::FontOptions (juce::jmax (7.0f, s * 0.085f), juce::Font::bold)));
    g.drawFittedText (source.toUpperCase(), juce::Rectangle<int> ((int) (s * 0.08f), (int) (s * 0.68f), (int) (s * 0.84f), (int) (s * 0.14f)),
                      juce::Justification::centred, 1, 0.6f);

    g.setColour (Colours::textDim);
    g.setFont (juce::Font (juce::FontOptions (juce::jmax (6.0f, s * 0.06f))));
    g.drawText ("VOCAL ARCHITECT", juce::Rectangle<float> (0, s * 0.82f, s, s * 0.1f), juce::Justification::centred);
    return img;
}

} // namespace dg
