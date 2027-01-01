param(
    [switch]$Fullscreen
)

$ErrorActionPreference = "Stop"
$Root = Split-Path -Parent $PSScriptRoot
$App = Join-Path $Root "release\bin\dak-desktop.exe"
if (-not (Test-Path -LiteralPath $App -PathType Leaf)) {
    $LegacyApp = Join-Path $Root "release\bin\duckos-desktop.exe"
    if (Test-Path -LiteralPath $LegacyApp -PathType Leaf) { $App = $LegacyApp }
}

if (-not (Test-Path -LiteralPath $App -PathType Leaf)) {
    throw "Native DAK desktop is not built. Install the DAK native desktop bundle first."
}

$Arguments = @("--root", $Root)
if ($Fullscreen) { $Arguments += "--fullscreen" }
Start-Process -FilePath $App -ArgumentList $Arguments -WorkingDirectory $Root
