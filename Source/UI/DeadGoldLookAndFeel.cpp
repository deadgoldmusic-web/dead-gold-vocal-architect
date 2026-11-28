#include "DeadGoldLookAndFeel.h"
#include "../Model/TemplateLibrary.h"

namespace dg
{
DeadGoldLookAndFeel::DeadGoldLookAndFeel()
{
    setColourScheme ({ Colours::background, Colours::card, Colours::card, Colours::outline,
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
    setColour (juce::PopupMenu::backgroundColourId, juce::Colour (0xff0e0e10));
    setColour (juce::PopupMenu::highlightedBackgroundColourId, Colours::goldDim);
    setColour (juce::PopupMenu::textColourId, Colours::text);
    setColour (juce::PopupMenu::highlightedTextColourId, Colours::text);
    setColour (juce::TextEditor::backgroundColourId, Colours::card);
    setColour (juce::TextEditor::textColourId, Colours::text);
    setColour (juce::TextEditor::outlineColourId, Colours::outline);
    setColour (juce::TextEditor::focusedOutlineColourId, Colours::gold);
    setColour (juce::TextEditor::highlightColourId, Colours::goldDim);
    setColour (juce::CaretComponent::caretColourId, Colours::gold);
    setColour (juce::Label::textColourId, Colours::text);
    setColour (juce::Slider::thumbColourId, Colours::gold);
    setColour (juce::Slider::trackColourId, Colours::goldDim);
    setColour (juce::Slider::textBoxTextColourId, Colours::text);
    setColour (juce::Slider::textBoxOutlineColourId, Colours::outline);
    setColour (juce::Slider::textBoxBackgroundColourId, Colours::card);
    setColour (juce::ToggleButton::tickColourId, Colours::gold);
    setColour (juce::ToggleButton::tickDisabledColourId, Colours::textDim);
    setColour (juce::ToggleButton::textColourId, Colours::text);
    setColour (juce::ScrollBar::thumbColourId, Colours::goldDim);
    setColour (juce::ListBox::backgroundColourId, juce::Colours::transparentBlack);
    setColour (juce::ListBox::outlineColourId, juce::Colours::transparentBlack);
    setColour (juce::TooltipWindow::backgroundColourId, Colours::card);
    setColour (juce::TooltipWindow::textColourId, Colours::text);
    setColour (juce::TooltipWindow::outlineColourId, Colours::goldDim);
}

void DeadGoldLookAndFeel::drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour&, bool highlighted, bool down)
{
    auto r = b.getLocalBounds().toFloat().reduced (0.5f);
    auto on = b.getToggleState();
    auto fill = on ? Colours::gold : (down ? Colours::goldDim : highlighted ? Colours::cardHover : Colours::card);
    if (! b.isEnabled())
        fill = fill.withAlpha (0.5f);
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

int DeadGoldLookAndFeel::getSliderThumbRadius (juce::Slider& s)
{
    return s.getSliderStyle() == juce::Slider::LinearVertical ? 18 : LookAndFeel_V4::getSliderThumbRadius (s);
}

/** Mixing-console fader: black slot with a gold glow, and a ribbed metal cap with an index line. */
static void drawConsoleFader (juce::Graphics& g, int x, int y, int w, int h, float sliderPos, juce::Slider& slider)
{
    const float cx = (float) x + (float) w * 0.5f;
    const float top = (float) y + 18.0f, bottom = (float) (y + h) - 18.0f;
    const float pos = juce::jlimit (top, bottom, sliderPos);

    // slot cut into the metal
    auto slot = juce::Rectangle<float> (cx - 3.5f, top - 6.0f, 7.0f, bottom - top + 12.0f);
    g.setColour (juce::Colour (0xff030303));
    g.fillRoundedRectangle (slot, 3.5f);
    g.setColour (juce::Colours::white.withAlpha (0.12f));
    g.drawLine (slot.getRight() + 0.5f, slot.getY() + 3.0f, slot.getRight() + 0.5f, slot.getBottom() - 3.0f, 1.0f);
    g.setColour (juce::Colours::black.withAlpha (0.8f));
    g.drawLine (slot.getX() - 0.5f, slot.getY() + 3.0f, slot.getX() - 0.5f, slot.getBottom() - 3.0f, 1.0f);

    // gold level glow in the slot (from 0 for bipolar ranges)
    const bool bipolar = (bool) slider.getProperties().getWithDefault ("bipolar", false);
    float from = bottom;
    if (bipolar)
        from = bottom - (bottom - top) * (float) slider.valueToProportionOfLength (0.0);
    auto glow = juce::Rectangle<float> (cx - 1.5f, juce::jmin (from, pos), 3.0f, std::abs (from - pos));
    g.setColour (Colours::gold.withAlpha (0.85f));
    g.fillRoundedRectangle (glow, 1.5f);
    g.setColour (Colours::goldBright.withAlpha (0.18f));
    g.fillRoundedRectangle (glow.expanded (2.0f, 0.0f), 2.5f);

    // fader cap
    const bool hot = slider.isMouseOverOrDragging();
    const float capW = juce::jmin ((float) w - 2.0f, 34.0f), capH = 34.0f;
    auto cap = juce::Rectangle<float> (cx - capW * 0.5f, pos - capH * 0.5f, capW, capH);
    g.setColour (juce::Colours::black.withAlpha (0.55f));
    g.fillRoundedRectangle (cap.translated (1.5f, 3.0f), 3.0f);

    juce::ColourGradient body (juce::Colour (hot ? 0xff5c5f65 : 0xff4b4e54), cap.getX(), cap.getY(),
                               juce::Colour (0xff141518), cap.getX(), cap.getBottom(), false);
    body.addColour (0.48, juce::Colour (0xff2a2c30));
    body.addColour (0.52, juce::Colour (0xff3c3f44));
    g.setGradientFill (body);
    g.fillRoundedRectangle (cap, 3.0f);

    g.setColour (juce::Colours::black.withAlpha (0.45f));                 // grip ridges
    for (int k = 1; k <= 3; ++k)
    {
        const float dy = (float) k * 3.2f;
        g.drawLine (cap.getX() + 3.0f, cap.getY() + 2.0f + dy, cap.getRight() - 3.0f, cap.getY() + 2.0f + dy, 1.0f);
        g.drawLine (cap.getX() + 3.0f, cap.getBottom() - 2.0f - dy, cap.getRight() - 3.0f, cap.getBottom() - 2.0f - dy, 1.0f);
    }
    g.setColour (juce::Colours::white.withAlpha (0.25f));
    g.drawLine (cap.getX() + 2.0f, cap.getY() + 0.8f, cap.getRight() - 2.0f, cap.getY() + 0.8f, 1.0f);
    g.setColour (juce::Colours::black);
    g.drawRoundedRectangle (cap, 3.0f, 0.9f);

    g.setColour (hot ? Colours::goldBright : Colours::gold);                // index line
    g.fillRect (cap.getX() + 2.0f, pos - 1.0f, capW - 4.0f, 2.0f);
}

void DeadGoldLookAndFeel::drawLinearSlider (juce::Graphics& g, int x, int y, int w, int h, float sliderPos, float minPos, float maxPos,
                                            juce::Slider::SliderStyle style, juce::Slider& slider)
{
    if (style == juce::Slider::LinearVertical)
    {
        drawConsoleFader (g, x, y, w, h, sliderPos, slider);
        return;
    }
    if (style != juce::Slider::LinearHorizontal)
    {
        LookAndFeel_V4::drawLinearSlider (g, x, y, w, h, sliderPos, minPos, maxPos, style, slider);
        return;
    }

    const float cy = (float) y + (float) h * 0.5f;
    const float x0 = (float) x + 7.0f, x1 = (float) (x + w) - 7.0f;
    const float pos = juce::jlimit (x0, x1, sliderPos);

    // recessed track
    auto track = juce::Rectangle<float> (x0, cy - 3.0f, x1 - x0, 6.0f);
    g.setColour (juce::Colour (0xff050506));
    g.fillRoundedRectangle (track, 3.0f);
    g.setColour (juce::Colours::white.withAlpha (0.06f));
    g.drawLine (x0 + 2.0f, cy + 3.5f, x1 - 2.0f, cy + 3.5f, 1.0f);

    // tick marks
    g.setColour (Colours::outline);
    for (int i = 0; i <= 10; ++i)
    {
        const float tx = x0 + (x1 - x0) * (float) i / 10.0f;
        const float len = (i % 5 == 0) ? 4.0f : 2.0f;
        g.drawLine (tx, cy + 5.0f, tx, cy + 5.0f + len, 1.0f);
    }

    // gold fill: from centre for bipolar ranges (gain, pan), from left otherwise
    const bool bipolar = (bool) slider.getProperties().getWithDefault ("bipolar", false);
    float from = x0;
    if (bipolar)
    {
        const auto zero = (float) slider.valueToProportionOfLength (0.0);
        from = x0 + (x1 - x0) * zero;
        g.setColour (Colours::goldDim);
        g.drawLine (from, cy - 6.0f, from, cy + 6.0f, 1.0f);
    }
    auto fill = juce::Rectangle<float> (juce::jmin (from, pos), cy - 2.0f, std::abs (pos - from), 4.0f);
    juce::ColourGradient gold (Colours::goldBright, 0.0f, cy - 2.0f, Colours::goldDim, 0.0f, cy + 2.0f, false);
    g.setGradientFill (gold);
    g.fillRoundedRectangle (fill, 2.0f);

    // brass fader cap
    const bool hot = slider.isMouseOverOrDragging();
    auto cap = juce::Rectangle<float> (pos - 6.0f, cy - 10.0f, 12.0f, 20.0f);
    g.setColour (juce::Colours::black.withAlpha (0.5f));
    g.fillRoundedRectangle (cap.translated (0.0f, 1.5f), 2.5f);
    juce::ColourGradient brass (hot ? juce::Colour (0xfff3dc8f) : juce::Colour (0xffe0c26a), cap.getX(), cap.getY(),
                                juce::Colour (0xff6e5418), cap.getX(), cap.getBottom(), false);
    g.setGradientFill (brass);
    g.fillRoundedRectangle (cap, 2.5f);
    g.setColour (juce::Colour (0xff2a1f08));
    g.drawRoundedRectangle (cap, 2.5f, 0.8f);
    g.drawLine (pos, cap.getY() + 4.0f, pos, cap.getBottom() - 4.0f, 1.2f);
}

void DeadGoldLookAndFeel::drawPopupMenuBackground (juce::Graphics& g, int w, int h)
{
    g.fillAll (juce::Colour (0xff0e0e10));
    g.setColour (Colours::goldDim);
    g.drawRect (0, 0, w, h, 1);
}

//==============================================================================
namespace Booth
{
juce::Image renderPlywood (int w, int h, bool grainVertical, int seed)
{
    juce::Image img (juce::Image::RGB, juce::jmax (1, w), juce::jmax (1, h), false);
    juce::Image::BitmapData bd (img, juce::Image::BitmapData::writeOnly);
    juce::Random rnd (seed);
    const float p1 = rnd.nextFloat() * 6.28f, p2 = rnd.nextFloat() * 6.28f, p3 = rnd.nextFloat() * 6.28f;

    for (int y = 0; y < h; ++y)
        for (int x = 0; x < w; ++x)
        {
            const float a = (float) (grainVertical ? x : y);   // across the grain
            const float b = (float) (grainVertical ? y : x);   // along the grain
            const float wob = 2.2f * std::sin (b * 0.009f + p1) + 0.9f * std::sin (b * 0.031f + p2);
            const float streak = std::sin ((a + wob) * 0.9f + p3) * 0.5f + std::sin ((a + wob) * 0.23f) * 0.5f;
            const float fine = std::sin ((a + wob * 0.4f) * 3.1f);
            float t = 0.55f + 0.18f * streak + 0.05f * fine;
            // birch / maple: pale honey with soft streaks
            auto c = juce::Colour (0xffc79a5e).interpolatedWith (juce::Colour (0xffe6c99a), juce::jlimit (0.0f, 1.0f, t));
            if (((x * 73856093) ^ (y * 19349663)) % 151 == 0)
                c = c.darker (0.12f);
            bd.setPixelColour (x, y, c);
        }
    return img;
}

void drawPlyEdge (juce::Graphics& g, juce::Rectangle<float> r, bool layersVertical)
{
    g.setColour (juce::Colour (0xffe2c591));
    g.fillRect (r);
    const float span = layersVertical ? r.getWidth() : r.getHeight();
    const int layers = juce::jmax (3, (int) (span / 2.6f));
    for (int i = 0; i < layers; ++i)
    {
        const float t0 = (float) i / (float) layers, t1 = (float) (i + 1) / (float) layers;
        auto c = (i % 2 == 0) ? juce::Colour (0xffe6cc9a) : juce::Colour (0xffd2ad74);
        if (i % 5 == 2) c = juce::Colour (0xffc49d64);
        g.setColour (c);
        if (layersVertical)
            g.fillRect (r.getX() + span * t0, r.getY(), span * (t1 - t0) * 0.92f, r.getHeight());
        else
            g.fillRect (r.getX(), r.getY() + span * t0, r.getWidth(), span * (t1 - t0) * 0.92f);
    }
    // rounded-over edge: light on the near corner, shade on the far one
    juce::ColourGradient shade (juce::Colours::white.withAlpha (0.18f), r.getX(), r.getY(),
                                juce::Colours::black.withAlpha (0.18f), layersVertical ? r.getRight() : r.getX(),
                                layersVertical ? r.getY() : r.getBottom(), false);
    g.setGradientFill (shade);
    g.fillRect (r);
}

juce::Image renderFoam (juce::Point<int> size, float scale)
{
    const int w = juce::jmax (1, (int) (size.x * scale)), h = juce::jmax (1, (int) (size.y * scale));
    juce::Image img (juce::Image::RGB, w, h, false);
    juce::Graphics g (img);
    g.addTransform (juce::AffineTransform::scale (scale));

    const float cell = 40.0f;   // one foam wedge block
    const juce::Colour hi (0xff2a2a2e), mid (0xff17171a), lo (0xff060607);

    for (int j = 0; j * cell < (float) size.y + cell; ++j)
    {
        for (int i = 0; i * cell < (float) size.x + cell; ++i)
        {
            const float x = (float) i * cell, y = (float) j * cell;
            const bool vertical = ((i + j) % 2) == 0;

            // two wedges per block, lit from the top-left
            for (int k = 0; k < 2; ++k)
            {
                juce::Rectangle<float> r = vertical
                    ? juce::Rectangle<float> (x + (float) k * cell * 0.5f, y, cell * 0.5f, cell)
                    : juce::Rectangle<float> (x, y + (float) k * cell * 0.5f, cell, cell * 0.5f);

                juce::ColourGradient grad = vertical
                    ? juce::ColourGradient (hi, r.getX(), r.getY(), lo, r.getRight(), r.getY(), false)
                    : juce::ColourGradient (hi, r.getX(), r.getY(), lo, r.getX(), r.getBottom(), false);
                grad.addColour (0.45, mid);
                g.setGradientFill (grad);
                g.fillRect (r);
            }
            g.setColour (juce::Colours::black.withAlpha (0.55f));
            g.drawRect (juce::Rectangle<float> (x, y, cell, cell), 1.0f);
        }
    }

    // soft spotlight from above, darker edges (booth vignette)
    juce::ColourGradient spot (juce::Colours::white.withAlpha (0.06f), (float) size.x * 0.5f, 0.0f,
                               juce::Colours::black.withAlpha (0.55f), (float) size.x * 0.5f, (float) size.y * 1.1f, true);
    g.setGradientFill (spot);
    g.fillRect (0.0f, 0.0f, (float) size.x, (float) size.y);
    return img;
}

void drawMic (juce::Graphics& g, juce::Rectangle<float> area, juce::Colour body, juce::Colour accent)
{
    // proportions for a large-diaphragm condenser in a ring shock mount
    auto a = area.withSizeKeepingCentre (juce::jmin (area.getWidth(), area.getHeight() * 0.55f), area.getHeight());
    const float w = a.getWidth(), h = a.getHeight();

    auto capsule = juce::Rectangle<float> (a.getX() + w * 0.22f, a.getY(), w * 0.56f, h * 0.62f);
    auto ring    = capsule.expanded (w * 0.12f, -h * 0.08f).withTrimmedTop (h * 0.12f);
    auto stem    = juce::Rectangle<float> (a.getCentreX() - w * 0.05f, capsule.getBottom(), w * 0.10f, h * 0.22f);
    auto base    = juce::Rectangle<float> (a.getCentreX() - w * 0.30f, stem.getBottom(), w * 0.60f, h * 0.06f);

    g.setColour (accent.withAlpha (0.9f));
    g.drawRoundedRectangle (ring, ring.getWidth() * 0.45f, juce::jmax (1.0f, w * 0.035f));

    juce::ColourGradient grad (body.brighter (0.35f), capsule.getX(), capsule.getY(), body.darker (0.6f), capsule.getRight(), capsule.getY(), false);
    g.setGradientFill (grad);
    g.fillRoundedRectangle (capsule, capsule.getWidth() * 0.5f);

    // grille lines on the head
    g.setColour (juce::Colours::black.withAlpha (0.45f));
    auto grille = capsule.reduced (capsule.getWidth() * 0.16f, capsule.getHeight() * 0.08f).withHeight (capsule.getHeight() * 0.48f);
    for (int i = 1; i < 7; ++i)
    {
        auto y = grille.getY() + grille.getHeight() * (float) i / 7.0f;
        g.drawHorizontalLine ((int) y, grille.getX(), grille.getRight());
    }
    g.setColour (accent);
    g.fillRect (capsule.getX() + capsule.getWidth() * 0.1f, capsule.getY() + capsule.getHeight() * 0.58f,
                capsule.getWidth() * 0.8f, juce::jmax (1.0f, h * 0.012f));

    g.setColour (body.darker (0.3f));
    g.fillRect (stem);
    g.fillRoundedRectangle (base, base.getHeight() * 0.5f);
}

void drawPopFilter (juce::Graphics& g, juce::Rectangle<float> a, juce::Colour ring)
{
    auto disc = a.withSizeKeepingCentre (juce::jmin (a.getWidth(), a.getHeight()), juce::jmin (a.getWidth(), a.getHeight()));
    // mesh
    g.setColour (juce::Colours::black.withAlpha (0.55f));
    g.fillEllipse (disc);
    juce::Path clip;
    clip.addEllipse (disc);
    {
        juce::Graphics::ScopedSaveState s (g);
        g.reduceClipRegion (clip);
        g.setColour (juce::Colours::white.withAlpha (0.10f));
        for (float x = disc.getX(); x < disc.getRight(); x += 3.0f)
            g.drawVerticalLine ((int) x, disc.getY(), disc.getBottom());
        for (float y = disc.getY(); y < disc.getBottom(); y += 3.0f)
            g.drawHorizontalLine ((int) y, disc.getX(), disc.getRight());
    }
    g.setColour (ring);
    g.drawEllipse (disc, juce::jmax (1.5f, disc.getWidth() * 0.05f));
    // gooseneck
    juce::Path neck;
    neck.startNewSubPath (disc.getCentreX(), disc.getBottom());
    neck.cubicTo (disc.getCentreX(), disc.getBottom() + disc.getHeight() * 0.4f,
                  disc.getRight() + disc.getWidth() * 0.3f, disc.getBottom() + disc.getHeight() * 0.2f,
                  disc.getRight() + disc.getWidth() * 0.45f, disc.getBottom() + disc.getHeight() * 0.7f);
    g.setColour (juce::Colour (0xff3a3a3e));
    g.strokePath (neck, juce::PathStrokeType (juce::jmax (1.5f, disc.getWidth() * 0.06f)));
}

void drawMicScene (juce::Graphics& g, juce::Rectangle<float> a)
{
    // spotlight cone from the ceiling
    juce::ColourGradient cone (Colours::goldBright.withAlpha (0.22f), a.getCentreX(), a.getY(),
                               juce::Colours::transparentBlack, a.getCentreX(), a.getBottom(), false);
    juce::Path beam;
    beam.startNewSubPath (a.getCentreX() - a.getWidth() * 0.12f, a.getY());
    beam.lineTo (a.getCentreX() + a.getWidth() * 0.12f, a.getY());
    beam.lineTo (a.getRight(), a.getBottom());
    beam.lineTo (a.getX(), a.getBottom());
    beam.closeSubPath();
    g.setGradientFill (cone);
    g.fillPath (beam);

    // floor glow
    g.setColour (Colours::gold.withAlpha (0.10f));
    g.fillEllipse (a.getX() + a.getWidth() * 0.1f, a.getBottom() - a.getHeight() * 0.10f, a.getWidth() * 0.8f, a.getHeight() * 0.08f);

    auto micArea = a.reduced (a.getWidth() * 0.08f, a.getHeight() * 0.06f).withTrimmedLeft (a.getWidth() * 0.22f);
    drawMic (g, micArea, juce::Colour (0xffb8b8b8), Colours::gold);

    auto pop = juce::Rectangle<float> (a.getX() + a.getWidth() * 0.02f, a.getY() + a.getHeight() * 0.10f,
                                       a.getWidth() * 0.42f, a.getWidth() * 0.42f);
    drawPopFilter (g, pop, juce::Colour (0xff4a4a50));
}

void drawBoothFrame (juce::Graphics& g, juce::Rectangle<float> b)
{
    // warm ceiling light strip
    juce::ColourGradient warm (Colours::goldBright.withAlpha (0.18f), b.getCentreX(), b.getY(),
                               juce::Colours::transparentBlack, b.getCentreX(), b.getY() + b.getHeight() * 0.35f, true);
    g.setGradientFill (warm);
    g.fillRect (b.withHeight (b.getHeight() * 0.35f));

    // dark wood trim around the booth walls
    const float t = 7.0f;
    juce::ColourGradient wood (juce::Colour (0xff3b2716), b.getX(), b.getY(), juce::Colour (0xff1a110a), b.getRight(), b.getBottom(), false);
    wood.addColour (0.5, juce::Colour (0xff2c1d10));
    g.setGradientFill (wood);
    juce::Path frame;
    frame.addRectangle (b);
    frame.addRectangle (b.reduced (t));
    frame.setUsingNonZeroWinding (false);
    g.fillPath (frame);
    g.setColour (juce::Colours::black.withAlpha (0.6f));
    g.drawRect (b.reduced (t), 1.0f);
    g.setColour (Colours::goldDim.withAlpha (0.35f));
    g.drawRect (b.reduced (1.0f), 1.0f);
}

void drawOnAirLight (juce::Graphics& g, juce::Rectangle<float> r, bool lit, const juce::String& label)
{
    if (lit)
    {
        g.setColour (Colours::onAir.withAlpha (0.25f));
        g.fillRoundedRectangle (r.expanded (4.0f), 8.0f);
    }
    g.setColour (lit ? Colours::onAir : juce::Colour (0xff3a1513));
    g.fillRoundedRectangle (r, 5.0f);
    g.setColour (juce::Colours::black.withAlpha (0.6f));
    g.drawRoundedRectangle (r, 5.0f, 1.5f);
    g.setColour (lit ? juce::Colours::white : juce::Colour (0xff7a4a46));
    g.setFont (juce::Font (juce::FontOptions (r.getHeight() * 0.48f, juce::Font::bold)));
    g.drawText (label, r, juce::Justification::centred);
}

void drawGlassPanel (juce::Graphics& g, juce::Rectangle<float> r, const juce::String& title)
{
    g.setColour (juce::Colours::black.withAlpha (0.35f));
    g.fillRoundedRectangle (r.translated (0.0f, 3.0f), 10.0f);   // drop shadow
    g.setColour (Colours::panel);
    g.fillRoundedRectangle (r, 10.0f);
    g.setColour (Colours::goldDim.withAlpha (0.8f));
    g.drawRoundedRectangle (r, 10.0f, 1.0f);

    if (title.isNotEmpty())
    {
        auto t = r.removeFromTop (28.0f).reduced (12.0f, 0.0f);
        g.setColour (Colours::gold);
        g.setFont (juce::Font (juce::FontOptions (12.0f, juce::Font::bold)));
        g.drawText (title.toUpperCase(), t, juce::Justification::centredLeft);
    }
}
} // namespace Booth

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

juce::Image ArtworkCache::toBlackAndWhite (const juce::Image& src)
{
    auto img = src.convertedToFormat (juce::Image::ARGB);
    juce::Image::BitmapData bd (img, juce::Image::BitmapData::readWrite);
    for (int y = 0; y < bd.height; ++y)
        for (int x = 0; x < bd.width; ++x)
        {
            auto c = bd.getPixelColour (x, y);
            auto l = (juce::uint8) juce::jlimit (0, 255, (int) (0.299f * c.getRed() + 0.587f * c.getGreen() + 0.114f * c.getBlue()));
            bd.setPixelColour (x, y, juce::Colour (l, l, l, c.getAlpha()));
        }
    return img;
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
            auto side = juce::jmin (src.getWidth(), src.getHeight());
            auto crop = src.getClippedImage ({ (src.getWidth() - side) / 2, (src.getHeight() - side) / 2, side, side });
            img = toBlackAndWhite (crop.rescaled (size, size, juce::Graphics::highResamplingQuality));
        }
    }
    if (! img.isValid())
        img = generateCover (t, size);

    cache[key] = img;
    return img;
}

juce::Image ArtworkCache::generateCover (const VocalTemplate& t, int size)
{
    // Black & white catalogue cover: the name is the artwork.
    juce::Image img (juce::Image::ARGB, size, size, true);
    juce::Graphics g (img);
    const auto s = (float) size;
    const auto bounds = juce::Rectangle<float> (0, 0, s, s);

    juce::ColourGradient bg (juce::Colour (0xff1c1c1c), 0.0f, 0.0f, juce::Colour (0xff050505), s, s, false);
    g.setGradientFill (bg);
    g.fillRoundedRectangle (bounds, s * 0.06f);

    // subtle diagonal grain lines for texture
    g.setColour (juce::Colours::white.withAlpha (0.035f));
    for (float d = -s; d < s; d += s * 0.045f)
        g.drawLine (d, s, d + s, 0.0f, 1.0f);

    // white frame
    g.setColour (juce::Colours::white.withAlpha (0.85f));
    g.drawRoundedRectangle (bounds.reduced (s * 0.045f), s * 0.04f, juce::jmax (1.0f, s * 0.008f));

    const auto name = (t.inspiredBy.isNotEmpty() ? t.inspiredBy : t.displayName).toUpperCase();

    // name, as large as fits on up to 3 lines
    auto nameArea = juce::Rectangle<float> (s * 0.1f, s * 0.18f, s * 0.8f, s * 0.5f);
    g.setColour (juce::Colours::white);
    g.setFont (juce::Font (juce::FontOptions (s * 0.2f, juce::Font::bold)));
    g.drawFittedText (name, nameArea.toNearestInt(), juce::Justification::centred, 3, 0.55f);

    // rule + small caption
    g.setColour (juce::Colours::white.withAlpha (0.5f));
    g.fillRect (s * 0.3f, s * 0.72f, s * 0.4f, juce::jmax (1.0f, s * 0.006f));
    g.setColour (juce::Colours::white.withAlpha (0.65f));
    g.setFont (juce::Font (juce::FontOptions (juce::jmax (6.0f, s * 0.055f))));
    g.drawFittedText ("VOCAL PRESET", juce::Rectangle<float> (0, s * 0.75f, s, s * 0.08f).toNearestInt(),
                      juce::Justification::centred, 1, 0.7f);
    g.setColour (juce::Colours::white.withAlpha (0.4f));
    g.setFont (juce::Font (juce::FontOptions (juce::jmax (5.0f, s * 0.045f))));
    g.drawFittedText ("DEAD GOLD", juce::Rectangle<float> (0, s * 0.84f, s, s * 0.07f).toNearestInt(),
                      juce::Justification::centred, 1, 0.7f);
    return img;
}

} // namespace dg
