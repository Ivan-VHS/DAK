$ErrorActionPreference = "Stop"
$SourceRoot = Split-Path -Parent $MyInvocation.MyCommand.Path
$InstallRoot = Join-Path $env:LOCALAPPDATA "Programs\DAK Shell"
$RequiredFiles = @(
    "dak-desktop.exe",
    "mora\apps.json",
    "catalogs\native-launchers.v1.json",
    "federation\mora-workbenches.v1.json",
    "design-system\mora\mora-native.qss",
    "design-system\dak-shell\qt\sovereign-dark.qss",
    "design-system\dak-shell\qt\plasma-night.qss",
    "design-system\dak-shell\qt\crimson-alert.qss"
)

foreach ($RelativePath in $RequiredFiles) {
    $Candidate = Join-Path $SourceRoot $RelativePath
    if (-not (Test-Path -LiteralPath $Candidate -PathType Leaf)) {
        throw "DAK Shell package is incomplete: $RelativePath"
    }
}

New-Item -ItemType Directory -Force -Path $InstallRoot | Out-Null
Get-ChildItem -LiteralPath $SourceRoot -Force | ForEach-Object {
    Copy-Item -LiteralPath $_.FullName -Destination $InstallRoot -Recurse -Force
}

$Programs = Join-Path $env:APPDATA "Microsoft\Windows\Start Menu\Programs"
New-Item -ItemType Directory -Force -Path $Programs | Out-Null
$ShortcutPath = Join-Path $Programs "DAK Shell.lnk"
$Shell = New-Object -ComObject WScript.Shell
$Shortcut = $Shell.CreateShortcut($ShortcutPath)
$Shortcut.TargetPath = Join-Path $InstallRoot "dak-desktop.exe"
$Shortcut.WorkingDirectory = $InstallRoot
$Shortcut.Description = "DAK Mora desktop companion"
$Shortcut.Save()

Write-Host "DAK Shell installed for the current Windows user."
Write-Host "Start Menu shortcut: $ShortcutPath"
Write-Host "No administrator rights or Explorer replacement were used."
Write-Host "Theme selector: set DAK_SHELL_THEME to sovereign-dark, plasma-night or crimson-alert before launch."