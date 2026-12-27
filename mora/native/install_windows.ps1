[CmdletBinding()]
param(
    [switch]$AutoStart,
    [switch]$NoCursorApply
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

$installRoot = Join-Path $env:LOCALAPPDATA "Programs\DAK Mora"
$startMenu = Join-Path ([Environment]::GetFolderPath("Programs")) "DAK Mora.lnk"
$startupLink = Join-Path ([Environment]::GetFolderPath("Startup")) "DAK Mora.lnk"

New-Item -ItemType Directory -Force -Path $installRoot | Out-Null
Get-ChildItem -LiteralPath $installRoot -Force -ErrorAction SilentlyContinue |
    Remove-Item -Recurse -Force
Copy-Item -Path (Join-Path $bundleRoot "*") -Destination $installRoot -Recurse -Force

$cursorInstaller = Join-Path $installRoot "share\duck\mora\cursors\install-windows.ps1"
if (-not (Test-Path -LiteralPath $cursorInstaller -PathType Leaf)) {
    throw "DAK Signal cursor installer is missing from the Mora bundle: $cursorInstaller"
}
if ($NoCursorApply) {
    & $cursorInstaller -NoApply
} else {
    & $cursorInstaller
}
if ($LASTEXITCODE -and $LASTEXITCODE -ne 0) {
    throw "DAK Signal cursor setup failed with exit code $LASTEXITCODE."
}

$targetExe = Join-Path $installRoot "bin\dak_mora_native.exe"
$shell = New-Object -ComObject WScript.Shell
$shortcut = $shell.CreateShortcut($startMenu)
$shortcut.TargetPath = $targetExe
$shortcut.WorkingDirectory = Split-Path -Parent $targetExe
$shortcut.Description = "DAK Mora native desktop"
$shortcut.Save()

if ($AutoStart) {
    $startup = $shell.CreateShortcut($startupLink)
    $startup.TargetPath = $targetExe
    $startup.WorkingDirectory = Split-Path -Parent $targetExe
    $startup.Description = "Start DAK Mora at sign-in"
    $startup.Save()
}

Write-Host "DAK Mora installed to $installRoot"
if ($NoCursorApply) {
    Write-Host "Cursor files are installed but the host pointer scheme was not changed."
} else {
    Write-Host "DAK Signal is active for this Windows user and is inherited by native applications."
}
Write-Host "Launch it from the Start Menu."
