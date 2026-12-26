$ErrorActionPreference = "Stop"

$installRoot = Join-Path $env:LOCALAPPDATA "Programs\Duck Mora"
$startMenu = Join-Path ([Environment]::GetFolderPath("Programs")) "Duck Mora.lnk"
$startupLink = Join-Path ([Environment]::GetFolderPath("Startup")) "Duck Mora.lnk"

Remove-Item -LiteralPath $startMenu -Force -ErrorAction SilentlyContinue
Remove-Item -LiteralPath $startupLink -Force -ErrorAction SilentlyContinue
Remove-Item -LiteralPath $installRoot -Recurse -Force -ErrorAction SilentlyContinue

Write-Host "Duck Mora application files removed. User settings were preserved."
