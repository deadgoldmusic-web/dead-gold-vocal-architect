#pragma once

#include <juce_core/juce_core.h>

namespace dg
{
struct PdfRgb { float r = 0, g = 0, b = 0; };

/** Minimal multi-page text PDF writer (PDF 1.4, built-in Helvetica/Courier
    fonts, WinAnsi text). No external dependencies, so exports work on every
    host without a print driver. */
class SimplePdfWriter
{
public:
    enum class Font { regular, bold, mono, monoBold };

    using Rgb = PdfRgb;

    SimplePdfWriter (float pageWidth = 612.0f, float pageHeight = 792.0f, float margin = 48.0f);

    /** Adds a paragraph, word-wrapped to the page width. Starts a new page when needed. */
    void text (const juce::String& text, Font font = Font::regular, float size = 10.0f,
               Rgb colour = Rgb(), float indent = 0.0f, float spaceAfter = 2.0f);

    /** Horizontal rule across the content width. */
    void rule (Rgb colour, float thickness = 0.75f, float spaceAround = 6.0f);

    void space (float points);
    void pageBreak();

    /** Footer printed at the bottom of every page (e.g. the disclaimer). */
    void setFooter (const juce::String& footerText) { footer = footerText; }

    juce::MemoryBlock finish();

private:
    struct Page { juce::String content; };

    void ensureRoom (float height);
    void newPage();
    static juce::String encode (const juce::String&);
    static float charWidthFactor (Font);
    static const char* fontResource (Font);

    float pageW, pageH, margin;
    float cursorY = 0.0f;
    juce::Array<Page> pages;
    juce::String footer;
};

} // namespace dg
