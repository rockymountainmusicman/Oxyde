; Inno Setup script, built by the CI workflow (see .github/workflows/build.yml)
[Setup]
AppId={{E4B86F20-71C5-4A3D-9E18-5D2C0B7A94F6}
AppName=Oxyde
AppVersion=0.1.0
AppPublisher=uFx
DefaultDirName={autopf}\Oxyde
DisableProgramGroupPage=yes
SourceDir=..
OutputDir=installer\Output
OutputBaseFilename=Oxyde-Setup
Compression=lzma2
SolidCompression=yes
ArchitecturesAllowed=x64
ArchitecturesInstallIn64BitMode=x64
PrivilegesRequired=admin

[Types]
Name: "full"; Description: "Full installation"
Name: "custom"; Description: "Custom installation"; Flags: iscustom

[Components]
Name: "vst3"; Description: "VST3 plugin"; Types: full custom; Flags: fixed
Name: "standalone"; Description: "Standalone application"; Types: full

[Tasks]
Name: "desktopicon"; Description: "Create a desktop shortcut for the standalone app"; Components: standalone

[Files]
Source: "dist\VST3\Oxyde.vst3\*"; DestDir: "{commoncf64}\VST3\Oxyde.vst3"; Flags: recursesubdirs createallsubdirs ignoreversion; Components: vst3
Source: "dist\Standalone\Oxyde.exe"; DestDir: "{app}"; Flags: ignoreversion skipifsourcedoesntexist; Components: standalone

[Icons]
Name: "{autoprograms}\Oxyde"; Filename: "{app}\Oxyde.exe"; Components: standalone
Name: "{autodesktop}\Oxyde"; Filename: "{app}\Oxyde.exe"; Components: standalone; Tasks: desktopicon
