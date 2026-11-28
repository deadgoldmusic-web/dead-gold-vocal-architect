#include "SimplePdfWriter.h"

namespace dg
{
SimplePdfWriter::SimplePdfWriter (float w, float h, float m)
    : pageW (w), pageH (h), margin (m)
{
    newPage();
}

void SimplePdfWriter::newPage()
{
    pages.add ({});
    cursorY = pageH - margin;
}

void SimplePdfWriter::pageBreak() { newPage(); }

void SimplePdfWriter::ensureRoom (float height)
{
    if (cursorY - height < margin + 18.0f)  // leave room for the footer
        newPage();
}

void SimplePdfWriter::space (float points)
{
    cursorY -= points;
    if (cursorY < margin + 18.0f)
        newPage();
}

float SimplePdfWriter::charWidthFactor (Font f)
{
    switch (f)
    {
        case Font::mono:
        case Font::monoBold: return 0.6f;
        case Font::bold:     return 0.56f;
        case Font::regular:  return 0.52f;
    }
    return 0.55f;
}

const char* SimplePdfWriter::fontResource (Font f)
{
    switch (f)
    {
        case Font::regular:  return "/F1";
        case Font::bold:     return "/F2";
        case Font::mono:     return "/F3";
        case Font::monoBold: return "/F4";
    }
    return "/F1";
}

juce::String SimplePdfWriter::encode (const juce::String& s)
{
    // Convert to the WinAnsi subset that the standard 14 fonts can show,
    // replacing typographic characters with plain equivalents.
    juce::String out;
    for (auto p = s.getCharPointer(); ! p.isEmpty(); ++p)
    {
        auto c = *p;
        switch (c)
        {
            case '(':  out << "\\(";  break;
            case ')':  out << "\\)";  break;
            case '\\': out << "\\\\"; break;
            case 0x2014: case 0x2013: out << "-"; break;   // dashes
            case 0x2018: case 0x2019: out << "'"; break;
            case 0x201C: case 0x201D: out << "\""; break;
            case 0x2026: out << "..."; break;
            case 0x2192: out << "->"; break;
            case 0x00B7: case 0x2022: out << "\\267"; break; // middle dot / bullet
            case 0x00B1: out << "\\261"; break;              // +/-
            case 0x00B0: out << "\\260"; break;              // degree
            default:
                if (c >= 32 && c < 127)        out << juce::String::charToString (c);
                else if (c >= 160 && c <= 255) out << "\\" << juce::String::charToString ((juce::juce_wchar) ('0' + ((c >> 6) & 7))) << juce::String::charToString ((juce::juce_wchar) ('0' + ((c >> 3) & 7))) << juce::String::charToString ((juce::juce_wchar) ('0' + (c & 7)));
                else if (c == '\t')            out << "    ";
                else                           out << "?";
        }
    }
    return out;
}

void SimplePdfWriter::text (const juce::String& textIn, Font font, float size, Rgb colour, float indent, float spaceAfter)
{
    const float lineH = size * 1.3f;
    const float maxW  = pageW - 2.0f * margin - indent;
    const int maxChars = juce::jmax (10, (int) (maxW / (size * charWidthFactor (font))));

    juce::StringArray paragraphs;
    paragraphs.addLines (textIn);

    for (auto& para : paragraphs)
    {
        // Word wrap
        juce::StringArray lines;
        juce::String current;
        auto words = juce::StringArray::fromTokens (para, " ", "");
        for (auto& w : words)
        {
            auto candidate = current.isEmpty() ? w : current + " " + w;
            if (candidate.length() > maxChars && current.isNotEmpty())
            {
                lines.add (current);
                current = w;
            }
            else
                current = candidate;

            while (current.length() > maxChars)  // very long token
            {
                lines.add (current.substring (0, maxChars));
                current = current.substring (maxChars);
            }
        }
        lines.add (current);

        for (auto& line : lines)
        {
            ensureRoom (lineH);
            cursorY -= size;
            auto& page = pages.getReference (pages.size() - 1);
            page.content << "BT " << fontResource (font) << " " << juce::String (size, 1) << " Tf "
                         << juce::String (colour.r, 3) << " " << juce::String (colour.g, 3) << " " << juce::String (colour.b, 3) << " rg "
                         << juce::String (margin + indent, 1) << " " << juce::String (cursorY, 1) << " Td ("
                         << encode (line) << ") Tj ET\n";
            cursorY -= (lineH - size);
        }
    }
    cursorY -= spaceAfter;
}

void SimplePdfWriter::rule (Rgb c, float thickness, float spaceAround)
{
    ensureRoom (spaceAround * 2.0f);
    cursorY -= spaceAround;
    auto& page = pages.getReference (pages.size() - 1);
    page.content << juce::String (c.r, 3) << " " << juce::String (c.g, 3) << " " << juce::String (c.b, 3) << " RG "
                 << juce::String (thickness, 2) << " w "
                 << juce::String (margin, 1) << " " << juce::String (cursorY, 1) << " m "
                 << juce::String (pageW - margin, 1) << " " << juce::String (cursorY, 1) << " l S\n";
    cursorY -= spaceAround;
}

juce::MemoryBlock SimplePdfWriter::finish()
{
    // Footer + page numbers
    for (int i = 0; i < pages.size(); ++i)
    {
        auto& page = pages.getReference (i);
        juce::String f = footer.isNotEmpty() ? footer : juce::String();
        auto pageNo = "Page " + juce::String (i + 1) + " of " + juce::String (pages.size());
        const float fs = 6.5f;
        const int maxChars = (int) ((pageW - 2.0f * margin - 60.0f) / (fs * 0.52f));
        juce::StringArray fl;
        juce::String cur;
        for (auto& w : juce::StringArray::fromTokens (f, " ", ""))
        {
            auto cand = cur.isEmpty() ? w : cur + " " + w;
            if (cand.length() > maxChars) { fl.add (cur); cur = w; } else cur = cand;
        }
        if (cur.isNotEmpty()) fl.add (cur);

        float y = margin - 6.0f + (float) (fl.size() - 1) * fs * 1.25f;
        for (auto& l : fl)
        {
            page.content << "BT /F1 " << juce::String (fs, 1) << " Tf 0.45 0.45 0.45 rg "
                         << juce::String (margin, 1) << " " << juce::String (y, 1) << " Td (" << encode (l) << ") Tj ET\n";
            y -= fs * 1.25f;
        }
        page.content << "BT /F1 " << juce::String (fs, 1) << " Tf 0.45 0.45 0.45 rg "
                     << juce::String (pageW - margin - 50.0f, 1) << " " << juce::String (margin - 6.0f, 1)
                     << " Td (" << encode (pageNo) << ") Tj ET\n";
    }

    juce::MemoryOutputStream out;
    juce::Array<juce::int64> offsets;

    auto beginObj = [&] (int num)
    {
        while (offsets.size() < num) offsets.add (0);
        offsets.set (num - 1, (juce::int64) out.getPosition());
        out << num << " 0 obj\n";
    };

    out << "%PDF-1.4\n%\xE2\xE3\xCF\xD3\n";

    // 1 catalog, 2 pages, 3-6 fonts, then (page, content) pairs
    const int firstPageObj = 7;
    beginObj (1); out << "<< /Type /Catalog /Pages 2 0 R >>\nendobj\n";

    beginObj (2);
    out << "<< /Type /Pages /Count " << pages.size() << " /Kids [";
    for (int i = 0; i < pages.size(); ++i)
        out << (firstPageObj + i * 2) << " 0 R ";
    out << "] >>\nendobj\n";

    const char* fonts[] = { "Helvetica", "Helvetica-Bold", "Courier", "Courier-Bold" };
    for (int i = 0; i < 4; ++i)
    {
        beginObj (3 + i);
        out << "<< /Type /Font /Subtype /Type1 /BaseFont /" << fonts[i] << " /Encoding /WinAnsiEncoding >>\nendobj\n";
    }

    for (int i = 0; i < pages.size(); ++i)
    {
        const int pageObj = firstPageObj + i * 2;
        beginObj (pageObj);
        out << "<< /Type /Page /Parent 2 0 R /MediaBox [0 0 " << juce::String (pageW, 0) << " " << juce::String (pageH, 0) << "]"
            << " /Resources << /Font << /F1 3 0 R /F2 4 0 R /F3 5 0 R /F4 6 0 R >> >>"
            << " /Contents " << (pageObj + 1) << " 0 R >>\nendobj\n";

        auto content = pages[i].content.toStdString();
        beginObj (pageObj + 1);
        out << "<< /Length " << (int) content.size() << " >>\nstream\n";
        out.write (content.data(), content.size());
        out << "\nendstream\nendobj\n";
    }

    auto xrefPos = out.getPosition();
    out << "xref\n0 " << (offsets.size() + 1) << "\n0000000000 65535 f \n";
    for (auto o : offsets)
        out << juce::String (o).paddedLeft ('0', 10) << " 00000 n \n";
    out << "trailer\n<< /Size " << (offsets.size() + 1) << " /Root 1 0 R >>\nstartxref\n" << (juce::int64) xrefPos << "\n%%EOF\n";

    return out.getMemoryBlock();
}

} // namespace dg
