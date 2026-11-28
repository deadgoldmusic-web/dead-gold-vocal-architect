#include "RackView.h"

namespace dg
{
namespace
{
//==============================================================================
// Studio materials

void drawScrew (juce::Graphics& g, juce::Point<float> c, float r, bool washer)
{
    auto box = juce::Rectangle<float> (r * 2.0f, r * 2.0f).withCentre (c);
    if (washer)
    {
        g.setColour (juce::Colour (0xff1a1a1a));
        g.fillEllipse (box.expanded (r * 0.45f));
        g.setColour (juce::Colours::white.withAlpha (0.10f));
        g.drawEllipse (box.expanded (r * 0.45f), 0.8f);
    }
    g.setColour (juce::Colours::black.withAlpha (0.5f));
    g.fillEllipse (box.translated (0.5f, 0.8f));
    juce::ColourGradient grad (juce::Colour (0xff4a4a4e), box.getX(), box.getY(), juce::Colour (0xff09090a), box.getRight(), box.getBottom(), false);
    g.setGradientFill (grad);
    g.fillEllipse (box);
    // hex socket
    juce::Path hex;
    for (int k = 0; k < 6; ++k)
    {
        const float a = juce::MathConstants<float>::pi / 3.0f * (float) k;
        const auto pt = c + juce::Point<float> (std::cos (a), std::sin (a)) * r * 0.45f;
        if (k == 0) hex.startNewSubPath (pt); else hex.lineTo (pt);
    }
    hex.closeSubPath();
    g.setColour (juce::Colour (0xff000000));
    g.fillPath (hex);
    g.setColour (juce::Colours::white.withAlpha (0.25f));
    g.drawEllipse (box.reduced (0.5f), 0.6f);
}

enum class KnobStyle { cream, blackCap, silver, chicken };

void drawKnob (juce::Graphics& g, juce::Point<float> c, float r, float angle, KnobStyle style = KnobStyle::chicken,
               juce::Colour cap = juce::Colour (0xffd23b2b))
{
    auto box = juce::Rectangle<float> (r * 2.0f, r * 2.0f).withCentre (c);
    g.setColour (juce::Colours::black.withAlpha (0.5f));
    g.fillEllipse (box.translated (1.0f, 2.2f).expanded (1.0f));
    const auto tipAt = [&] (float rr) { return c + juce::Point<float> (std::sin (angle), -std::cos (angle)) * rr; };

    switch (style)
    {
        case KnobStyle::cream:   // big ivory knob with a black pointer line
        {
            juce::ColourGradient body (juce::Colour (0xfffbf4df), box.getX(), box.getY(), juce::Colour (0xffc9bd98), box.getRight(), box.getBottom(), false);
            g.setGradientFill (body);
            g.fillEllipse (box);
            g.setColour (juce::Colour (0xffa99c78));
            g.drawEllipse (box.reduced (r * 0.18f), 1.0f);
            g.setColour (juce::Colour (0xff1a1a1a));
            g.drawLine ({ tipAt (r * 0.25f), tipAt (r * 0.92f) }, 1.8f);
            break;
        }
        case KnobStyle::blackCap:   // knurled black knob with a coloured cap
        {
            juce::ColourGradient body (juce::Colour (0xff3a3a3e), box.getX(), box.getY(), juce::Colour (0xff060607), box.getRight(), box.getBottom(), false);
            g.setGradientFill (body);
            g.fillEllipse (box);
            g.setColour (juce::Colours::white.withAlpha (0.12f));
            for (int k = 0; k < 18; ++k)
            {
                const float a = juce::MathConstants<float>::twoPi * (float) k / 18.0f;
                g.drawLine ({ c + juce::Point<float> (std::sin (a), -std::cos (a)) * r * 0.78f,
                              c + juce::Point<float> (std::sin (a), -std::cos (a)) * r * 0.98f }, 0.8f);
            }
            auto capBox = box.reduced (r * 0.38f);
            juce::ColourGradient cg (cap.brighter (0.4f), capBox.getX(), capBox.getY(), cap.darker (0.4f), capBox.getRight(), capBox.getBottom(), false);
            g.setGradientFill (cg);
            g.fillEllipse (capBox);
            g.setColour (juce::Colours::white);
            g.drawLine ({ tipAt (r * 0.62f), tipAt (r * 0.98f) }, 1.6f);
            break;
        }
        case KnobStyle::silver:     // machined aluminium skirt, black centre
        {
            juce::ColourGradient skirt (juce::Colour (0xffeeeeee), box.getX(), box.getY(), juce::Colour (0xff7a7c80), box.getRight(), box.getBottom(), false);
            g.setGradientFill (skirt);
            g.fillEllipse (box);
            auto centre = box.reduced (r * 0.3f);
            juce::ColourGradient cg (juce::Colour (0xff2c2c30), centre.getX(), centre.getY(), juce::Colour (0xff050505), centre.getRight(), centre.getBottom(), false);
            g.setGradientFill (cg);
            g.fillEllipse (centre);
            g.setColour (juce::Colours::white);
            g.drawLine ({ tipAt (r * 0.2f), tipAt (r * 0.68f) }, 1.5f);
            break;
        }
        case KnobStyle::chicken:
        default:
        {
            juce::ColourGradient body (juce::Colour (0xff3a3a3e), box.getX(), box.getY(), juce::Colour (0xff0b0b0c), box.getRight(), box.getBottom(), false);
            g.setGradientFill (body);
            g.fillEllipse (box);
            juce::Path p;
            p.addTriangle (0.0f, -r * 1.15f, -r * 0.32f, 0.0f, r * 0.32f, 0.0f);
            p.applyTransform (juce::AffineTransform::rotation (angle).translated (c.x, c.y));
            g.setColour (juce::Colour (0xff1c1c1e));
            g.fillPath (p);
            g.setColour (juce::Colour (0xffe8e2d0));
            g.drawLine ({ c, tipAt (r * 0.95f) }, 1.6f);
            break;
        }
    }
    g.setColour (juce::Colours::white.withAlpha (0.15f));
    g.drawEllipse (box.reduced (1.0f), 1.0f);
}

void drawVuMeter (juce::Graphics& g, juce::Rectangle<float> r, float needle, bool lit)
{
    g.setColour (juce::Colours::black);
    g.fillRoundedRectangle (r.expanded (2.0f), 3.0f);
    juce::ColourGradient face (lit ? juce::Colour (0xfff3dfa8) : juce::Colour (0xff8c8270), r.getCentreX(), r.getY(),
                               lit ? juce::Colour (0xffd9b86a) : juce::Colour (0xff6b6253), r.getCentreX(), r.getBottom(), false);
    g.setGradientFill (face);
    g.fillRoundedRectangle (r, 2.0f);

    const auto pivot = juce::Point<float> (r.getCentreX(), r.getBottom() + r.getHeight() * 0.35f);
    const float radius = r.getHeight() * 1.05f;
    for (int i = 0; i <= 10; ++i)
    {
        float t = (float) i / 10.0f;
        float ang = -0.75f + 1.5f * t;
        auto p1 = pivot + juce::Point<float> (std::sin (ang), -std::cos (ang)) * radius;
        auto p2 = pivot + juce::Point<float> (std::sin (ang), -std::cos (ang)) * (radius - (i % 5 == 0 ? 6.0f : 3.5f));
        g.setColour (t > 0.72f ? juce::Colour (0xffb3261e) : juce::Colour (0xff2a2418));
        g.drawLine ({ p1, p2 }, 1.0f);
    }
    g.setColour (juce::Colour (0xff2a2418));
    g.setFont (juce::Font (juce::FontOptions (7.5f, juce::Font::bold)));
    g.drawText ("VU", r.withTrimmedTop (r.getHeight() * 0.45f), juce::Justification::centred);

    float ang = -0.75f + 1.5f * needle;
    auto tip = pivot + juce::Point<float> (std::sin (ang), -std::cos (ang)) * (radius - 1.0f);
    juce::Graphics::ScopedSaveState s (g);
    g.reduceClipRegion (r.toNearestInt());
    g.setColour (juce::Colour (0xff1a1410));
    g.drawLine ({ pivot, tip }, 1.2f);
    g.setColour (juce::Colours::white.withAlpha (0.18f));   // glass reflection
    g.fillRect (r.withHeight (r.getHeight() * 0.35f));
}

void drawJewelLamp (juce::Graphics& g, juce::Point<float> c, float r, bool on, juce::Colour colour)
{
    if (on)
    {
        juce::ColourGradient glow (colour.withAlpha (0.55f), c.x, c.y, colour.withAlpha (0.0f), c.x + r * 3.2f, c.y, true);
        g.setGradientFill (glow);
        g.fillEllipse (juce::Rectangle<float> (r * 6.4f, r * 6.4f).withCentre (c));
    }
    auto box = juce::Rectangle<float> (r * 2.0f, r * 2.0f).withCentre (c);
    g.setColour (juce::Colour (0xff9a9aa0));
    g.fillEllipse (box.expanded (2.0f));   // chrome bezel
    juce::ColourGradient lens (on ? colour.brighter (0.8f) : colour.darker (2.5f), box.getX() + r * 0.5f, box.getY() + r * 0.5f,
                               on ? colour.darker (0.3f) : juce::Colour (0xff160606), box.getRight(), box.getBottom(), true);
    g.setGradientFill (lens);
    g.fillEllipse (box);
    g.setColour (juce::Colours::white.withAlpha (on ? 0.7f : 0.25f));
    g.fillEllipse (box.getX() + r * 0.45f, box.getY() + r * 0.35f, r * 0.55f, r * 0.45f);
}

struct Finish
{
    juce::Colour plate, ink, accent;
    bool meter = false;
    KnobStyle knob = KnobStyle::chicken;
    juce::Colour cap { 0xffd23b2b };
};

Finish finishFor (const ResolvedStep& st, const juce::String& busType)
{
    const juce::Colour white (0xfff4f4f2), black (0xff141416);
    if (busType == "delay")  return { juce::Colour (0xff2453a6), white, juce::Colour (0xfff2c94c), false, KnobStyle::chicken };            // royal-blue delay
    if (busType == "reverb") return { juce::Colour (0xffcfd1cf), black, juce::Colour (0xff2f4a8a), false, KnobStyle::blackCap, juce::Colour (0xff3b6fd1) };
    if (busType == "fx")     return { juce::Colour (0xff2b2540), white, juce::Colour (0xffc7b8f0), false, KnobStyle::silver };

    if (st.slot == "comp1")      return { black, juce::Colour (0xffeee8d8), juce::Colour (0xffe0a040), true, KnobStyle::cream };          // black FET, ivory knobs
    if (st.slot == "comp2")      return { juce::Colour (0xffe4e4e0), black, juce::Colour (0xffc0392b), true, KnobStyle::blackCap };       // silver-white leveler
    if (st.slot == "saturation") return { juce::Colour (0xffdc6a24), black, juce::Colour (0xfff6f1e6), true, KnobStyle::chicken };        // orange
    if (st.slot == "cleanupEq")  return { juce::Colour (0xff2b62a6), white, juce::Colour (0xffffd23f), false, KnobStyle::blackCap, juce::Colour (0xffffc928) };
    if (st.slot == "toneEq")     return { juce::Colour (0xff1c2d63), juce::Colour (0xffe9edf5), juce::Colour (0xffc9d3ea), false, KnobStyle::silver };   // navy
    if (st.slot == "utility")    return { juce::Colour (0xff3c3f44), white, juce::Colour (0xffb8c4cc), false, KnobStyle::silver };
    if (st.slot == "deesser")    return { juce::Colour (0xff5d6166), white, juce::Colour (0xff9fe0d0), false, KnobStyle::silver };
    if (st.slot == "air")        return { juce::Colour (0xffeae4d2), juce::Colour (0xff222222), juce::Colour (0xffb0302a), false, KnobStyle::blackCap };
    if (st.slot == "tune")       return { juce::Colour (0xff17181b), white, juce::Colour (0xff3fd0c0), false, KnobStyle::silver };
    return { juce::Colour (0xff2a2b2f), white, juce::Colour (0xffc9a227), false, KnobStyle::silver };
}
} // namespace

//==============================================================================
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

    const int x = cheekW, w = width - 2 * cheekW;
    int y = capH + 6;
    headers.push_back ({ "INSERT CHAIN  -  " + recipe.roleName.toUpperCase(), { x, y, w, headerH } });
    y += headerH + gap;

    int n = 1;
    for (auto& st : recipe.chain)
    {
        Unit u;
        u.ref.templateIndex = st.templateIndex;
        u.step = st;
        u.number = n++;
        u.bounds = { x, y, w, unitH };
        units.push_back (u);
        y += unitH + gap;
    }

    for (auto& bus : recipe.sends)
    {
        y += 6;
        headers.push_back ({ bus.type.toUpperCase() + " SEND  -  " + bus.busName.fromFirstOccurrenceOf (" - ", false, false).toUpperCase()
                                 + "   |   SEND " + bus.sendLevel, { x, y, w, headerH } });
        y += headerH + gap;
        for (size_t i = 0; i < bus.chain.size(); ++i)
        {
            Unit u;
            u.ref.isSend = true;
            u.ref.busKey = bus.key;
            u.ref.chainIndex = (int) i;
            u.step = bus.chain[i];
            u.step.slotLabel = u.step.slot == "utility" ? juce::String ("Return EQ")
                                                        : bus.type.substring (0, 1).toUpperCase() + bus.type.substring (1);
            u.busType = u.step.slot == "utility" ? juce::String() : bus.type;
            u.number = (int) i + 1;
            u.bounds = { x, y, w, unitH };
            units.push_back (u);
            y += unitH + gap;
        }
    }
    y += 6 + capH + feetH;

    for (auto& u : units)
        u.valuesButton = { u.bounds.getRight() - 26 - 64, u.bounds.getBottom() - 26, 60, 18 };

    if (getHeight() != y || getWidth() != width)
        setSize (width, juce::jmax (1, y));
}

//==============================================================================
void RackView::paintCase (juce::Graphics& g)
{
    const int W = getWidth(), H = getHeight() - feetH;

    // inside of the cabinet
    g.setColour (juce::Colour (0xff0b0b0b));
    g.fillRect (cheekW, capH, W - 2 * cheekW, H - 2 * capH);

    // black rack rails with tapped holes
    for (auto rx : { cheekW, W - cheekW - railW })
    {
        juce::ColourGradient rail (juce::Colour (0xff222224), (float) rx, 0, juce::Colour (0xff0d0d0e), (float) (rx + railW), 0, false);
        g.setGradientFill (rail);
        g.fillRect (rx, capH, railW, H - 2 * capH);
        g.setColour (juce::Colours::black);
        for (int y = capH + 8; y < H - capH; y += 15)
            g.fillEllipse ((float) rx + 5.0f, (float) y, 6.0f, 6.0f);
    }

    // birch-ply cabinet (cached)
    if (! woodCache.isValid() || woodCache.getHeight() != getHeight() || woodCache.getWidth() != W)
    {
        woodCache = juce::Image (juce::Image::ARGB, W, getHeight(), true);
        juce::Graphics wg (woodCache);

        // rubber feet
        wg.setColour (juce::Colour (0xff0e0e0e));
        for (auto fx : { 18, W - 18 - 34 })
            wg.fillRoundedRectangle ((float) fx, (float) H - 2.0f, 34.0f, (float) feetH + 2.0f, 3.0f);

        // side panels and top/bottom boards: birch faces with the ply laminations on the outer edge
        const int ply = 7;
        wg.drawImageAt (Booth::renderPlywood (cheekW, H - 2 * capH, true, 7), 0, capH);
        wg.drawImageAt (Booth::renderPlywood (cheekW, H - 2 * capH, true, 23), W - cheekW, capH);
        Booth::drawPlyEdge (wg, { 0.0f, (float) capH, (float) ply, (float) (H - 2 * capH) }, true);
        Booth::drawPlyEdge (wg, { (float) (W - ply), (float) capH, (float) ply, (float) (H - 2 * capH) }, true);
        for (auto cy : { 0, H - capH })
        {
            wg.drawImageAt (Booth::renderPlywood (W, capH, false, 11 + cy), 0, cy);
            Booth::drawPlyEdge (wg, { 0.0f, (float) (cy == 0 ? 0 : H - ply), (float) W, (float) ply }, false);
            juce::ColourGradient sheen (juce::Colours::white.withAlpha (0.12f), 0, (float) cy, juce::Colours::black.withAlpha (0.18f), 0, (float) (cy + capH), false);
            wg.setGradientFill (sheen);
            wg.fillRect (0, cy, W, capH);
            wg.setColour (juce::Colours::black.withAlpha (0.35f));
            wg.drawHorizontalLine (cy + capH - 1, 0.0f, (float) W);
        }
        for (auto cx : { 0, W - cheekW })
        {
            juce::ColourGradient sheen (juce::Colours::white.withAlpha (0.10f), (float) cx, 0, juce::Colours::black.withAlpha (0.22f), (float) (cx + cheekW), 0, false);
            wg.setGradientFill (sheen);
            wg.fillRect (cx, capH, cheekW, H - 2 * capH);
        }

        // shadow where the boards meet the opening
        wg.setColour (juce::Colours::black.withAlpha (0.55f));
        wg.drawRect (cheekW - 1, capH - 1, W - 2 * cheekW + 2, H - 2 * capH + 2, 2);

        // small aluminium maker's badge on the top board
        auto badge = juce::Rectangle<float> ((float) W * 0.5f - 74.0f, 4.0f, 148.0f, (float) capH - 8.0f);
        juce::ColourGradient al (juce::Colour (0xffe9eaeb), badge.getX(), badge.getY(), juce::Colour (0xff9a9da2), badge.getX(), badge.getBottom(), false);
        wg.setGradientFill (al);
        wg.fillRoundedRectangle (badge, 2.0f);
        wg.setColour (juce::Colours::black.withAlpha (0.4f));
        wg.drawRoundedRectangle (badge, 2.0f, 0.8f);
        wg.setColour (juce::Colour (0xff1a1a1a));
        wg.setFont (juce::Font (juce::FontOptions (9.5f, juce::Font::bold)));
        wg.drawText ("DEAD GOLD  STUDIO RACK", badge, juce::Justification::centred);
    }
    g.drawImageAt (woodCache, 0, 0);

    // soft room light from above
    juce::ColourGradient light (juce::Colour (0x18fff0d0), (float) W * 0.5f, 0.0f, juce::Colour (0x00000000), (float) W * 0.5f, (float) juce::jmin (H, 600), false);
    g.setGradientFill (light);
    g.fillRect (cheekW, capH, W - 2 * cheekW, juce::jmin (H, 600));
}

void RackView::paintHeader (juce::Graphics& g, const Header& h) const
{
    // perforated 1U vent panel with a silkscreened label
    auto r = h.bounds.toFloat();
    g.setColour (juce::Colour (0xff151517));
    g.fillRect (r);
    g.setColour (juce::Colours::white.withAlpha (0.08f));
    g.drawHorizontalLine ((int) r.getY(), r.getX(), r.getRight());
    for (auto sx : { r.getX() + 9.0f, r.getRight() - 9.0f })
        drawScrew (g, { sx, r.getCentreY() }, 3.4f, true);

    juce::GlyphArrangement ga;
    ga.addLineOfText (juce::Font (juce::FontOptions (11.0f, juce::Font::bold)), h.text, 0.0f, 0.0f);
    const float labelW = ga.getBoundingBox (0, -1, true).getWidth() + 24.0f;
    auto label = juce::Rectangle<float> (r.getX() + 24.0f, r.getY() + 5.0f, labelW, r.getHeight() - 10.0f);

    auto vent = juce::Rectangle<float> (label.getRight() + 8.0f, r.getY() + 6.0f, r.getRight() - 24.0f - label.getRight() - 8.0f, r.getHeight() - 12.0f);
    for (float y = vent.getY() + 2.0f; y < vent.getBottom() - 2.0f; y += 5.0f)
        for (float x = vent.getX() + (std::fmod (y, 10.0f) < 5.0f ? 0.0f : 2.5f); x < vent.getRight() - 3.0f; x += 5.0f)
        {
            g.setColour (juce::Colour (0xff030303));
            g.fillEllipse (x, y, 3.0f, 3.0f);
            g.setColour (juce::Colours::white.withAlpha (0.06f));
            g.drawLine (x + 0.5f, y + 3.2f, x + 2.5f, y + 3.2f, 0.5f);
        }

    g.setColour (juce::Colour (0xffeeeeea));
    g.setFont (juce::Font (juce::FontOptions (11.0f, juce::Font::bold)));
    g.drawText (h.text, label, juce::Justification::centredLeft, true);
}

void RackView::paintUnit (juce::Graphics& g, const Unit& u, bool hovered) const
{
    const auto f = finishFor (u.step, u.busType);
    const bool on = u.step.enabled;
    auto r = u.bounds.toFloat();

    // drop shadow onto the rack below
    g.setColour (juce::Colours::black.withAlpha (0.6f));
    g.fillRect (r.translated (0.0f, 2.0f));

    // faceplate with subtle brushed texture and bevelled edges
    juce::ColourGradient plate (f.plate.brighter (0.12f), r.getX(), r.getY(), f.plate.darker (0.25f), r.getX(), r.getBottom(), false);
    g.setGradientFill (plate);
    g.fillRect (r);
    g.setColour ((f.plate.getPerceivedBrightness() > 0.5f ? juce::Colours::black : juce::Colours::white).withAlpha (0.012f));
    for (float y = r.getY() + 3.0f; y < r.getBottom(); y += 3.0f)
        g.drawHorizontalLine ((int) y, r.getX(), r.getRight());
    g.setColour (juce::Colours::white.withAlpha (0.18f));
    g.drawHorizontalLine ((int) r.getY(), r.getX(), r.getRight());
    g.setColour (juce::Colours::black.withAlpha (0.55f));
    g.drawHorizontalLine ((int) r.getBottom() - 1, r.getX(), r.getRight());

    // ears: black screws with nylon washers into the rails
    for (auto sx : { r.getX() + 9.0f, r.getRight() - 9.0f })
        for (auto sy : { r.getY() + 14.0f, r.getBottom() - 14.0f })
            drawScrew (g, { sx, sy }, 3.8f, true);

    auto inner = u.bounds.reduced (24, 9);

    // power jewel + unit number
    auto lampArea = inner.removeFromLeft (34);
    drawJewelLamp (g, { (float) lampArea.getCentreX(), (float) lampArea.getY() + 14.0f }, 5.5f, on,
                   on ? juce::Colour (0xffff3a2a) : juce::Colour (0xffa0241a));
    g.setColour (f.ink.withAlpha (0.55f));
    g.setFont (juce::Font (juce::FontOptions (10.0f, juce::Font::bold)));
    g.drawText (on ? "ON" : "OFF", lampArea.withTrimmedTop (26).withHeight (12), juce::Justification::centred);
    g.drawText (juce::String (u.number), lampArea.withTrimmedTop (44).withHeight (14), juce::Justification::centred);

    // Host Mode: amber "LOADED" lamp
    if (isHosted && isHosted (u.step))
        drawJewelLamp (g, { (float) lampArea.getCentreX(), (float) inner.getBottom() - 4.0f }, 3.5f, true, juce::Colour (0xffffb020));

    // engraved name plate
    auto nameArea = inner.removeFromLeft (juce::jmin (210, inner.getWidth() / 2 - 10));
    g.setColour (f.accent);
    g.setFont (juce::Font (juce::FontOptions (9.5f, juce::Font::bold)));
    g.drawText ((u.step.vendor + "   " + u.step.slotLabel).toUpperCase(), nameArea.removeFromTop (15), juce::Justification::centredLeft, true);
    g.setColour (f.ink.withAlpha (on ? 1.0f : 0.5f));
    g.setFont (juce::Font (juce::FontOptions (19.0f, juce::Font::bold)));
    g.drawText (u.step.plugin.toUpperCase(), nameArea.removeFromTop (26), juce::Justification::centredLeft, true);
    g.setColour (f.ink.withAlpha (0.6f));
    g.setFont (juce::Font (juce::FontOptions (10.5f, juce::Font::italic)));
    juce::String sub = u.step.container.isNotEmpty() ? "in " + u.step.container
                     : u.step.replaces.isNotEmpty() ? "replaces " + u.step.replaces : u.step.purpose;
    g.drawText (on ? sub : juce::String ("BYPASSED"), nameArea.removeFromTop (16), juce::Justification::centredLeft, true);

    inner.removeFromLeft (6);

    // VU meter on dynamics/colour gear
    const auto seed = (u.step.plugin.hashCode() & 0xffff) / 65535.0f;
    if (f.meter && inner.getWidth() > 260)
    {
        auto meter = inner.removeFromLeft (76).withSizeKeepingCentre (70, 46).toFloat();
        drawVuMeter (g, meter, on ? 0.25f + 0.35f * seed : 0.0f, on);
        inner.removeFromLeft (8);
    }

    // amber backlit displays for the first settings
    auto knobArea = inner.removeFromRight (inner.getWidth() > 200 ? 68 : 0);
    const int maxReadouts = juce::jlimit (0, 3, inner.getWidth() / 86);
    const int cw = maxReadouts > 0 ? inner.getWidth() / maxReadouts : 0;
    for (int i = 0; i < maxReadouts && i < (int) u.step.settings.size(); ++i)
    {
        auto& [name, value] = u.step.settings[(size_t) i];
        auto cell = inner.removeFromLeft (cw).reduced (3, 0);
        const bool edited = u.step.adjusted.contains (name);
        g.setColour (f.ink.withAlpha (0.65f));
        g.setFont (juce::Font (juce::FontOptions (8.5f, juce::Font::bold)));
        g.drawText (name.toUpperCase(), cell.removeFromTop (14), juce::Justification::centredLeft, true);
        auto lcd = cell.removeFromTop (30).toFloat();
        g.setColour (juce::Colours::black);
        g.fillRoundedRectangle (lcd.expanded (1.5f), 3.0f);
        juce::ColourGradient glass (on ? juce::Colour (0xff2a1a06) : juce::Colour (0xff141210), lcd.getX(), lcd.getY(),
                                    on ? juce::Colour (0xff120b03) : juce::Colour (0xff0b0a09), lcd.getX(), lcd.getBottom(), false);
        g.setGradientFill (glass);
        g.fillRoundedRectangle (lcd, 2.5f);
        g.setColour (on ? (edited ? juce::Colour (0xffffe08a) : juce::Colour (0xffffa63a)) : juce::Colour (0xff4a3a22));
        g.setFont (juce::Font (juce::FontOptions (juce::Font::getDefaultMonospacedFontName(), 11.0f, juce::Font::plain)));
        g.drawFittedText (value, lcd.toNearestInt().reduced (6, 2), juce::Justification::centredLeft, 2, 0.75f);
    }

    // front-panel knobs in the gear's own style
    if (! knobArea.isEmpty())
    {
        const float kr = f.knob == KnobStyle::cream ? 13.0f : 11.0f;
        drawKnob (g, { (float) knobArea.getX() + 18.0f, (float) knobArea.getY() + 20.0f }, kr, -1.2f + 2.4f * seed, f.knob, f.cap);
        drawKnob (g, { (float) knobArea.getX() + 47.0f, (float) knobArea.getY() + 20.0f }, kr, -0.6f + 1.8f * (1.0f - seed), f.knob,
                  f.knob == KnobStyle::blackCap ? f.cap.withRotatedHue (0.12f) : f.cap);
        g.setColour (f.ink.withAlpha (0.6f));
        g.setFont (juce::Font (juce::FontOptions (7.5f, juce::Font::bold)));
        g.drawText ("INPUT", juce::Rectangle<float> ((float) knobArea.getX() + 4.0f, (float) knobArea.getY() + 36.0f, 28.0f, 10.0f), juce::Justification::centred);
        g.drawText ("OUTPUT", juce::Rectangle<float> ((float) knobArea.getX() + 32.0f, (float) knobArea.getY() + 36.0f, 30.0f, 10.0f), juce::Justification::centred);
    }

    // VALUES button (numbers), engraved
    auto vb = u.valuesButton.toFloat();
    g.setColour (juce::Colours::black.withAlpha (f.plate.getPerceivedBrightness() > 0.5f ? 0.8f : 0.45f));
    g.fillRoundedRectangle (vb, 3.0f);
    g.setColour (f.plate.getPerceivedBrightness() > 0.5f ? juce::Colour (0xffeeeeea) : f.accent.withAlpha (0.9f));
    g.drawRoundedRectangle (vb, 3.0f, 1.0f);
    g.setFont (juce::Font (juce::FontOptions (9.0f, juce::Font::bold)));
    g.drawText ("VALUES", vb, juce::Justification::centred);

    if (hovered)
    {
        g.setColour (Colours::goldBright.withAlpha (0.9f));
        g.drawRect (r, 1.5f);
        g.setColour (f.accent);
        g.setFont (juce::Font (juce::FontOptions (9.5f, juce::Font::bold)));
        g.drawText (u.ref.isSend ? "CLICK FOR VALUES" : "CLICK TO OPEN PLUGIN",
                    u.bounds.reduced (26, 6).removeFromTop (14), juce::Justification::topRight);
    }
}

void RackView::paint (juce::Graphics& g)
{
    paintCase (g);
    for (auto& h : headers)
        paintHeader (g, h);
    for (size_t i = 0; i < units.size(); ++i)
        paintUnit (g, units[i], (int) i == hover);
}

//==============================================================================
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
            if (e.mods.isPopupMenu())
            {
                if (onContextMenu) onContextMenu (u.ref);
            }
            else if (u.valuesButton.contains (e.getPosition()) || u.ref.isSend)
            {
                if (onEditValues) onEditValues (u.ref);
            }
            else if (onUnitClicked)
                onUnitClicked (u.ref);
            return;
        }
}

} // namespace dg
