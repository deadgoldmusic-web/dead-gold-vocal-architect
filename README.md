# Dead Gold Vocal Architect

**by Dead Gold Plugins.** A vocal template generator (VST3 / AU / Standalone, AAX optional).

Pick an artist-inspired style, the song key, BPM and vocal role (Lead, Doubles, Adlibs, Harmonies/BGs). The plugin builds a full vocal chain using only Waves and Slate Digital plugins. You get the exact order, settings, BPM-synced delay times and send effects.

| Mode | Status |
|---|---|
| **A: Recipe Mode** (works on any system) | Done: 45 templates, vocal-booth UI, cards, sends, exports |
| **B: Host Mode** (scans and loads your Waves/Slate plugins) | Planned. Palette + alternative-matching data already in place. |

![Vocal booth UI](docs/preview-booth-ui.png)

## The UI
- **Booth look:** wedge-foam walls, mic + pop filter under a spotlight, ON AIR light showing the current role.
- **Style picker (top left):** click the cover to open a grid of black & white name covers (alphabetical, top-to-bottom). Drop your own PNG into the Artwork folder to replace a generated cover (it's shown in black & white too).
- **Left:** search box and genre chips (Melodic Trap, Rage, R&B, Emo-Rap, Drill, Pop-Rap, Auto-Tune Classic).
- **Centre:** one card per plugin in chain order, with every setting, an **ON/OFF** switch and a **Copy** button. Drag a card by its grip dots onto another card to reorder. Order and on/off are saved per style + role with your DAW session; **Reset order** restores the template.
- **Right:** every send bus with its plugins and settings, plus the BPM-synced delay-time table. Delay times follow the host tempo when **Sync host** is on.
- **Bottom:** Copy recipe, export TXT / JSON / PDF (exports honour your card order and on/off), templates folder, reload. *Show only plugins I own* switches on in Host Mode.
- Resizable from 1100×760 up to 2600×1700; JUCE handles high-DPI scaling.

## The Vocal Rack
Click **RACK** (top-right of the Vocal Chain panel) to see the template as a birch-ply studio rack cabinet with black rails. Each insert is a rack unit in chain order, with a jewel power lamp, amber displays of its first settings, front-panel knobs, and a VU meter on dynamics and tape units. The faceplates look like real gear of each type: a black FET compressor with ivory knobs, a silver-white leveler, a royal-blue delay, a navy tone EQ, an orange saturator, and so on. Each section starts with a perforated vent panel.

**Click a unit = open the real plugin.** You don't dial in numbers: clicking an insert opens the installed plugin with the recipe already applied. If Host Mode is off, it switches on automatically (after a one-time **Scan plugins**). The status bar shows how many settings were applied and which ones to set by ear. An amber lamp marks units that are loaded.
- **VALUES** on a unit (or right-click, then *Edit values*) opens a 500-series lunchbox: a birch-ply case where each setting is a painted module (black, blue, cream, navy, silver, orange...) sitting side by side (scroll sideways for more). Every number in a setting gets its own **vertical fader** with a scale, an amber LED readout and a tape label: "240 Hz bell, -2.5 dB, Q 1.2" becomes **FREQ** (log scale), **GAIN** (glows from 0 dB) and **Q**. Gain-reduction targets such as "3-5 dB GR" get a **GR** fader, and the full rebuilt text shows on the tape strip underneath.
  - Fixed choices (Bluey/Blacky, Compress/Limit, 4:1/8:1/12:1/20:1/All, On/Off, plate/hall/room...) are lit console switches.
  - Delay times get a **note fader** with one step per note value (1/1 at the top down to 1/128), so an edited delay still follows the BPM.
  - Release a fader to apply it; Shift-drag for fine moves. **Double-click** a fader to return it to the template value. **Aa** on a module switches it to typing. Descriptive values are scribble strips: type, then press Return.
  - In **Host Mode**, each change goes straight into the loaded plugin without reloading the chain, so an open plugin window stays open and its controls move.
  - The panel also edits the send level on send units, resets the unit to the template, switches it on or off, and copies it. Edited values show in gold everywhere, are included in exports, are saved with the session, and are kept by **Save as My Template**.
- **Fallbacks:** plugins you don't own, and send effects (which belong on your DAW's aux tracks), open the values panel instead.

![Vocal rack](docs/preview-rack.png)

![Click a unit to open the plugin](docs/preview-rack-open.png)

![Console faders](docs/preview-rack-sliders.png)

![Style dropdown](docs/preview-style-dropdown.png)

## Key detection + AI Assistant (predictive)
Both run inside the plugin: no internet, no account, and your audio never leaves your machine.

**Routing.** Put the plugin on the vocal track. For best results, also send the beat to the plugin's **sidechain input** ("Beat (Sidechain)"). Or skip the routing and analyse exported stems from a file.

**Detect Key**: *Listen live* (about 12 s of the song) or *Analyse an audio file*. It uses the beat when it's available, otherwise the vocal. It sets Key + Scale, so Waves Tune Real-Time gets the right notes, and shows the confidence and the runner-up key (usually the relative major or minor). Method: chroma (pitch-class) analysis matched to Krumhansl key profiles, plus bass-note tonic weighting. It scores 24/24 on the built-in synthetic test (`dgva_cli keytest`).

**AI Assistant**: *Listen live* (about 20 s: vocal on the input, beat on the sidechain) or *Analyse audio files* (vocal stem + optional beat stem). It measures both signals and **predicts changes to the loaded preset**:

| Prediction | Based on |
|---|---|
| Song key / Tune | key detection |
| Cleanup EQ HPF | where the voice's low end really starts |
| Low-mid cut frequency (+ depth) | where the vocal and beat both pile up (180-650 Hz) |
| Dynamic harshness band | the vocal's harshest area (2-5.5 kHz) |
| Tone EQ presence boost | where the beat leaves a pocket (1.5-6 kHz) |
| De-esser frequency | where this voice's sibilance peaks (5.5-10 kHz) |
| Compressor 1 gain reduction | the vocal's dynamic range (quiet vs loud phrases) |
| Air amount | the vocal's top end vs the beat's |
| Vocal fader trim | vocal level vs beat level |
| Reverb / delay send levels | how dense or sparse the beat is |

Each prediction shows **before -> after** with the reason. Untick anything you don't want and click **Apply selected**. Applied settings are marked **AI** on the cards, are saved with the session and are included in every export. **Reset chain** removes them. Mix notes cover advice that isn't a single setting (e.g. "dip the beat 1-2 dB at 1.6 kHz with a sidechained F6 band").

It gives you a song-specific starting point; it does not replace listening.

![Assistant](docs/preview-assistant.png)

### Test it from the command line
```bash
./build/dgva_cli_artefacts/Release/dgva_cli keytest
```
```bash
./build/dgva_cli_artefacts/Release/dgva_cli detectkey beat.wav
```
```bash
./build/dgva_cli_artefacts/Release/dgva_cli assist Resources/templates.json Resources/palette.json late-night-rnb-01 lead vocal.wav beat.wav
```

---

## Install (no build needed)

Download from the latest release:

- **Mac:** `DeadGoldVocalArchitect-macOS.pkg`. Double-click it; it installs the VST3, AU and standalone app.
- **Windows:** `DeadGoldVocalArchitect-Windows-Setup.exe`. Run it; the VST3 goes to `Common Files\VST3`.

The installers aren't code-signed yet. On Mac use **System Settings → Privacy & Security → Open Anyway**; on Windows use **More info → Run anyway**. See [docs/Install-Guide.pdf](docs/Install-Guide.pdf). The installer sources are in `installer/`.

## Build

Requirements: CMake ≥ 3.22, a C++17 compiler (Xcode 14+ on macOS, Visual Studio 2022 on Windows). JUCE 8.0.4 downloads automatically, or you can point to a local checkout.

### macOS (VST3 + AU + Standalone, universal binary)
```bash
cmake -B build -G Xcode
```
```bash
cmake --build build --config Release
```
Artefacts: `build/DeadGoldVocalArchitect_artefacts/Release/{VST3,AU,Standalone}`.
Add `-DDGVA_COPY_AFTER_BUILD=ON` to install into `~/Library/Audio/Plug-Ins` automatically.

### Windows (VST3 + Standalone)
```bash
cmake -B build -G "Visual Studio 17 2022" -A x64
```
```bash
cmake --build build --config Release
```
Artefact: `build\DeadGoldVocalArchitect_artefacts\Release\VST3\Dead Gold Vocal Architect.vst3`. Copy it to `C:\Program Files\Common Files\VST3`.

### Options
| CMake option | Default | Meaning |
|---|---|---|
| `DGVA_JUCE_DIR` | *(empty)* | Use a local JUCE checkout instead of downloading |
| `DGVA_AAX_SDK_DIR` | *(empty)* | Path to the Avid AAX SDK. Setting it enables the AAX format (needs PACE signing to load in Pro Tools) |
| `DGVA_BUILD_STANDALONE` | ON | Standalone app, handy for using Recipe Mode without a DAW |
| `DGVA_BUILD_CLI` | ON | `dgva_cli` template validator / recipe exporter |
| `DGVA_COPY_AFTER_BUILD` | OFF | Copy plugins into the system plugin folders |

> **Licensing note:** JUCE 8 is dual-licensed (AGPLv3 / commercial). A closed-source commercial release needs a JUCE commercial licence.

---

## Project layout
```
CMakeLists.txt
Resources/
  templates.json      <- factory templates (embedded in the binary)
  palette.json        <- the ONLY plugins templates may use + scan names + alternatives
schema/
  template.schema.json   <- JSON Schema for templates (use it in VS Code for autocomplete)
Source/
  Model/   VocalTemplate, TemplateLibrary (JSON loading), Palette
  Engine/  MusicTheory (key -> tune settings), DelayCalculator (BPM -> ms), RecipeBuilder
  Export/  RecipeExporter (TXT / JSON / PDF), SimplePdfWriter (no dependencies)
  UI/      DeadGoldLookAndFeel, ArtworkCache (cover art)
  PluginProcessor / PluginEditor
tests/dgva_cli.cpp       <- validate / print / export without a DAW
docs/                    <- screenshots, sample PDF
```

---

## Templates

### My Templates (save your own from the plugin)
Set a style up the way you like it, then click **+ Save as My Template** (under the style list):
- **Saved:** your card order, switched-off cards and accepted AI Assistant changes (EQ moves, send levels, fader trim), for **all 4 roles**.
- **Stays live:** delay, reverb and Tune values remain BPM/key tokens, so the template follows each new song's tempo and key.
- **Where it goes:** a normal template file, `<user Templates folder>/user-<name>.json` (marked `"userTemplate": true`, with `"basedOn"` naming the original style). You can share it or edit it by hand.
- **Finding them:** the **Mine** chip shows only your templates.
- **Managing them:** right-click one to **Rename**, **Delete** (moved to the trash) or **Show file**.
- **Updating:** while a My Template is loaded, *Save* offers **Update this template**, which writes your current changes back into it.
- **Copying a built-in style:** right-click any of the 45 and choose **Save a copy as My Template**.

Plugin-window tweaks made in Host Mode are saved with your DAW session, not in the template.

### Where they're loaded from
1. The factory `Resources/templates.json`, embedded in the plugin.
2. Every `*.json` file in your user templates folder. A template with the **same `id` overrides** the factory one; a new id adds a style.
   - macOS: `~/Library/Application Support/Dead Gold Plugins/Vocal Architect/Templates/`
   - Windows: `%APPDATA%\Dead Gold Plugins\Vocal Architect\Templates\`

Click **Templates folder** in the plugin. It copies the factory `templates.json` there (if it isn't there yet) and opens the folder. Edit it, then click **Reload**.

### Adding or editing a style
A file may contain `{ "schemaVersion": 1, "templates": [ ... ] }` or a single template object. Full schema: [`schema/template.schema.json`](schema/template.schema.json). In short:

```jsonc
{
  "id": "melodic-trap-01",              // stable, never change after release
  "displayName": "Melodic Trap Lead 01", // what the UI shows; rename freely
  "inspiredBy": "Artist Name",           // "" hides the "Inspired by" line
  "genreTags": ["Melodic Trap"],         // Melodic Trap, Rage, R&B, Emo-Rap, Drill, Pop-Rap, Auto-Tune Classic
  "vibe": "short description",
  "artwork": "melodic-trap-01.png",      // optional, see Cover art
  "accentColour": "#7B3FE4",             // colour of the generated cover
  "tune": { "speed": 10, "noteTransition": 20, "humanize": 15, "notes": "" },
  "roles": {
    "lead":    { "level": "0 dB", "pan": "C", "notes": "",
                 "tune": { "speed": 5 },              // optional per-role override
                 "chain": [ { "slot": "comp1", "vendor": "Waves", "plugin": "CLA-76",
                              "purpose": "...", "settings": { "Ratio": "4:1", "Attack": "3" } } ],
                 "sends": { "delay":  { "type": "delay",  "busName": "...", "sendLevel": "-18 dB", "purpose": "...", "chain": [ ... ] },
                            "reverb": { "type": "reverb", "busName": "...", "sendLevel": "-20 dB", "purpose": "...", "chain": [ ... ] },
                            "fx":     { "type": "fx", ... } } },
    "doubles": { ... }, "adlibs": { ... }, "bgs": { ... }
  },
  "mixTips": ["..."]
}
```

**Chain slots** (canonical order): `tune → cleanupEq → comp1 → comp2 → toneEq → saturation → deesser → air`. `saturation` is optional. `rider`, `fx` and `utility` can go anywhere (e.g. a telephone-band EQ on ad-libs).

**Tokens.** These are resolved live from the key and BPM:

| Token | Example output (A minor, 140 BPM) |
|---|---|
| `{key}` `{scale}` `{scaleNotes}` `{bpm}` | `A`, `Minor (Natural)`, `A B C D E F G`, `140` |
| `{ms:1/4}` `{ms:1/8D}` `{ms:1/16T}` | `428.6 ms`, `321.4 ms`, `71.4 ms` |
| `{s:1/2}` | `0.86 s` (e.g. reverb decay synced to a half note) |
| `{hz:1/1}` | `0.58 Hz` (LFO rate that completes one cycle per bar) |

Note values: `1/1 … 1/64`, `D` = dotted, `T` = triplet, `2/1` = two bars.

**Waves Tune Real-Time** steps get Key, Scale, Speed, Note Transition, Humanize and the scale's note list filled in automatically. Any setting you write yourself overrides the auto-filled one. For modes the tuner doesn't list (Dorian, Harmonic Minor…), the recipe says *Chromatic (custom notes)* and prints the notes to enable.

### Validate before shipping
```bash
./build/dgva_cli_artefacts/Release/dgva_cli validate Resources/templates.json Resources/palette.json
```
This checks every plugin against the palette and vendor, slot order, required slots, delay/reverb sends on every role, unknown tokens and duplicate ids.
```bash
./build/dgva_cli_artefacts/Release/dgva_cli export Resources/templates.json Resources/palette.json dark-washed-psych-01 adlibs "C#" Minor 150 out
```

### Cover art
The style dropdown shows a square cover for each template. Drop a PNG/JPG named `<id>.png` (or whatever you put in `"artwork"`) into the **Artwork** folder next to `Templates`, then click Reload. It is centre-cropped to a square. Without an image, the plugin draws a generated Dead Gold cover in the template's `accentColour`.

> Use only artwork you have the rights to. An artist's face or likeness on a commercial product needs that artist's permission. The text disclaimer covers names, not likeness.

### Commercial-release naming
Set every `inspiredBy` to `""` and give `displayName` a style name (e.g. *Melodic Trap Lead 01*). Nothing else depends on the names; ids stay the same.

---

## Mode B: Host Mode
![Host Mode](docs/preview-host-mode.png)

**1. Scan plugins** (bottom bar). *Quick scan* only opens WaveShell / Waves / Slate files (recommended; the first WaveShell scan can take a minute or two). *Full scan* checks every plugin in the standard folders (VST3 everywhere, plus AU on macOS). It runs on a background thread, and results are cached in `<user data>/PluginCache.xml`. A plugin that crashes the scanner is blacklisted on the next scan, so one bad plugin can't block scanning.

**2. Ownership.** A Waves or Slate plugin counts as owned when its name matches a `palette.json` `scanNames` entry (WaveShell plugins appear as e.g. `CLA-76 Stereo`) *and* its manufacturer matches the vendor. Each card then shows **Installed** or **Not installed. Closest you own: X**. **Only plugins I own** swaps every missing plugin (inserts and sends) for the closest owned alternative from `palette.json → alternatives`, both in the UI and in exports. The original values stay on the card as targets.

**3. HOST MODE** loads the insert chain *inside* Vocal Architect as an `AudioProcessorGraph`, in card order. Cards switched off are skipped. Sends stay as recipe cards, because they belong on DAW aux tracks.
- **Settings are applied where they can be mapped.** A recipe setting is matched to a plugin parameter by name, and its value goes through the plugin's own text-to-value conversion. It's then **read back to verify** before it counts. Descriptive values ("drive until 3-5 dB GR", "match bypass"), EQ band strings and Virtual Mix Rack module choices are listed on the card as **Set by hand**. Nothing is ever guessed.
- **Open** shows each hosted plugin's own window. Tweaks you make there are saved with the DAW session and survive reloads of the same style + role.
- **Changing the chain reloads it:** style, role, key (the Tune setting), card order or on/off. The plugin reports the chain's latency to the DAW.
- **Licensing is untouched.** Only plugins that are installed and authorised on your machine load, through the normal VST3/AU APIs.

**Testing without Waves/Slate.** `-DDGVA_BUILD_TEST_FIXTURES=ON` builds three clearly-labelled stand-in plugins (manufacturer "DGVA Test Fixture") with matching names and parameters, copied to `~/.vst3`. Run the app with these set:
```bash
export DGVA_TEST_ANY_VENDOR=1
```
```bash
export DGVA_EXTRA_SCAN_WORDS="CLA-76;CLA-2A"
```
Fixtures are never built by default and are never matched without these variables.

## Legal
Dead Gold Plugins is not affiliated with or endorsed by any artist, Waves Audio, or Slate Digital. All names are trademarks of their respective owners; names are used only to describe vocal styles.
