param(
    [string]$Version = "",
    [switch]$SkipTests,
    [switch]$SkipInstaller
)
$ErrorActionPreference = "Stop"
$Root = Split-Path -Parent $PSScriptRoot
Set-Location $Root
if ([string]::IsNullOrWhiteSpace($Version)) { $Version = (Get-Content VERSION -Raw).Trim() }

if (-not $SkipTests) {
    python -m pytest
    if ($LASTEXITCODE -ne 0) { throw "Tests failed; refusing to build release executables." }
}

python -c "import PyInstaller" 2>$null
if ($LASTEXITCODE -ne 0) {
    throw "PyInstaller is required. Install it in this environment with: python -m pip install '.[freeze]'"
}

python -m PyInstaller --noconfirm --clean --onefile --windowed --name Builder-UPT --paths . desktop/builder_upt.py
if ($LASTEXITCODE -ne 0) { throw "GUI executable build failed." }
python -m PyInstaller --noconfirm --clean --onefile --console --name builder-upt --paths . packaging/cli_entry.py
if ($LASTEXITCODE -ne 0) { throw "CLI executable build failed." }

if (-not $SkipInstaller) {
    $Iscc = Get-Command ISCC.exe -ErrorAction SilentlyContinue
    if (-not $Iscc) { throw "Inno Setup 6/7 was not found. Install Inno Setup or pass -SkipInstaller." }
    iscc "/DAppVersion=$Version" packaging/Builder-UPT.iss
    if ($LASTEXITCODE -ne 0) { throw "Setup.exe build failed." }
}
Write-Host "Windows release outputs are in $Root\dist"
