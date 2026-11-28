#include "KeyDetector.h"
#include "../Engine/MusicTheory.h"

namespace dg
{
// Krumhansl-Kessler key profiles (tonic first).
static const double majorProfile[12] = { 6.35, 2.23, 3.48, 2.33, 4.38, 4.09, 2.52, 5.19, 2.39, 3.66, 2.29, 2.88 };
static const double minorProfile[12] = { 6.33, 2.68, 3.52, 5.38, 2.60, 3.53, 2.54, 4.75, 3.98, 2.69, 3.34, 3.17 };

juce::String KeyDetector::Candidate::name() const
{
    const int scaleIndex = minor ? 0 : 1;   // MusicTheory: 0 = Minor (Natural), 1 = Major
    return MusicTheory::spelledKey (keyIndex, scaleIndex) + (minor ? " Minor" : " Major");
}

void KeyDetector::reset (double sr)
{
    inRate = sr > 0.0 ? sr : 44100.0;
    decimation = juce::jmax (1, (int) std::round (inRate / 11025.0));
    workRate = inRate / decimation;
    decCount = 0;
    decAcc = 0.0f;

    frame.clear();
    frame.reserve (fftSize * 2);
    window.resize (fftSize);
    for (int i = 0; i < fftSize; ++i)
        window[(size_t) i] = 0.5f - 0.5f * std::cos (juce::MathConstants<float>::twoPi * (float) i / (float) (fftSize - 1));
    re.assign (fftSize, 0.0f);
    im.assign (fftSize, 0.0f);
    chromaSum.fill (0.0);
    bassSum.fill (0.0);
    framesAnalysed = 0;
}

void KeyDetector::pushSamples (const float* x, int n)
{
    if (window.empty())
        reset (inRate);

    for (int i = 0; i < n; ++i)
    {
        // Box-filter decimation: crude but fine for pitch-class energy below 2 kHz.
        decAcc += x[i];
        if (++decCount == decimation)
        {
            frame.push_back (decAcc / (float) decimation);
            decAcc = 0.0f;
            decCount = 0;

            if ((int) frame.size() >= fftSize)
            {
                processFrame();
                frame.erase (frame.begin(), frame.begin() + hopSize);
            }
        }
    }
}

double KeyDetector::getSecondsAnalysed() const
{
    return framesAnalysed * (double) hopSize / workRate;
}

void KeyDetector::fft (std::vector<float>& r, std::vector<float>& m)
{
    const int n = (int) r.size();
    for (int i = 1, j = 0; i < n; ++i)   // bit reversal
    {
        int bit = n >> 1;
        for (; j & bit; bit >>= 1)
            j ^= bit;
        j ^= bit;
        if (i < j) { std::swap (r[(size_t) i], r[(size_t) j]); std::swap (m[(size_t) i], m[(size_t) j]); }
    }
    for (int len = 2; len <= n; len <<= 1)
    {
        const double ang = -2.0 * juce::MathConstants<double>::pi / len;
        const float wr = (float) std::cos (ang), wi = (float) std::sin (ang);
        for (int i = 0; i < n; i += len)
        {
            float cr = 1.0f, ci = 0.0f;
            for (int k = 0; k < len / 2; ++k)
            {
                auto a = (size_t) (i + k), b = (size_t) (i + k + len / 2);
                float tr = r[b] * cr - m[b] * ci, ti = r[b] * ci + m[b] * cr;
                r[b] = r[a] - tr;  m[b] = m[a] - ti;
                r[a] += tr;        m[a] += ti;
                float ncr = cr * wr - ci * wi;
                ci = cr * wi + ci * wr;
                cr = ncr;
            }
        }
    }
}

void KeyDetector::processFrame()
{
    double energy = 0.0;
    for (int i = 0; i < fftSize; ++i)
        energy += (double) frame[(size_t) i] * frame[(size_t) i];
    if (std::sqrt (energy / fftSize) < silenceRms)
        return;   // don't let silence vote

    for (int i = 0; i < fftSize; ++i)
    {
        re[(size_t) i] = frame[(size_t) i] * window[(size_t) i];
        im[(size_t) i] = 0.0f;
    }
    fft (re, im);

    std::array<double, 12> c {}, b {};
    const double binHz = workRate / fftSize;
    const int lo = (int) std::ceil (65.0 / binHz), hi = juce::jmin (fftSize / 2 - 1, (int) (2100.0 / binHz));

    for (int k = lo; k <= hi; ++k)
    {
        const double mag = std::sqrt ((double) re[(size_t) k] * re[(size_t) k] + (double) im[(size_t) k] * im[(size_t) k]);
        if (mag <= 0.0)
            continue;
        const double f = k * binHz;
        const double midi = 69.0 + 12.0 * std::log2 (f / 440.0);
        const double nearest = std::round (midi);
        const double off = std::abs (midi - nearest);           // 0 = in tune, 0.5 = between notes
        const double w = std::sqrt (mag) * juce::jmax (0.0, 1.0 - 2.0 * off);
        const auto pc = (size_t) (((int) nearest % 12 + 12) % 12);
        c[pc] += w;
        if (f < 260.0)
            b[pc] += w;
    }

    double total = 0.0;
    for (auto v : c) total += v;
    if (total <= 0.0)
        return;
    for (size_t i = 0; i < 12; ++i)
        chromaSum[i] += c[i] / total;   // every frame gets an equal vote

    double bassTotal = 0.0;
    for (auto v : b) bassTotal += v;
    if (bassTotal > 0.0)
        for (size_t i = 0; i < 12; ++i)
            bassSum[i] += b[i] / bassTotal;
    ++framesAnalysed;
}

static double pearson (const double* a, const double* b)
{
    double ma = 0, mb = 0;
    for (int i = 0; i < 12; ++i) { ma += a[i]; mb += b[i]; }
    ma /= 12.0; mb /= 12.0;
    double num = 0, da = 0, db = 0;
    for (int i = 0; i < 12; ++i)
    {
        num += (a[i] - ma) * (b[i] - mb);
        da  += (a[i] - ma) * (a[i] - ma);
        db  += (b[i] - mb) * (b[i] - mb);
    }
    return (da > 0 && db > 0) ? num / std::sqrt (da * db) : 0.0;
}

KeyDetector::Result KeyDetector::getResult() const
{
    Result r;
    r.secondsAnalysed = getSecondsAnalysed();
    if (framesAnalysed == 0)
        return r;

    double chroma[12];
    double total = 0.0;
    for (size_t i = 0; i < 12; ++i) total += chromaSum[i];
    for (size_t i = 0; i < 12; ++i)
    {
        chroma[i] = chromaSum[i] / total;
        r.chroma[i] = (float) chroma[i];
    }

    double bassTotal = 0.0;
    for (auto v : bassSum) bassTotal += v;
    double bass[12] {};
    for (size_t i = 0; i < 12; ++i)
    {
        bass[i] = bassTotal > 0.0 ? bassSum[i] / bassTotal : 1.0 / 12.0;
        r.bass[i] = (float) bass[i];
    }

    std::vector<double> scores;
    for (int tonic = 0; tonic < 12; ++tonic)
        for (int m = 0; m < 2; ++m)
        {
            double rotated[12];
            for (int i = 0; i < 12; ++i)
                rotated[i] = chroma[(tonic + i) % 12];   // chroma relative to this tonic
            Candidate c;
            c.keyIndex = tonic;
            c.minor = m == 1;
            c.correlation = (float) pearson (rotated, m == 1 ? minorProfile : majorProfile);
            // Tonic bonus: how much more than average the bass sits on this tonic.
            c.score = c.correlation + (float) (0.05 * (bass[tonic] * 12.0 - 1.0));
            r.ranking.push_back (c);
        }

    std::sort (r.ranking.begin(), r.ranking.end(), [] (const Candidate& a, const Candidate& b) { return a.score > b.score; });
    r.best = r.ranking[0];
    r.runnerUp = r.ranking[1];

    const float gap = r.best.score - r.runnerUp.score;
    r.confidence = (r.best.correlation > 0.75f && gap > 0.08f) ? "High"
                 : (r.best.correlation > 0.6f && gap > 0.03f)  ? "Medium" : "Low";
    r.valid = true;
    return r;
}

} // namespace dg
