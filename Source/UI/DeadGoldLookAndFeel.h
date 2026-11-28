#pragma once

#include <JuceHeader.h>
#include "../Model/VocalTemplate.h"

namespace dg
{
namespace Colours
{
    const juce::Colour background { 0xff0b0b0c };
    const juce::Colour panel      { 0xff151517 };
    const juce::Colour card       { 0xff1c1c1f };
    const juce::Colour cardHover  { 0xff242428 };
    const juce::Colour outline    { 0xff2c2c31 };
    const juce::Colour gold       { 0xffc9a227 };
    const juce::Colour goldBright { 0xffe6c35c };
    const juce::Colour goldDim    { 0xff7a6420 };
    const juce::Colour text       { 0xffece6d6 };
    const juce::Colour textDim    { 0xff8d8a82 };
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
};

/** Cover art for a style: the user's image (Artwork folder) if present,
    otherwise a generated Dead Gold "box art" cover. Cached per template id. */
class ArtworkCache
{
public:
    juce::Image get (const VocalTemplate&, int size);
    void clear() { cache.clear(); }

    static juce::File findUserArtwork (const VocalTemplate&);
    static juce::Image generateCover (const VocalTemplate&, int size);

private:
    std::map<juce::String, juce::Image> cache;
};

} // namespace dg
