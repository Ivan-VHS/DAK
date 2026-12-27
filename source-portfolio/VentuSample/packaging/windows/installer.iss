#define ProductName "VentuSample"
#ifndef AppVersion
  #define AppVersion "0.0.0"
#endif
#ifndef OutputDir
  #define OutputDir "dist\installer"
#endif
#ifndef AppSourceDir
  #define AppSourceDir "package"
#endif
#ifndef MainExecutable
  #define MainExecutable "VentuSample.exe"
#endif

[Setup]
AppId={{C4D2A4F3-9D18-4B19-B6D2-118B42E1A104}}
AppName={#ProductName}
AppVersion={#AppVersion}
AppPublisher=Ivan-VHS
DefaultDirName={localappdata}\Programs\Ivan-VHS\{#ProductName}
DefaultGroupName={#ProductName}
DisableProgramGroupPage=yes
PrivilegesRequired=lowest
ArchitecturesInstallIn64BitMode=x64compatible
OutputDir={#OutputDir}
OutputBaseFilename={#ProductName}-Setup-{#AppVersion}-windows-x64
Compression=lzma2
SolidCompression=yes
WizardStyle=modern
UninstallDisplayIcon={app}\{#MainExecutable}
CloseApplications=yes
RestartApplications=no

[Tasks]
Name: "desktopicon"; Description: "Create a desktop shortcut"; GroupDescription: "Additional shortcuts:"; Flags: unchecked

[Files]
Source: "{#AppSourceDir}\*"; DestDir: "{app}"; Flags: ignoreversion recursesubdirs createallsubdirs

[Icons]
Name: "{autoprograms}\{#ProductName}"; Filename: "{app}\{#MainExecutable}"
Name: "{autodesktop}\{#ProductName}"; Filename: "{app}\{#MainExecutable}"; Tasks: desktopicon

[Run]
Filename: "{app}\{#MainExecutable}"; Description: "Launch {#ProductName}"; Flags: postinstall nowait skipifsilent unchecked
