$ErrorActionPreference = "Stop"
$Here = Split-Path -Parent $MyInvocation.MyCommand.Path
Set-Location $Here

python -m venv .venv
$Python = Join-Path $Here ".venv\Scripts\python.exe"
$PyInstaller = Join-Path $Here ".venv\Scripts\pyinstaller.exe"
& $Python -m pip install --upgrade pip
& $Python -m pip install -r requirements.txt

$BuildArgs = @(
  "--noconfirm",
  "--clean",
  "--windowed",
  "--name", "DAK-ANTHEM-Installer",
  "--add-data", "devices.v1.json;.",
  "--add-data", "trusted-keys.v1.json;.",
  "--hidden-import", "cryptography.hazmat.primitives.asymmetric.ed25519",
  "launcher.py"
)
& $PyInstaller @BuildArgs

Write-Host "Build output: $Here\dist\DAK-ANTHEM-Installer\DAK-ANTHEM-Installer.exe"
Write-Host "This is not a production installer until a release key, signed bundle and qualified device profile are published."
