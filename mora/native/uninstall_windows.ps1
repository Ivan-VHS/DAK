$ErrorActionPreference = "Stop"

$installRoot = Join-Path $env:LOCALAPPDATA "Programs\DAK Mora"
$startMenu = Join-Path ([Environment]::GetFolderPath("Programs")) "DAK Mora.lnk"
$startupLink = Join-Path ([Environment]::GetFolderPath("Startup")) "DAK Mora.lnk"
$cursorInstaller = Join-Path $installRoot "share\duck\mora\cursors\install-windows.ps1"

if (Test-Path -LiteralPath $cursorInstaller -PathType Leaf) {
    & $cursorInstaller -Uninstall
}

Remove-Item -LiteralPath $startMenu -Force -ErrorAction SilentlyContinue
Remove-Item -LiteralPath $startupLink -Force -ErrorAction SilentlyContinue
Remove-Item -LiteralPath $installRoot -Recurse -Force -ErrorAction SilentlyContinue

Write-Host "DAK Mora files removed. Previous current-user cursor settings were restored when available."
