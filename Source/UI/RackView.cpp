#include "RackView.h"

namespace dg
{
void RackView::setRecipe (const ResolvedRecipe& r)
{
    recipe = r;
    layoutUnits (getWidth());
    repaint();
}

void RackView::layoutUnits (int width)
{
    if (width <= 0)
        return;
    units.clear();
    headers.clear();

    int y = 0;
    headers.push_back ({ "INSERT RACK  -  " + recipe.roleName.toUpperCase() + " CHAIN", { 0, y, width, headerH } });
    y += headerH;
    int n = 1;
    for (auto& st : recipe.chain)
    {
        Unit u;
        u.ref.templateIndex = st.templateIndex;
        u.step = st;
        u.number = n++;
        u.bounds = { 0, y, width, unitH };
        units.push_back (u);
        y += unitH + gap;
    }

    for (auto& bus : recipe.sends)
    {
        y += 8;
        headers.push_back ({ bus.type.toUpperCase() + " SEND  -  " + bus.busName + "   (send " + bus.sendLevel + ")", { 0, y, width, headerH } });
        y += headerH;
        for (size_t i = 0; i < bus.chain.size(); ++i)
        {
            Unit u;
            u.ref.isSend = true;
            u.ref.busKey = bus.key;
            u.ref.chainIndex = (int) i;
            u.step = bus.chain[i];
            u.step.slotLabel = u.step.slot == "utility" ? juce::String ("Return EQ")
                                                        : bus.type.substring (0, 1).toUpperCase() + bus.type.substring (1);
            u.number = (int) i + 1;
            u.bounds = { 0, y, width, unitH };
            units.push_back (u);
            y += unitH + gap;
        }
    }
    setSize (width, juce::jmax (1, y));
}

void RackView::paint (juce::Graphics& g)
{
    // rack rails behind the units
    g.setColour (juce::Colour (0xff0a0a0b));
    g.fillRect (getLocalBounds());
    for (auto x : { 0, getWidth() - 14 })
    {
        juce::ColourGradient rail (juce::Colour (0xff3a3a3e), (float) x, 0, juce::Colour (0xff1a1a1c), (float) x + 14.0f, 0, false);
        g.setGradientFill (rail);
        g.fillRect (x, 0, 14, getHeight());
        g.setColour (juce::Colours::black.withAlpha (0.7f));
        for (int y = 6; y < getHeight(); y += 18)
            g.fillRoundedRectangle ((float) x + 4.0f, (float) y, 6.0f, 9.0f, 2.0f);
    }

    for (auto& h : headers)
    {
        g.setColour (Colours::gold);
        g.setFont (juce::Font (juce::FontOptions (11.5f, juce::Font::bold)));
        g.drawText (h.text, h.bounds.withTrimmedLeft (22).withTrimmedRight (22), juce::Justification::centredLeft, true);
    }

    for (size_t i = 0; i < units.size(); ++i)
        paintUnit (g, units[i], (int) i == hover);
}

void RackView::paintUnit (juce::Graphics& g, const Unit& u, bool hovered) const
{
    auto r = u.bounds.toFloat();
    const bool on = u.step.enabled;

    // faceplate: brushed dark metal
    juce::ColourGradient face (juce::Colour (0xff2b2b2f), r.getX(), r.getY(), juce::Colour (0xff151517), r.getX(), r.getBottom(), false);
    face.addColour (0.08, juce::Colour (0xff35353a));
    g.setGradientFill (face);
    g.fillRoundedRectangle (r, 3.0f);
    g.setColour (juce::Colours::white.withAlpha (0.025f));
    for (float y = r.getY() + 3.0f; y < r.getBottom(); y += 3.0f)
        g.drawHorizontalLine ((int) y, r.getX(), r.getRight());
    g.setColour (hovered ? Colours::goldBright : juce::Colours::black.withAlpha (0.8f));
    g.drawRoundedRectangle (r.reduced (0.5f), 3.0f, hovered ? 1.5f : 1.0f);

    // rack ears with screws
    for (auto ear : { r.withWidth (22.0f), r.withLeft (r.getRight() - 22.0f) })
    {
        g.setColour (juce::Colour (0xff202023));
        g.fillRect (ear.reduced (0.0f, 1.0f));
        for (auto sy : { ear.getY() + 13.0f, ear.getBottom() - 13.0f })
        {
            auto screw = juce::Rectangle<float> (ear.getCentreX() - 4.5f, sy - 4.5f, 9.0f, 9.0f);
            juce::ColourGradient sg (juce::Colour (0xff8a8a90), screw.getX(), screw.getY(), juce::Colour (0xff3a3a40), screw.getRight(), screw.getBottom(), false);
            g.setGradientFill (sg);
            g.fillEllipse (screw);
            g.setColour (juce::Colours::black.withAlpha (0.7f));
            g.drawLine (screw.getX() + 2.0f, screw.getCentreY(), screw.getRight() - 2.0f, screw.getCentreY(), 1.2f);
        }
    }

    auto inner = u.bounds.reduced (30, 8);

    // power LED + number
    auto ledArea = inner.removeFromLeft (26);
    auto led = juce::Rectangle<float> ((float) ledArea.getCentreX() - 5.0f, (float) ledArea.getY() + 6.0f, 10.0f, 10.0f);
    auto ledCol = on ? juce::Colour (0xff3fe07a) : juce::Colour (0xff5a1f1a);
    if (on)
    {
        g.setColour (ledCol.withAlpha (0.35f));
        g.fillEllipse (led.expanded (4.0f));
    }
    g.setColour (ledCol);
    g.fillEllipse (led);
    g.setColour (Colours::textDim);
    g.setFont (juce::Font (juce::FontOptions (11.0f, juce::Font::bold)));
    g.drawText (juce::String (u.number), ledArea.withTrimmedTop (22), juce::Justification::centredTop);

    // Host Mode lamp
    if (isHosted && isHosted (u.step))
    {
        auto lamp = juce::Rectangle<float> ((float) ledArea.getCentreX() - 5.0f, (float) inner.getBottom() - 12.0f, 10.0f, 6.0f);
        g.setColour (Colours::goldBright);
        g.fillRoundedRectangle (lamp, 2.0f);
    }

    // name plate
    auto plate = inner.removeFromLeft (juce::jmin (230, inner.getWidth() / 2));
    g.setColour ((on ? Colours::gold : Colours::goldDim).withAlpha (on ? 1.0f : 0.7f));
    g.setFont (juce::Font (juce::FontOptions (10.5f, juce::Font::bold)));
    g.drawText ((u.step.vendor + "  /  " + u.step.slotLabel).toUpperCase(), plate.removeFromTop (16), juce::Justification::centredLeft, true);
    g.setColour (on ? Colours::text : Colours::textDim);
    g.setFont (juce::Font (juce::FontOptions (17.0f, juce::Font::bold)));
    g.drawText (u.step.fullPluginName(), plate.removeFromTop (24), juce::Justification::centredLeft, true);
    g.setColour (Colours::textDim);
    g.setFont (juce::Font (juce::FontOptions (11.0f, juce::Font::italic)));
    g.drawText (u.step.replaces.isNotEmpty() ? "replaces " + u.step.replaces : (on ? u.step.purpose : juce::String ("BYPASSED")),
                plate, juce::Justification::centredLeft, true);

    // mini LCD readouts for the first settings
    inner.removeFromLeft (8);
    const int maxReadouts = juce::jlimit (0, 4, inner.getWidth() / 92);
    const int w = maxReadouts > 0 ? inner.getWidth() / maxReadouts : 0;
    for (int i = 0; i < maxReadouts && i < (int) u.step.settings.size(); ++i)
    {
        auto& [name, value] = u.step.settings[(size_t) i];
        auto cell = inner.removeFromLeft (w).reduced (3, 2);
        auto lcd = cell.withTrimmedTop (16).toFloat();
        g.setColour (juce::Colour (0xff0b0f0b));
        g.fillRoundedRectangle (lcd, 3.0f);
        g.setColour (juce::Colours::black);
        g.drawRoundedRectangle (lcd, 3.0f, 1.0f);
        const bool edited = u.step.adjusted.contains (name);
        g.setColour (edited ? Colours::goldBright : Colours::textDim);
        g.setFont (juce::Font (juce::FontOptions (9.5f, juce::Font::bold)));
        g.drawText (name.toUpperCase(), cell.removeFromTop (16), juce::Justification::centredLeft, true);
        g.setColour (on ? (edited ? Colours::goldBright : juce::Colour (0xffb8f0a0)) : Colours::textDim.withAlpha (0.6f));
        g.setFont (juce::Font (juce::FontOptions (juce::Font::getDefaultMonospacedFontName(), 11.5f, juce::Font::plain)));
        g.drawFittedText (value, lcd.toNearestInt().reduced (5, 1), juce::Justification::centredLeft, 2, 0.8f);
    }
}

void RackView::mouseMove (const juce::MouseEvent& e)
{
    int h = -1;
    for (size_t i = 0; i < units.size(); ++i)
        if (units[i].bounds.contains (e.getPosition()))
            h = (int) i;
    if (h != hover)
    {
        hover = h;
        setMouseCursor (h >= 0 ? juce::MouseCursor::PointingHandCursor : juce::MouseCursor::NormalCursor);
        repaint();
    }
}

void RackView::mouseUp (const juce::MouseEvent& e)
{
    for (auto& u : units)
        if (u.bounds.contains (e.getPosition()))
        {
            if (onUnitClicked)
                onUnitClicked (u.ref);
            return;
        }
}

} // namespace dg
