[CmdletBinding()]
param(
    [switch]$AutoStart
)

$ErrorActionPreference = "Stop"
$bundleRoot = Split-Path -Parent $MyInvocation.MyCommand.Path
$sourceExe = Join-Path $bundleRoot "bin\dak_mora_native.exe"
if (-not (Test-Path -LiteralPath $sourceExe -PathType Leaf)) {
    throw "Native Mora executable was not found: $sourceExe"
}

$pythonCommand = Get-Command python -ErrorAction SilentlyContinue
if (-not $pythonCommand) { $pythonCommand = Get-Command py -ErrorAction SilentlyContinue }
if (-not $pythonCommand) { throw "Python 3.10+ is required for the Reaper policy runtime." }

$probeArgs = @("-c", "import sys; raise SystemExit(0 if sys.version_info >= (3,10) else 1)")
if ($pythonCommand.Name -eq "py") { $probeArgs = @("-3") + $probeArgs }
& $pythonCommand.Source @probeArgs
if ($LASTEXITCODE -ne 0) { throw "Python 3.10 or newer is required." }

$installRoot = Join-Path $env:LOCALAPPDATA "Programs\Duck Mora"
$startMenu = Join-Path ([Environment]::GetFolderPath("Programs")) "Duck Mora.lnk"
$startupLink = Join-Path ([Environment]::GetFolderPath("Startup")) "Duck Mora.lnk"

New-Item -ItemType Directory -Force -Path $installRoot | Out-Null
Get-ChildItem -LiteralPath $installRoot -Force -ErrorAction SilentlyContinue |
    Remove-Item -Recurse -Force
Copy-Item -Path (Join-Path $bundleRoot "*") -Destination $installRoot -Recurse -Force

$targetExe = Join-Path $installRoot "bin\dak_mora_native.exe"
$shell = New-Object -ComObject WScript.Shell
$shortcut = $shell.CreateShortcut($startMenu)
$shortcut.TargetPath = $targetExe
$shortcut.WorkingDirectory = Split-Path -Parent $targetExe
$shortcut.Description = "Duck Mora native desktop"
$shortcut.Save()

if ($AutoStart) {
    $startup = $shell.CreateShortcut($startupLink)
    $startup.TargetPath = $targetExe
    $startup.WorkingDirectory = Split-Path -Parent $targetExe
    $startup.Description = "Start Duck Mora at sign-in"
    $startup.Save()
}

Write-Host "Duck Mora installed to $installRoot"
Write-Host "Launch it from the Start Menu."
