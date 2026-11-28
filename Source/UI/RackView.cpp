#include "RackView.h"

namespace dg
{
namespace
{
//==============================================================================
// Studio materials

/** Walnut: warm brown with flowing grain and a varnish sheen. Grain runs along `vertical`. */
juce::Image renderWalnut (int w, int h, bool vertical, int seed)
{
    juce::Image img (juce::Image::RGB, juce::jmax (1, w), juce::jmax (1, h), false);
    juce::Image::BitmapData bd (img, juce::Image::BitmapData::writeOnly);
    juce::Random rnd (seed);
    const float phase1 = rnd.nextFloat() * 6.28f, phase2 = rnd.nextFloat() * 6.28f;

    for (int y = 0; y < h; ++y)
        for (int x = 0; x < w; ++x)
        {
            const float a = (float) (vertical ? x : y);    // across the grain
            const float b = (float) (vertical ? y : x);    // along the grain
            float wobble = 3.0f * std::sin (b * 0.013f + phase1) + 1.6f * std::sin (b * 0.041f + phase2 + a * 0.05f);
            float ring = std::sin ((a + wobble) * 0.55f);
            float fine = std::sin ((a + wobble * 0.5f) * 2.3f + b * 0.002f);
            float t = 0.5f + 0.32f * ring + 0.12f * fine;
            // walnut palette: dark chocolate -> warm amber brown
            auto c = juce::Colour (0xff2e1a0e).interpolatedWith (juce::Colour (0xff6b4024), juce::jlimit (0.0f, 1.0f, t));
            // pores
            if (((x * 73856093) ^ (y * 19349663)) % 97 == 0)
                c = c.darker (0.35f);
            bd.setPixelColour (x, y, c);
        }
    return img;
}

void drawScrew (juce::Graphics& g, juce::Point<float> c, float r, bool brass)
{
    auto box = juce::Rectangle<float> (r * 2.0f, r * 2.0f).withCentre (c);
    g.setColour (juce::Colours::black.withAlpha (0.5f));
    g.fillEllipse (box.translated (0.6f, 0.9f));
    juce::ColourGradient grad (brass ? juce::Colour (0xffe9cf86) : juce::Colour (0xffd8d8dc), box.getX(), box.getY(),
                               brass ? juce::Colour (0xff6e5522) : juce::Colour (0xff55555c), box.getRight(), box.getBottom(), false);
    g.setGradientFill (grad);
    g.fillEllipse (box);
    g.setColour (juce::Colours::black.withAlpha (0.65f));
    g.drawLine (c.x - r * 0.65f, c.y + r * 0.2f, c.x + r * 0.65f, c.y - r * 0.2f, juce::jmax (1.0f, r * 0.28f));
}

void drawKnob (juce::Graphics& g, juce::Point<float> c, float r, float angle)
{
    auto box = juce::Rectangle<float> (r * 2.0f, r * 2.0f).withCentre (c);
    g.setColour (juce::Colours::black.withAlpha (0.55f));
    g.fillEllipse (box.translated (1.0f, 2.0f).expanded (1.0f));
    juce::ColourGradient body (juce::Colour (0xff3a3a3e), box.getX(), box.getY(), juce::Colour (0xff0b0b0c), box.getRight(), box.getBottom(), false);
    g.setGradientFill (body);
    g.fillEllipse (box);
    // chicken-head pointer
    juce::Path p;
    p.addTriangle (0.0f, -r * 1.15f, -r * 0.32f, 0.0f, r * 0.32f, 0.0f);
    p.applyTransform (juce::AffineTransform::rotation (angle).translated (c.x, c.y));
    g.setColour (juce::Colour (0xff1c1c1e));
    g.fillPath (p);
    g.setColour (juce::Colour (0xffe8e2d0));
    g.drawLine (c.x, c.y, c.x + std::sin (angle) * r * 0.95f, c.y - std::cos (angle) * r * 0.95f, 1.6f);
    g.setColour (juce::Colours::white.withAlpha (0.18f));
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
};

Finish finishFor (const ResolvedStep& st, const juce::String& busType)
{
    if (busType == "delay")  return { juce::Colour (0xff4a1c1a), juce::Colour (0xfff0e2c8), juce::Colour (0xffe6c35c) };
    if (busType == "reverb") return { juce::Colour (0xff17283a), juce::Colour (0xffe6ecf2), juce::Colour (0xffe6c35c) };
    if (busType == "fx")     return { juce::Colour (0xff2a1f33), juce::Colour (0xffeee6f4), juce::Colour (0xffe6c35c) };

    if (st.slot == "comp1")      return { juce::Colour (0xff111113), juce::Colour (0xffe9e6dc), juce::Colour (0xffc9a227), true };
    if (st.slot == "comp2")      return { juce::Colour (0xffbdb9ae), juce::Colour (0xff1d1b17), juce::Colour (0xff7a2a1c), true };
    if (st.slot == "saturation") return { juce::Colour (0xffd8ccad), juce::Colour (0xff2a2116), juce::Colour (0xff7a2a1c), true };
    if (st.slot == "cleanupEq" || st.slot == "toneEq" || st.slot == "utility")
                                 return { juce::Colour (0xff35485a), juce::Colour (0xffeef2f5), juce::Colour (0xffe6c35c) };
    if (st.slot == "deesser")    return { juce::Colour (0xff23262b), juce::Colour (0xffe9e6dc), juce::Colour (0xffc9a227) };
    if (st.slot == "air")        return { juce::Colour (0xff3a2f24), juce::Colour (0xfff1e6d2), juce::Colour (0xffe6c35c) };
    if (st.slot == "tune")       return { juce::Colour (0xff1b1d22), juce::Colour (0xffe9e6dc), juce::Colour (0xff3fd0c0) };
    return { juce::Colour (0xff26232b), juce::Colour (0xffe9e6dc), juce::Colour (0xffc9a227) };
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
    y += 6 + capH;

    for (auto& u : units)
        u.valuesButton = { u.bounds.getRight() - 26 - 64, u.bounds.getBottom() - 26, 60, 18 };

    if (getHeight() != y || getWidth() != width)
        setSize (width, juce::jmax (1, y));
}

//==============================================================================
void RackView::paintCase (juce::Graphics& g)
{
    const int W = getWidth(), H = getHeight();

    // the inside of the rack: deep black with a warm studio light falling from above
    g.setColour (juce::Colour (0xff060606));
    g.fillRect (cheekW, capH, W - 2 * cheekW, H - 2 * capH);

    // rack rails with tapped holes
    for (auto rx : { cheekW, W - cheekW - railW })
    {
        juce::ColourGradient rail (juce::Colour (0xff2a2a2d), (float) rx, 0, juce::Colour (0xff111113), (float) (rx + railW), 0, false);
        g.setGradientFill (rail);
        g.fillRect (rx, capH, railW, H - 2 * capH);
        g.setColour (juce::Colours::black);
        for (int y = capH + 8; y < H - capH; y += 15)
            g.fillRoundedRectangle ((float) rx + 5.0f, (float) y, 6.0f, 8.0f, 2.0f);
    }

    // walnut cheeks + caps (cached; rendered at the component's current size)
    if (! woodCache.isValid() || woodCache.getHeight() != H || woodCache.getWidth() != W)
    {
        woodCache = juce::Image (juce::Image::ARGB, W, H, true);
        juce::Graphics wg (woodCache);
        auto cheek = renderWalnut (cheekW, H, true, 7);
        auto cap = renderWalnut (W, capH, false, 11);
        wg.drawImageAt (cheek, 0, 0);
        wg.drawImageAt (renderWalnut (cheekW, H, true, 23), W - cheekW, 0);
        wg.drawImageAt (cap, 0, 0);
        wg.drawImageAt (renderWalnut (W, capH, false, 31), 0, H - capH);

        // varnish sheen + rounded wood edges
        for (auto cx : { 0, W - cheekW })
        {
            juce::ColourGradient sheen (juce::Colours::white.withAlpha (0.16f), (float) cx, 0, juce::Colours::black.withAlpha (0.35f), (float) (cx + cheekW), 0, false);
            sheen.addColour (0.35, juce::Colours::white.withAlpha (0.05f));
            wg.setGradientFill (sheen);
            wg.fillRect (cx, 0, cheekW, H);
        }
        for (auto cy : { 0, H - capH })
        {
            juce::ColourGradient sheen (juce::Colours::white.withAlpha (0.14f), 0, (float) cy, juce::Colours::black.withAlpha (0.4f), 0, (float) (cy + capH), false);
            wg.setGradientFill (sheen);
            wg.fillRect (0, cy, W, capH);
        }
        wg.setColour (juce::Colours::black.withAlpha (0.6f));
        wg.drawRect (cheekW - 1, capH - 1, W - 2 * cheekW + 2, H - 2 * capH + 2, 2);

        // brass corner caps
        for (auto p : { juce::Point<int> (0, 0), { W - cheekW, 0 }, { 0, H - capH }, { W - cheekW, H - capH } })
        {
            juce::ColourGradient brass (juce::Colour (0xffe2c47a), (float) p.x, (float) p.y, juce::Colour (0xff6d5321), (float) (p.x + cheekW), (float) (p.y + capH), false);
            wg.setGradientFill (brass);
            wg.fillRoundedRectangle ((float) p.x + 2.0f, (float) p.y + 2.0f, (float) cheekW - 4.0f, (float) capH - 4.0f, 3.0f);
            drawScrew (wg, { (float) p.x + cheekW * 0.5f, (float) p.y + capH * 0.5f }, 3.0f, true);
        }

        // engraved brand plate on the top cap
        auto plate = juce::Rectangle<float> ((float) W * 0.5f - 110.0f, 3.0f, 220.0f, (float) capH - 6.0f);
        juce::ColourGradient brass (juce::Colour (0xffe9cf86), plate.getX(), plate.getY(), juce::Colour (0xff8a6a2a), plate.getX(), plate.getBottom(), false);
        wg.setGradientFill (brass);
        wg.fillRoundedRectangle (plate, 3.0f);
        wg.setColour (juce::Colour (0xff3a2a10));
        wg.setFont (juce::Font (juce::FontOptions (10.5f, juce::Font::bold)));
        wg.drawText ("DEAD GOLD  STUDIO RACK", plate, juce::Justification::centred);
    }
    g.drawImageAt (woodCache, 0, 0);

    // warm overhead light across the whole rack
    juce::ColourGradient light (juce::Colour (0x22ffd48a), (float) W * 0.5f, 0.0f, juce::Colour (0x00000000), (float) W * 0.5f, (float) juce::jmin (H, 700), false);
    g.setGradientFill (light);
    g.fillRect (cheekW, capH, W - 2 * cheekW, juce::jmin (H, 700));
}

void RackView::paintHeader (juce::Graphics& g, const Header& h) const
{
    // a blank 1U panel with an engraved brass plate
    auto r = h.bounds.toFloat();
    juce::ColourGradient blank (juce::Colour (0xff1d1d20), r.getX(), r.getY(), juce::Colour (0xff0f0f11), r.getX(), r.getBottom(), false);
    g.setGradientFill (blank);
    g.fillRect (r);
    g.setColour (juce::Colours::white.withAlpha (0.08f));
    g.drawHorizontalLine ((int) r.getY(), r.getX(), r.getRight());
    for (auto sx : { r.getX() + 9.0f, r.getRight() - 9.0f })
        drawScrew (g, { sx, r.getCentreY() }, 3.6f, false);

    auto plate = r.reduced (26.0f, 7.0f);
    juce::ColourGradient brass (juce::Colour (0xffe9cf86), plate.getX(), plate.getY(), juce::Colour (0xff8a6a2a), plate.getX(), plate.getBottom(), false);
    g.setGradientFill (brass);
    g.fillRoundedRectangle (plate, 2.5f);
    g.setColour (juce::Colours::black.withAlpha (0.35f));
    g.drawRoundedRectangle (plate, 2.5f, 1.0f);
    g.setColour (juce::Colour (0xff35260c));
    g.setFont (juce::Font (juce::FontOptions (11.0f, juce::Font::bold)));
    g.drawText (h.text, plate.reduced (10.0f, 0.0f), juce::Justification::centredLeft, true);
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
    g.setColour ((f.plate.getPerceivedBrightness() > 0.5f ? juce::Colours::black : juce::Colours::white).withAlpha (0.025f));
    for (float y = r.getY() + 2.0f; y < r.getBottom(); y += 2.0f)
        g.drawHorizontalLine ((int) y, r.getX(), r.getRight());
    g.setColour (juce::Colours::white.withAlpha (0.18f));
    g.drawHorizontalLine ((int) r.getY(), r.getX(), r.getRight());
    g.setColour (juce::Colours::black.withAlpha (0.55f));
    g.drawHorizontalLine ((int) r.getBottom() - 1, r.getX(), r.getRight());

    // ears: brass screws into the rails
    for (auto sx : { r.getX() + 9.0f, r.getRight() - 9.0f })
        for (auto sy : { r.getY() + 14.0f, r.getBottom() - 14.0f })
            drawScrew (g, { sx, sy }, 4.0f, true);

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
    auto knobArea = inner.removeFromRight (inner.getWidth() > 330 ? 64 : 0);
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

    // decorative chicken-head knobs
    if (! knobArea.isEmpty())
    {
        drawKnob (g, { (float) knobArea.getX() + 18.0f, (float) knobArea.getY() + 20.0f }, 11.0f, -1.2f + 2.4f * seed);
        drawKnob (g, { (float) knobArea.getX() + 46.0f, (float) knobArea.getY() + 20.0f }, 11.0f, -0.6f + 1.8f * (1.0f - seed));
    }

    // VALUES button (numbers), engraved
    auto vb = u.valuesButton.toFloat();
    g.setColour (juce::Colours::black.withAlpha (0.45f));
    g.fillRoundedRectangle (vb, 3.0f);
    g.setColour (f.accent.withAlpha (0.9f));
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
