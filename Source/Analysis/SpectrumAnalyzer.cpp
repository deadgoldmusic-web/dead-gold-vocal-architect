#include "SpectrumAnalyzer.h"
#include "KeyDetector.h"

namespace dg
{
static float toDb (double p) { return (float) (10.0 * std::log10 (juce::jmax (1.0e-20, p))); }

float SpectrumAnalyzer::Result::relativeDb (size_t band) const
{
    double mean = 0.0;
    for (auto d : bandDb) mean += d;
    mean /= (double) juce::jmax<size_t> (1, bandDb.size());
    return band < bandDb.size() ? bandDb[band] - (float) mean : 0.0f;
}

float SpectrumAnalyzer::Result::rangeDb (float loHz, float hiHz) const
{
    double sum = 0.0;
    int n = 0;
    for (size_t i = 0; i < bandHz.size(); ++i)
        if (bandHz[i] >= loHz && bandHz[i] <= hiHz)
        {
            sum += relativeDb (i);
            ++n;
        }
    return n > 0 ? (float) (sum / n) : 0.0f;
}

int SpectrumAnalyzer::Result::bandIndexFor (float hz) const
{
    int best = 0;
    for (size_t i = 0; i < bandHz.size(); ++i)
        if (std::abs (std::log2 (bandHz[i] / hz)) < std::abs (std::log2 (bandHz[(size_t) best] / hz)))
            best = (int) i;
    return best;
}

void SpectrumAnalyzer::reset (double sr)
{
    sampleRate = sr > 0.0 ? sr : 44100.0;
    frame.clear();
    frame.reserve (fftSize * 2);
    window.resize (fftSize);
    for (int i = 0; i < fftSize; ++i)
        window[(size_t) i] = 0.5f - 0.5f * std::cos (juce::MathConstants<float>::twoPi * (float) i / (float) (fftSize - 1));
    re.assign (fftSize, 0.0f);
    im.assign (fftSize, 0.0f);

    centres.clear();
    bandBins.clear();
    const double binHz = sampleRate / fftSize;
    for (double f = 50.0; f <= 16000.0 && f < sampleRate * 0.45; f *= std::pow (2.0, 1.0 / 3.0))
    {
        auto lo = juce::jmax (1, (int) std::floor (f * std::pow (2.0, -1.0 / 6.0) / binHz));
        auto hi = juce::jmax (lo, (int) std::ceil (f * std::pow (2.0, 1.0 / 6.0) / binHz));
        centres.push_back ((float) f);
        bandBins.emplace_back (lo, juce::jmin (hi, fftSize / 2 - 1));
    }
    bandPower.assign (centres.size(), 0.0);
    frameDb.clear();
    sumSquares = 0.0;
    sampleCount = 0;
    frames = 0;
}

void SpectrumAnalyzer::pushSamples (const float* x, int n)
{
    if (window.empty())
        reset (sampleRate);
    for (int i = 0; i < n; ++i)
    {
        frame.push_back (x[i]);
        if ((int) frame.size() >= fftSize)
        {
            processFrame();
            frame.erase (frame.begin(), frame.begin() + hopSize);
        }
    }
}

double SpectrumAnalyzer::getSecondsAnalysed() const
{
    return frames * (double) hopSize / sampleRate;
}

void SpectrumAnalyzer::processFrame()
{
    double e = 0.0;
    for (int i = 0; i < fftSize; ++i)
        e += (double) frame[(size_t) i] * frame[(size_t) i];
    const double rms = std::sqrt (e / fftSize);
    if (rms < silenceRms)
        return;

    // only the new half of the frame counts towards the overall level
    for (int i = fftSize - hopSize; i < fftSize; ++i)
        sumSquares += (double) frame[(size_t) i] * frame[(size_t) i];
    sampleCount += hopSize;
    frameDb.push_back (toDb (rms * rms));

    for (int i = 0; i < fftSize; ++i)
    {
        re[(size_t) i] = frame[(size_t) i] * window[(size_t) i];
        im[(size_t) i] = 0.0f;
    }
    KeyDetector::fft (re, im);

    for (size_t b = 0; b < bandBins.size(); ++b)
    {
        double p = 0.0;
        for (int k = bandBins[b].first; k <= bandBins[b].second; ++k)
            p += (double) re[(size_t) k] * re[(size_t) k] + (double) im[(size_t) k] * im[(size_t) k];
        bandPower[b] += p / (bandBins[b].second - bandBins[b].first + 1);
    }
    ++frames;
}

SpectrumAnalyzer::Result SpectrumAnalyzer::getResult() const
{
    Result r;
    r.seconds = getSecondsAnalysed();
    if (frames == 0)
        return r;

    r.bandHz = centres;
    for (auto p : bandPower)
        r.bandDb.push_back (toDb (p / frames));

    r.rmsDb = toDb (sumSquares / (double) juce::jmax<juce::int64> (1, sampleCount));

    auto sorted = frameDb;
    std::sort (sorted.begin(), sorted.end());
    auto pct = [&sorted] (double q) { return sorted[(size_t) juce::jlimit (0, (int) sorted.size() - 1, (int) (q * (double) (sorted.size() - 1)))]; };
    r.dynamicRangeDb = pct (0.95) - pct (0.10);
    r.valid = true;
    return r;
}

} // namespace dg
