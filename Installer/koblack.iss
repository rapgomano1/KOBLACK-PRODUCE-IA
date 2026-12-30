[Setup]
AppName=KOBLACK PRODUCE
AppVersion=0.1.0
DefaultDirName={autopf}\KOBLACK PRODUCE
OutputDir=Output
OutputBaseFilename=KOBLACK PRODUCE SETUP
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
PrivilegesRequired=admin
[Files]
Source: "..\build\Koblack_artefacts\Release\VST3\KOBLACK PRODUCE.vst3\*"; DestDir: "{commoncf64}\VST3\KOBLACK PRODUCE.vst3"; Flags: recursesubdirs ignoreversion
Source: "..\build\Koblack_artefacts\Release\Standalone\KOBLACK PRODUCE.exe"; DestDir: "{app}"; Flags: ignoreversion
[Icons]
Name: "{autoprograms}\KOBLACK PRODUCE"; Filename: "{app}\KOBLACK PRODUCE.exe"
