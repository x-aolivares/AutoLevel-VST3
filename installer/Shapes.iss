; Shapes — bundle de plugins (componente: AutoLevel)
; La versión es la de AutoLevel (componente), definida en plugins/AutoLevel/CMakeLists.txt.
; En CI se puede inyectar con: ISCC /DAppVersion=X.Y.Z installer\Shapes.iss
#ifndef AppVersion
  #define AppVersion "0.6.0"
#endif
#define AppName "Shapes"
#define AppPublisher "Shapes"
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
OutputBaseFilename=Shapes-Setup-{#AppVersion}
Compression=lzma
SolidCompression=yes
ArchitecturesInstallIn64BitMode=x64
PrivilegesRequired=admin
UninstallFilesDir={autopf}\Shapes
WizardStyle=modern

[Languages]
Name: "spanish"; MessagesFile: "compiler:Languages\Spanish.isl"
Name: "english"; MessagesFile: "compiler:Default.isl"

[Types]
Name: "full"; Description: "Shapes (completo)"

[Components]
Name: "autolevel"; Description: "AutoLevel — plugin VST3"; Types: full; Flags: fixed

[Files]
Source: "..\build\AutoLevel_artefacts\Release\VST3\AutoLevel.vst3\*"; DestDir: "{commoncf}\VST3\AutoLevel.vst3"; Components: autolevel; Flags: ignoreversion recursesubdirs createallsubdirs

[Icons]
Name: "{group}\Desinstalar Shapes"; Filename: "{uninstallexe}"
