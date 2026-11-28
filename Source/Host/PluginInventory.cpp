#include "PluginInventory.h"
#include "../Model/TemplateLibrary.h"

namespace dg
{
PluginInventory::PluginInventory (const Palette& p)
    : juce::Thread ("DGVA plugin scan"), palette (p)
{
    formatManager.addDefaultFormats();
    loadCache();
}

PluginInventory::~PluginInventory()
{
    stopThread (10000);
}

juce::File PluginInventory::getCacheFile()
{
    return TemplateLibrary::getUserDataFolder().getChildFile ("PluginCache.xml");
}

void PluginInventory::loadCache()
{
    if (auto xml = juce::XmlDocument::parse (getCacheFile()))
    {
        known.recreateFromXml (*xml);
        scannedOnce = true;
    }
}

void PluginInventory::saveCache()
{
    getCacheFile().getParentDirectory().createDirectory();
    if (auto xml = known.createXml())
        xml->writeTo (getCacheFile());
}

juce::String PluginInventory::getCurrentFile() const
{
    const juce::ScopedLock sl (lock);
    return currentFile;
}

void PluginInventory::startScan (bool vendorFilesOnly)
{
    if (isThreadRunning())
        return;
    vendorOnly = vendorFilesOnly;
    progress = 0.0f;
    startThread();
    sendChangeMessage();
}

void PluginInventory::cancelScan()
{
    signalThreadShouldExit();
}

void PluginInventory::run()
{
    // Build the list of candidate files for every format.
    struct Job { juce::AudioPluginFormat* format; juce::String id; };
    std::vector<Job> jobs;

    juce::StringArray vendorWords { "WaveShell", "Waves", "Slate" };
    for (auto& e : palette.getEntries())
        if (e.vendor == "Slate Digital")
            for (auto& n : e.scanNames)
                vendorWords.addIfNotAlreadyThere (n);
    if (auto* extra = std::getenv ("DGVA_EXTRA_SCAN_WORDS"))   // test fixtures / custom installs
        vendorWords.addTokens (juce::String (extra), ";", "");

    for (auto* format : formatManager.getFormats())
    {
        auto paths = format->getDefaultLocationsToSearch();
        for (auto& id : format->searchPathsForPlugins (paths, true, false))
        {
            if (vendorOnly)
            {
                bool relevant = false;
                for (auto& w : vendorWords)
                    relevant |= id.containsIgnoreCase (w);
                if (! relevant)
                    continue;
            }
            jobs.push_back ({ format, id });
        }
    }

    auto pedal = TemplateLibrary::getUserDataFolder().getChildFile ("ScanInProgress.txt");
    // A pedal left over from a crashed scan: blacklist that plugin.
    if (pedal.existsAsFile())
    {
        auto crashed = pedal.loadFileAsString().trim();
        if (crashed.isNotEmpty())
            known.addToBlacklist (crashed);
    }

    for (size_t i = 0; i < jobs.size() && ! threadShouldExit(); ++i)
    {
        auto& job = jobs[i];
        {
            const juce::ScopedLock sl (lock);
            currentFile = juce::File (job.id).getFileName();
        }
        progress = (float) i / (float) juce::jmax<size_t> (1, jobs.size());
        sendChangeMessage();

        if (known.getBlacklistedFiles().contains (job.id))
            continue;

        pedal.getParentDirectory().createDirectory();
        pedal.replaceWithText (job.id);
        juce::OwnedArray<juce::PluginDescription> found;
        known.scanAndAddFile (job.id, false, found, *job.format);
        pedal.deleteFile();
    }

    scannedOnce = true;
    saveCache();
    progress = 1.0f;
    {
        const juce::ScopedLock sl (lock);
        currentFile.clear();
    }
    sendChangeMessage();
}

bool PluginInventory::matches (const PaletteEntry& e, const juce::PluginDescription& d) const
{
    // "CLA-76 Stereo" matches "CLA-76"; "Doubler2 Mono" matches "Doubler2" but "Doubler" alone
    // won't swallow "Doubler2"; "RVerb" never matches "RVox".
    bool nameOk = false;
    for (auto& sn : e.scanNames)
    {
        if (d.name.equalsIgnoreCase (sn))
            nameOk = true;
        else if (d.name.startsWithIgnoreCase (sn) && ! juce::CharacterFunctions::isLetterOrDigit (d.name[sn.length()]))
            nameOk = true;
    }
    if (! nameOk)
        return false;

    if (std::getenv ("DGVA_TEST_ANY_VENDOR") != nullptr)   // test fixtures only
        return true;
    const auto vendorWord = e.vendor.upToFirstOccurrenceOf (" ", false, false);   // "Waves" / "Slate"
    return d.manufacturerName.containsIgnoreCase (vendorWord);
}

std::optional<juce::PluginDescription> PluginInventory::findDescription (const juce::String& paletteName, int channels) const
{
    auto* e = palette.find (paletteName);
    if (e == nullptr)
        return std::nullopt;

    std::optional<juce::PluginDescription> best;
    int bestScore = -1;
    for (auto& d : known.getTypes())
    {
        if (! matches (*e, d))
            continue;
        int score = 1;
        if (d.name.equalsIgnoreCase (paletteName)) score += 4;
        if (channels >= 2 && d.name.containsIgnoreCase ("Stereo")) score += 2;
        if (channels == 1 && d.name.containsIgnoreCase ("Mono") && ! d.name.containsIgnoreCase ("Stereo")) score += 2;
        if (d.pluginFormatName == "VST3") score += 1;
        if (score > bestScore) { bestScore = score; best = d; }
    }
    return best;
}

bool PluginInventory::isOwned (const juce::String& paletteName) const
{
    return findDescription (paletteName, 2).has_value();
}

juce::StringArray PluginInventory::getOwnedPaletteNames() const
{
    juce::StringArray out;
    for (auto& e : palette.getEntries())
        if (isOwned (e.name))
            out.add (e.name);
    return out;
}

} // namespace dg
