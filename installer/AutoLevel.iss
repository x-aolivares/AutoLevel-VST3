#define AppName "AutoLevel"
#define AppVersion "0.3.1"
#define AppPublisher "AutoLevel"
#define AppExeName "AutoLevel.vst3"

[Setup]
AppId={{C8A7A7B2-6A8A-4D6D-9B3D-5B9E2F1A1001}
AppName={#AppName}
AppVersion={#AppVersion}
AppPublisher={#AppPublisher}
DefaultDirName={commoncf}\VST3
DefaultGroupName={#AppName}
DisableDirPage=yes
DisableProgramGroupPage=yes
LicenseFile=..\LICENSE
InfoBeforeFile=..\installer\info.txt
OutputDir=..\dist
OutputBaseFilename=AutoLevel-Windows-x64-Setup
Compression=lzma
SolidCompression=yes
ArchitecturesInstallIn64BitMode=x64
PrivilegesRequired=admin
UninstallFilesDir={autopf}\AutoLevel
WizardStyle=modern

[Languages]
Name: "spanish"; MessagesFile: "compiler:Languages\Spanish.isl"
Name: "english"; MessagesFile: "compiler:Default.isl"

[Files]
Source: "..\build\AutoLevel_artefacts\Release\VST3\AutoLevel.vst3\*"; DestDir: "{commoncf}\VST3\AutoLevel.vst3"; Flags: ignoreversion recursesubdirs createallsubdirs

[Icons]
Name: "{group}\Desinstalar AutoLevel"; Filename: "{uninstallexe}"