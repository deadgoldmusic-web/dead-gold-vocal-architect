#include "AnalysisService.h"

namespace dg
{
AnalysisService::AnalysisService()
{
    vocalBuf.resize (fifoSize);
    beatBuf.resize (fifoSize);
    readBuf.resize (fifoSize);
}

AnalysisService::~AnalysisService()
{
    stopTimer();
}

void AnalysisService::prepare (double sr, int maxBlock)
{
    sampleRate = sr > 0.0 ? sr : 44100.0;
    vocalScratch.assign ((size_t) juce::jmax (1, maxBlock), 0.0f);
    beatScratch.assign ((size_t) juce::jmax (1, maxBlock), 0.0f);
}

void AnalysisService::pushAudio (const float* vocal, const float* beat, int n) noexcept
{
    if (! capturing.load (std::memory_order_relaxed) || n <= 0)
        return;

    auto write = [n] (juce::AbstractFifo& fifo, std::vector<float>& buf, const float* src)
    {
        int s1, z1, s2, z2;
        fifo.prepareToWrite (n, s1, z1, s2, z2);
        if (z1 > 0) std::copy (src, src + z1, buf.begin() + s1);
        if (z2 > 0) std::copy (src + z1, src + z1 + z2, buf.begin() + s2);
        fifo.finishedWrite (z1 + z2);   // if full, the excess is dropped (analysis only)
    };

    if (vocal != nullptr)
        write (vocalFifo, vocalBuf, vocal);

    if (beat != nullptr)
    {
        float peak = 0.0f;
        for (int i = 0; i < n; ++i)
            peak = juce::jmax (peak, std::abs (beat[i]));
        if (peak > 1.0e-4f)
            beatSeen.store (true, std::memory_order_relaxed);
        write (beatFifo, beatBuf, beat);
    }
}

void AnalysisService::start (Mode m, double seconds)
{
    stopTimer();
    mode = m;
    targetSeconds = seconds;
    wallSeconds = 0.0;
    finished = false;
    keyResult.reset();
    beatResult.reset();
    vocalResult = {};
    keySource.clear();

    vocalFifo.reset();
    beatFifo.reset();
    keyVocal.reset (sampleRate);
    keyBeat.reset (sampleRate);
    specVocal.reset (sampleRate);
    specBeat.reset (sampleRate);

    beatSeen.store (false);
    capturing.store (true);
    startTimerHz (30);
    sendChangeMessage();
}

void AnalysisService::cancel()
{
    capturing.store (false);
    stopTimer();
    finished = false;
    sendChangeMessage();
}

bool AnalysisService::analyseFiles (Mode m, const juce::File& vocalFile, const juce::File& beatFile)
{
    cancel();
    juce::AudioFormatManager fm;
    fm.registerBasicFormats();

    auto feed = [&fm] (const juce::File& f, auto&& consume) -> double
    {
        if (! f.existsAsFile())
            return 0.0;
        std::unique_ptr<juce::AudioFormatReader> reader (fm.createReaderFor (f));
        if (reader == nullptr)
            return 0.0;
        const auto total = juce::jmin<juce::int64> (reader->lengthInSamples, (juce::int64) (reader->sampleRate * 240.0));
        const int chunk = 32768;
        juce::AudioBuffer<float> buf ((int) reader->numChannels, chunk);
        std::vector<float> mono ((size_t) chunk);
        for (juce::int64 pos = 0; pos < total; pos += chunk)
        {
            const int n = (int) juce::jmin<juce::int64> (chunk, total - pos);
            reader->read (&buf, 0, n, pos, true, true);
            std::fill (mono.begin(), mono.begin() + n, 0.0f);
            for (int ch = 0; ch < buf.getNumChannels(); ++ch)
                juce::FloatVectorOperations::addWithMultiply (mono.data(), buf.getReadPointer (ch), 1.0f / (float) buf.getNumChannels(), n);
            consume (mono.data(), n, reader->sampleRate, pos == 0);
        }
        return reader->sampleRate;
    };

    mode = m;
    finished = false;
    keyResult.reset();
    beatResult.reset();
    vocalResult = {};
    keySource.clear();

    const double vocalSr = feed (vocalFile, [this] (const float* d, int n, double sr, bool first)
    {
        if (first) { keyVocal.reset (sr); specVocal.reset (sr); }
        keyVocal.pushSamples (d, n);
        specVocal.pushSamples (d, n);
    });
    if (vocalSr <= 0.0)
        return false;

    const double beatSr = feed (beatFile, [this] (const float* d, int n, double sr, bool first)
    {
        if (first) { keyBeat.reset (sr); specBeat.reset (sr); }
        keyBeat.pushSamples (d, n);
        specBeat.pushSamples (d, n);
    });
    if (beatSr <= 0.0)
    {
        keyBeat.reset (sampleRate);
        specBeat.reset (sampleRate);
    }
    beatSeen.store (beatSr > 0.0);
    finish();
    return true;
}

double AnalysisService::getElapsedAudioSeconds() const
{
    return juce::jmax (keyVocal.getSecondsAnalysed(), keyBeat.getSecondsAnalysed(),
                       specVocal.getSecondsAnalysed(), specBeat.getSecondsAnalysed());
}

double AnalysisService::getProgress() const
{
    if (finished)
        return 1.0;
    return juce::jlimit (0.0, 1.0, getElapsedAudioSeconds() / targetSeconds);
}

void AnalysisService::drain()
{
    auto read = [this] (juce::AbstractFifo& fifo, std::vector<float>& buf, auto&& consume)
    {
        const int ready = fifo.getNumReady();
        if (ready <= 0)
            return;
        int s1, z1, s2, z2;
        fifo.prepareToRead (ready, s1, z1, s2, z2);
        std::copy (buf.begin() + s1, buf.begin() + s1 + z1, readBuf.begin());
        if (z2 > 0)
            std::copy (buf.begin() + s2, buf.begin() + s2 + z2, readBuf.begin() + z1);
        fifo.finishedRead (z1 + z2);
        consume (readBuf.data(), z1 + z2);
    };

    read (vocalFifo, vocalBuf, [this] (const float* d, int n)
    {
        keyVocal.pushSamples (d, n);
        if (mode == Mode::full)
            specVocal.pushSamples (d, n);
    });
    read (beatFifo, beatBuf, [this] (const float* d, int n)
    {
        keyBeat.pushSamples (d, n);
        if (mode == Mode::full)
            specBeat.pushSamples (d, n);
    });
}

void AnalysisService::timerCallback()
{
    drain();
    wallSeconds += 1.0 / 30.0;
    sendChangeMessage();   // progress updates

    // Done once enough non-silent audio was heard, or give up after 3x the target in real time.
    if (getElapsedAudioSeconds() >= targetSeconds || wallSeconds > targetSeconds * 3.0 + 5.0)
        finish();
}

void AnalysisService::finish()
{
    capturing.store (false);
    stopTimer();
    drain();

    auto beatKey = keyBeat.getResult();
    auto vocalKey = keyVocal.getResult();
    if (beatSeen.load() && beatKey.valid && beatKey.secondsAnalysed >= 4.0)
    {
        keyResult = beatKey;      // the beat carries the harmony: most reliable source
        keySource = "beat";
    }
    else if (vocalKey.valid && vocalKey.secondsAnalysed >= 3.0)
    {
        keyResult = vocalKey;
        keySource = "vocal";
    }

    if (mode == Mode::full)
    {
        vocalResult = specVocal.getResult();
        if (beatSeen.load())
        {
            auto b = specBeat.getResult();
            if (b.valid)
                beatResult = b;
        }
    }

    finished = true;
    sendChangeMessage();
}

} // namespace dg
