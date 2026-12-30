; Windows installer for Dead Gold Vocal Architect (Inno Setup 6).
; Built by CI:  ISCC /DAppVersion=1.0.1 /DBuildDir=<...\Release> /DOutDir=<dir> DeadGoldVocalArchitect.iss

#ifndef AppVersion
  #define AppVersion "1.0.0"
#endif
#ifndef BuildDir
  #define BuildDir "..\..\build\DeadGoldVocalArchitect_artefacts\Release"
#endif
#ifndef OutDir
  #define OutDir "..\..\dist"
#endif

#define AppName "Dead Gold Vocal Architect"
#define Publisher "Dead Gold Plugins"
#define PluginBundle "Dead Gold Vocal Architect.vst3"

[Setup]
AppId={{6F3B2D1E-8A4C-4E7B-9D2F-5C1A0B7E3D42}
AppName={#AppName}
AppVersion={#AppVersion}
AppVerName={#AppName} {#AppVersion}
AppPublisher={#Publisher}
DefaultDirName={autopf}\{#Publisher}\Vocal Architect
DefaultGroupName={#Publisher}
DisableProgramGroupPage=yes
DisableDirPage=yes
OutputDir={#OutDir}
OutputBaseFilename=DeadGoldVocalArchitect-Windows-Setup
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
PrivilegesRequired=admin
WizardStyle=modern
Compression=lzma2
SolidCompression=yes
UninstallDisplayName={#AppName}
CloseApplications=yes

[Types]
Name: "full"; Description: "Full installation (VST3 plug-in + standalone app)"
Name: "custom"; Description: "Custom installation"; Flags: iscustom

[Components]
Name: "vst3"; Description: "VST3 plug-in (installs to Common Files\VST3)"; Types: full custom
Name: "app"; Description: "Standalone app"; Types: full

[Tasks]
Name: "desktopicon"; Description: "Create a desktop shortcut for the standalone app"; Components: app; Flags: unchecked

[InstallDelete]
; replace any older copy of the plug-in cleanly
Type: filesandordirs; Name: "{commoncf64}\VST3\{#PluginBundle}"; Components: vst3

[Files]
Source: "{#BuildDir}\VST3\{#PluginBundle}\*"; DestDir: "{commoncf64}\VST3\{#PluginBundle}"; Components: vst3; Flags: ignoreversion recursesubdirs createallsubdirs
Source: "{#BuildDir}\Standalone\{#AppName}.exe"; DestDir: "{app}"; Components: app; Flags: ignoreversion

[Icons]
Name: "{autoprograms}\{#AppName}"; Filename: "{app}\{#AppName}.exe"; Components: app
Name: "{autodesktop}\{#AppName}"; Filename: "{app}\{#AppName}.exe"; Tasks: desktopicon

[Run]
Filename: "{app}\{#AppName}.exe"; Description: "Open the standalone app now"; Components: app; Flags: postinstall nowait skipifsilent unchecked

[UninstallDelete]
Type: filesandordirs; Name: "{commoncf64}\VST3\{#PluginBundle}"

[Messages]
FinishedLabel=Setup has installed [name] on your computer.%n%nOpen your DAW and rescan plug-ins. You'll find it under Dead Gold Plugins > Dead Gold Vocal Architect. For Host Mode, click Scan plugins once inside the plug-in.
