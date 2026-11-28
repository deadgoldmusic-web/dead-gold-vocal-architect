#pragma once

#include <JuceHeader.h>
#include "../Model/VocalTemplate.h"

namespace dg
{
namespace Colours
{
    const juce::Colour background { 0xff0b0b0c };
    const juce::Colour panel      { 0xd60f0f11 };   // dark glass over the booth foam
    const juce::Colour card       { 0xff1a1a1d };
    const juce::Colour cardHover  { 0xff222226 };
    const juce::Colour outline    { 0xff2c2c31 };
    const juce::Colour gold       { 0xffc9a227 };
    const juce::Colour goldBright { 0xffe6c35c };
    const juce::Colour goldDim    { 0xff7a6420 };
    const juce::Colour text       { 0xffece6d6 };
    const juce::Colour textDim    { 0xff8d8a82 };
    const juce::Colour onAir      { 0xffd6332b };
}

class DeadGoldLookAndFeel : public juce::LookAndFeel_V4
{
public:
    DeadGoldLookAndFeel();

    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&, bool highlighted, bool down) override;
    void drawComboBox (juce::Graphics&, int w, int h, bool down, int bx, int by, int bw, int bh, juce::ComboBox&) override;
    juce::Font getComboBoxFont (juce::ComboBox&) override;
    juce::Font getTextButtonFont (juce::TextButton&, int buttonHeight) override;
    void drawPopupMenuBackground (juce::Graphics&, int width, int height) override;
    void drawLinearSlider (juce::Graphics&, int x, int y, int w, int h, float sliderPos, float minPos, float maxPos,
                           juce::Slider::SliderStyle, juce::Slider&) override;
    int getSliderThumbRadius (juce::Slider&) override;
};

/** Vocal-booth graphics: wedge acoustic foam, studio mic, ON AIR light. */
namespace Booth
{
    /** Renders a tile of wedge acoustic foam filling `size` (cache the result). */
    juce::Image renderFoam (juce::Point<int> size, float scale);
    /** Large-diaphragm condenser mic with shock mount, drawn into `area`. */
    void drawMic (juce::Graphics&, juce::Rectangle<float> area, juce::Colour body, juce::Colour accent);
    /** Round mesh pop filter on a gooseneck clamp. */
    void drawPopFilter (juce::Graphics&, juce::Rectangle<float> area, juce::Colour ring);
    /** Mic + pop filter scene with a spotlight, for the booth window. */
    void drawMicScene (juce::Graphics&, juce::Rectangle<float> area);
    /** Wood trim around the booth walls and a warm ceiling light. */
    void drawBoothFrame (juce::Graphics&, juce::Rectangle<float> bounds);
    /** Rounded "ON AIR" box; lit = red glow. */
    void drawOnAirLight (juce::Graphics&, juce::Rectangle<float> area, bool lit, const juce::String& label);
    /** Dark glass panel with a thin gold edge. */
    void drawGlassPanel (juce::Graphics&, juce::Rectangle<float> area, const juce::String& title = {});
    /** Light birch plywood face (grain along `grainVertical`); cache the result. */
    juce::Image renderPlywood (int w, int h, bool grainVertical, int seed);
    /** The cut edge of a plywood board: thin laminations running along the board. */
    void drawPlyEdge (juce::Graphics&, juce::Rectangle<float> area, bool layersVertical);
}

/** Cover art for a style. A user image in the Artwork folder wins (shown in
    black & white for a consistent catalogue look); otherwise a generated
    black & white cover with the artist / style name. Cached per id + size. */
class ArtworkCache
{
public:
    juce::Image get (const VocalTemplate&, int size);
    void clear() { cache.clear(); }

    static juce::File findUserArtwork (const VocalTemplate&);
    static juce::Image generateCover (const VocalTemplate&, int size);
    static juce::Image toBlackAndWhite (const juce::Image&);

private:
    std::map<juce::String, juce::Image> cache;
};

} // namespace dg
