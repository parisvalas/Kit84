#define P "Kit84"
#define Ver "1.0.0"
[Setup]
AppId={{parisvalas-{#P}}
AppName={#P}
AppVersion={#Ver}
AppPublisher=Paris Valas Audio
DefaultDirName={commonpf64}\Paris Valas Audio\{#P}
DefaultGroupName={#P}
DisableDirPage=yes
DisableProgramGroupPage=yes
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
PrivilegesRequired=admin
OutputDir=..
OutputBaseFilename={#P}-Windows-Setup
Compression=lzma2
SolidCompression=yes
UninstallDisplayName={#P}

[Types]
Name: "full"; Description: "VST3 + Standalone"
Name: "custom"; Description: "Custom"; Flags: iscustom

[Components]
Name: "vst3"; Description: "VST3 plugin (Ableton Live etc.)"; Types: full custom; Flags: fixed
Name: "standalone"; Description: "Standalone app"; Types: full

[Files]
Source: "..\build\{#P}_artefacts\Release\VST3\{#P}.vst3\*"; DestDir: "{commoncf64}\VST3\{#P}.vst3"; Components: vst3; Flags: ignoreversion recursesubdirs createallsubdirs
Source: "..\build\{#P}_artefacts\Release\Standalone\{#P}.exe"; DestDir: "{app}"; Components: standalone; Flags: ignoreversion

[Icons]
Name: "{autoprograms}\{#P}"; Filename: "{app}\{#P}.exe"; Components: standalone

[UninstallDelete]
Type: filesandordirs; Name: "{commoncf64}\VST3\{#P}.vst3"
