#ifndef AppVersion
  #define AppVersion "1.0.0"
#endif
#define AppName "Builder-UPT"
#define AppPublisher "Builder-UPT"
#define AppExeName "Builder-UPT.exe"

[Setup]
AppId={{D7F5C8A4-68B9-4E13-9E4C-5D63D29A7B10}
AppName={#AppName}
AppVersion={#AppVersion}
AppPublisher={#AppPublisher}
DefaultDirName={localappdata}\Programs\Builder-UPT
DefaultGroupName={#AppName}
PrivilegesRequired=lowest
ArchitecturesAllowed=x64
ArchitecturesInstallIn64BitMode=x64
OutputDir=dist
OutputBaseFilename=Builder-UPT-Setup-{#AppVersion}
Compression=lzma2
SolidCompression=yes
WizardStyle=modern
UninstallDisplayIcon={app}\{#AppExeName}

[Files]
Source: "dist\Builder-UPT.exe"; DestDir: "{app}"; Flags: ignoreversion
Source: "dist\builder-upt.exe"; DestDir: "{app}"; Flags: ignoreversion

[Icons]
Name: "{group}\Builder-UPT"; Filename: "{app}\{#AppExeName}"
Name: "{autodesktop}\Builder-UPT"; Filename: "{app}\{#AppExeName}"; Tasks: desktopicon

[Tasks]
Name: "desktopicon"; Description: "Create a desktop shortcut"; GroupDescription: "Additional icons:"

[Run]
Filename: "{app}\{#AppExeName}"; Description: "Launch Builder-UPT"; Flags: postinstall nowait skipifsilent
