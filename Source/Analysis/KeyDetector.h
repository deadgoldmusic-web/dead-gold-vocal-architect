#pragma once

#include <juce_core/juce_core.h>
#include <array>
#include <vector>

namespace dg
{
/** Detects the musical key (12 tonics x major/minor) of incoming audio.

    Method: the audio is downsampled to ~11 kHz, analysed with a 4096-point
    FFT (Hann window, 50% overlap), spectral energy between 65 Hz and 2.1 kHz
    is folded into a 12-bin chroma (pitch-class) profile, and the averaged
    chroma is correlated with the Krumhansl-Kessler major/minor key profiles
    rotated to all 24 keys. A separate bass chroma (below 260 Hz) adds a
    tonic bonus, which resolves most relative major/minor confusions because
    the bass usually rests on the tonic. Silent frames are skipped.

    Not thread-safe: feed it from one thread (the plugin drains a FIFO on the
    message thread). Pure juce_core, so the CLI can test it too. */
class KeyDetector
{
public:
    struct Candidate
    {
        int keyIndex = 0;      // 0 = C ... 11 = B
        bool minor = false;
        float correlation = 0.0f;   // with the key profile
        float score = 0.0f;         // correlation + bass tonic bonus (used for ranking)
        juce::String name() const;
    };

    struct Result
    {
        bool valid = false;
        Candidate best, runnerUp;
        juce::String confidence;      // "High" / "Medium" / "Low"
        double secondsAnalysed = 0.0;
        std::vector<Candidate> ranking;   // all 24, best first
        std::array<float, 12> chroma {};  // normalised pitch-class energy
        std::array<float, 12> bass {};    // pitch classes below 260 Hz (tonic evidence)
    };

    void reset (double inputSampleRate);
    void pushSamples (const float* mono, int numSamples);

    double getSecondsAnalysed() const;   // seconds of non-silent audio
    Result getResult() const;

    static constexpr int fftOrder = 12, fftSize = 1 << fftOrder, hopSize = fftSize / 2;
    static constexpr float silenceRms = 1.0e-4f;

    /** In-place radix-2 complex FFT (size must be a power of two). Shared with SpectrumAnalyzer. */
    static void fft (std::vector<float>& re, std::vector<float>& im);

private:
    void processFrame();

    double inRate = 44100.0, workRate = 11025.0;
    int decimation = 4, decCount = 0;
    float decAcc = 0.0f;

    std::vector<float> frame;          // decimated samples awaiting analysis
    std::vector<float> window, re, im;
    std::array<double, 12> chromaSum {}, bassSum {};
    int framesAnalysed = 0;
};

} // namespace dg
