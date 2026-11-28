#pragma once

#include <juce_core/juce_core.h>
#include <vector>

namespace dg
{
/** Long-term spectrum + dynamics of a signal (the vocal or the beat).

    1/3-octave bands from 50 Hz to 16 kHz, averaged over non-silent frames
    (4096-point FFT, Hann, 50% overlap). Also reports the overall RMS level
    and the dynamic range of the frame loudness (95th - 10th percentile),
    which is what the assistant uses to judge how hard to compress. */
class SpectrumAnalyzer
{
public:
    struct Result
    {
        bool valid = false;
        std::vector<float> bandHz;     // band centre frequencies
        std::vector<float> bandDb;     // average power per band (dB, relative)
        float rmsDb = -100.0f;         // overall level of non-silent frames (dBFS)
        float dynamicRangeDb = 0.0f;   // p95 - p10 of frame loudness
        double seconds = 0.0;

        /** Band level relative to the average of all bands (dB). */
        float relativeDb (size_t band) const;
        /** Average relative level between two frequencies (dB). */
        float rangeDb (float loHz, float hiHz) const;
        int bandIndexFor (float hz) const;
    };

    void reset (double sampleRate);
    void pushSamples (const float* mono, int numSamples);
    Result getResult() const;
    double getSecondsAnalysed() const;

    static constexpr int fftSize = 4096, hopSize = 2048;
    static constexpr float silenceRms = 3.0e-4f;

private:
    void processFrame();

    double sampleRate = 44100.0;
    std::vector<float> frame, window, re, im, centres;
    std::vector<std::pair<int, int>> bandBins;   // [first, last] FFT bin per band
    std::vector<double> bandPower;
    std::vector<float> frameDb;
    double sumSquares = 0.0;
    juce::int64 sampleCount = 0;
    int frames = 0;
};

} // namespace dg
