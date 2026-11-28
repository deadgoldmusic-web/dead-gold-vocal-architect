#pragma once

#include <JuceHeader.h>
#include "../Model/Palette.h"
#include <optional>

namespace dg
{
/** Host Mode, step 1: what does the user own?

    Scans the standard plugin folders (VST3 everywhere, AU on macOS) on a
    background thread and keeps a KnownPluginList, cached to
    <user data>/PluginCache.xml so later sessions start instantly.

    "Waves & Slate only" scans only WaveShell / Waves / Slate files (much
    faster; a full WaveShell scan exposes every Waves plugin inside it).
    A dead-man's-pedal file blacklists any plugin that crashes the scan.

    Ownership = a scanned plugin whose name matches a palette entry's
    scanNames and whose manufacturer matches the palette vendor. Only
    plugins that are installed and load are ever used: licensing is left
    entirely to the vendors' own plugins. */
class PluginInventory : public juce::ChangeBroadcaster,
                        private juce::Thread
{
public:
    explicit PluginInventory (const Palette&);
    ~PluginInventory() override;

    juce::AudioPluginFormatManager formatManager;
    juce::KnownPluginList known;

    void startScan (bool vendorFilesOnly);
    void cancelScan();
    bool isScanning() const { return isThreadRunning(); }
    float getProgress() const { return progress.load(); }
    juce::String getCurrentFile() const;
    bool hasScanResults() const { return known.getNumTypes() > 0 || scannedOnce; }

    bool isOwned (const juce::String& paletteName) const;
    /** Best installed description for a palette plugin. Prefers "Stereo"/"Mono"
        variants (WaveShell) to match `channels`. VMR modules map to Virtual Mix Rack. */
    std::optional<juce::PluginDescription> findDescription (const juce::String& paletteName, int channels) const;
    juce::StringArray getOwnedPaletteNames() const;

    static juce::File getCacheFile();

private:
    void run() override;
    bool matches (const PaletteEntry&, const juce::PluginDescription&) const;
    void loadCache();
    void saveCache();

    const Palette& palette;
    std::atomic<float> progress { 0.0f };
    juce::CriticalSection lock;
    juce::String currentFile;
    bool vendorOnly = true, scannedOnce = false;
};

} // namespace dg
