#pragma once

#include <JuceHeader.h>
#include "KeyDetector.h"
#include "SpectrumAnalyzer.h"
#include <optional>

namespace dg
{
/** Captures the vocal (main input) and the beat (sidechain input) while the
    song plays, and analyses them on the message thread.

    Audio thread: pushAudio() only copies samples into lock-free FIFOs, and
    only while a capture is running. The plugin's audio output is never
    touched. Message thread: a timer drains the FIFOs into the key detectors
    and spectrum analyzers and broadcasts a change when the capture finishes. */
class AnalysisService : public juce::ChangeBroadcaster,
                        private juce::Timer
{
public:
    enum class Mode { keyOnly, full };

    AnalysisService();
    ~AnalysisService() override;

    void prepare (double sampleRate, int maxBlockSize);

    /** Audio thread. `beat` may be nullptr (no sidechain). */
    void pushAudio (const float* vocal, const float* beat, int numSamples) noexcept;

    /** Message thread. */
    void start (Mode, double secondsOfAudio);
    void cancel();

    /** Offline alternative to a live capture: analyse a vocal stem and an
        optional beat stem (wav/aiff/flac/mp3 where supported). Synchronous;
        reads at most the first 4 minutes. Returns false if the vocal can't be read. */
    bool analyseFiles (Mode, const juce::File& vocal, const juce::File& beat);
    bool isCapturing() const { return capturing.load(); }
    bool isFinished() const { return finished; }
    Mode getMode() const { return mode; }
    double getProgress() const;      // 0..1
    double getElapsedAudioSeconds() const;

    // Results (valid after a finished capture)
    std::optional<KeyDetector::Result> keyResult;
    juce::String keySource;          // "beat" / "vocal"
    SpectrumAnalyzer::Result vocalResult;
    std::optional<SpectrumAnalyzer::Result> beatResult;

    /** Scratch buffers the processor uses to downmix to mono without allocating. */
    std::vector<float> vocalScratch, beatScratch;

private:
    void timerCallback() override;
    void drain();
    void finish();

    static constexpr int fifoSize = 1 << 18;
    juce::AbstractFifo vocalFifo { fifoSize }, beatFifo { fifoSize };
    std::vector<float> vocalBuf, beatBuf, readBuf;
    std::atomic<bool> capturing { false }, beatSeen { false };

    KeyDetector keyVocal, keyBeat;
    SpectrumAnalyzer specVocal, specBeat;
    double sampleRate = 44100.0, targetSeconds = 20.0, wallSeconds = 0.0;
    Mode mode = Mode::full;
    bool finished = false;
};

} // namespace dg
