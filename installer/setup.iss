#define P "Kit84"
#define Ver "1.0.0"
[Setup]
AppId={{parisvalas-{#P}}
AppName={#P}
AppVersion={#Ver}
AppVerName={#P} {#Ver} by Paris Valas Audio
AppPublisher=Paris Valas Audio
AppPublisherURL=https://equalrider.com
AppSupportURL=https://equalrider.com
AppContact=hello@equalrider.com
AppCopyright=(c) 2026 Paris Valas Audio
VersionInfoVersion={#Ver}
VersionInfoDescription={#P} installer
WizardStyle=modern
DisableWelcomePage=no
WizardImageFile=brand\wizard.bmp
WizardSmallImageFile=brand\wizard-small.bmp
SetupIconFile=brand\icon.ico
UninstallDisplayIcon={uninstallexe}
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

[Messages]
WelcomeLabel1={#P} {#Ver}
WelcomeLabel2=by Paris Valas Audio%n%nThis installs the {#P} VST3 plugin and the standalone app. It is free, with no trial and no licence key.%n%nPlease close your music software before you continue.
FinishedHeadingLabel={#P} is installed
FinishedLabelNoIcons=Open your DAW, rescan your VST3 plugins and look for Paris Valas Audio.
FinishedLabel=Open your DAW, rescan your VST3 plugins and look for Paris Valas Audio. You can also run {#P} from the Start menu.
