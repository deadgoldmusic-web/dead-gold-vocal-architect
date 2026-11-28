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

![Style dropdown](docs/preview-style-dropdown.png)

---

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

## Mode B: Host Mode (how scanning will work)
*Planned for the last phase; the data it needs is already in place.*

1. `juce::AudioPluginFormatManager` + `KnownPluginList` scan the standard VST3 (and AU on macOS) folders on a background thread. Results are cached to `…/Vocal Architect/PluginCache.xml`, so later launches are instant.
2. Each `palette.json` entry has `scanNames`. Waves plugins show up inside **WaveShell** as e.g. `CLA-76 Mono`; Slate FG modules live inside **Virtual Mix Rack**. Matching is by substring on the plugin name + manufacturer.
3. *Show only plugins I own* filters each card. Missing plugins get a **closest owned alternative** from `palette.json → alternatives[slot]` (e.g. no CLA-76 → FG-116 → FG-Stress → Renaissance Compressor…).
4. The chain is built in an `AudioProcessorGraph` inside the plugin. Parameters are set by name where the vendor exposes them to the host; anything that can't be mapped stays on the recipe card for you to set by hand.
5. Licensing is never bypassed: the plugin only loads what is installed and authorised on your machine, through the normal plugin APIs.

---

## Legal
Dead Gold Plugins is not affiliated with or endorsed by any artist, Waves Audio, or Slate Digital. All names are trademarks of their respective owners; names are used only to describe vocal styles.
