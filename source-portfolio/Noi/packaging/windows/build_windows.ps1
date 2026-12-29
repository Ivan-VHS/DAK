$ErrorActionPreference = 'Stop'
$Root = (Resolve-Path (Join-Path $PSScriptRoot '../..')).Path
Set-Location $Root

Write-Host '== Noi 1.5.2 / CineCore Visual Covenant / Windows x64 ==' -ForegroundColor Cyan
$PythonLauncher = Get-Command py.exe -ErrorAction SilentlyContinue
if (-not $PythonLauncher) { throw 'Python Launcher (py.exe) is required. Install Python 3.10+ with Tcl/Tk support.' }
& py -3 -c "import sys, tkinter; assert sys.version_info >= (3,10); print(sys.version)"
if ($LASTEXITCODE -ne 0) { throw 'Python 3.10+ with Tkinter is required.' }

$FfmpegDir = $env:NOI_FFMPEG_DIR
if ($FfmpegDir) { $FfmpegDir = $FfmpegDir.Trim().Trim('"') }
if (-not $FfmpegDir -or -not (Test-Path $FfmpegDir -PathType Container)) {
    throw 'NOI_FFMPEG_DIR must point to a complete Windows FFmpeg bin directory.'
}
foreach ($required in @('ffplay.exe', 'ffmpeg.exe', 'ffprobe.exe')) {
    if (-not (Test-Path (Join-Path $FfmpegDir $required) -PathType Leaf)) {
        throw "FFmpeg runtime is missing $required. Refusing to create a broken player."
    }
}
$RuntimeDlls = @(Get-ChildItem -Path $FfmpegDir -Filter '*.dll' -File)
if ($RuntimeDlls.Count -eq 0) {
    throw 'No FFmpeg runtime DLLs were found. Supply the complete shared-runtime bin directory, not only the command-line EXEs.'
}

$Venv = Join-Path $Root '.build-venv'
if (-not (Test-Path $Venv)) { & py -3 -m venv $Venv }
$Py = Join-Path $Venv 'Scripts/python.exe'
& $Py -m pip install --upgrade pip wheel setuptools
if ($LASTEXITCODE -ne 0) { throw 'Python build tooling upgrade failed.' }
& $Py -m pip install --requirement (Join-Path $Root 'requirements-build.txt')
if ($LASTEXITCODE -ne 0) { throw 'Build dependency installation failed.' }
& $Py -m pip install --no-deps --no-build-isolation .
if ($LASTEXITCODE -ne 0) { throw 'Noi package installation failed.' }

& $Py -m noi --self-check
if ($LASTEXITCODE -ne 0) { throw 'Noi resource self-check failed.' }
& $Py (Join-Path $Root 'scripts/verify_ui_contract.py')
if ($LASTEXITCODE -ne 0) { throw 'Visual Covenant UI contract failed.' }
& $Py -m noi --release-check
if ($LASTEXITCODE -ne 0) { throw 'Noi release gate failed.' }

Remove-Item (Join-Path $Root 'build') -Recurse -Force -ErrorAction SilentlyContinue
Remove-Item (Join-Path $Root 'dist/Noi') -Recurse -Force -ErrorAction SilentlyContinue
Remove-Item (Join-Path $Root 'dist/installer') -Recurse -Force -ErrorAction SilentlyContinue
$PyInstallerArgs = @(
    '-m', 'PyInstaller', '--noconfirm', '--clean', '--windowed', '--onedir',
    '--name', 'Noi', '--paths', (Join-Path $Root 'src'), '--collect-all', 'noi',
    '--add-data', "$(Join-Path $Root 'src/noi/assets');noi/assets",
    (Join-Path $Root 'packaging/windows/entrypoint.py')
)
& $Py @PyInstallerArgs
if ($LASTEXITCODE -ne 0) { throw 'PyInstaller build failed.' }

$AppDir = Join-Path $Root 'dist/Noi'
$ExePath = Join-Path $AppDir 'Noi.exe'
if (-not (Test-Path $ExePath -PathType Leaf)) { throw 'PyInstaller did not produce dist/Noi/Noi.exe.' }
Copy-Item -Path (Join-Path $FfmpegDir '*') -Destination $AppDir -Recurse -Force
Copy-Item (Join-Path $Root 'THIRD_PARTY_NOTICES.md') $AppDir -Force
Copy-Item (Join-Path $Root 'LICENSE') $AppDir -Force
foreach ($required in @('ffplay.exe', 'ffmpeg.exe', 'ffprobe.exe')) {
    if (-not (Test-Path (Join-Path $AppDir $required) -PathType Leaf)) { throw "Packaged runtime is missing $required" }
}
$CopiedDlls = @(Get-ChildItem -Path $AppDir -Filter '*.dll' -File)
if ($CopiedDlls.Count -lt $RuntimeDlls.Count) { throw 'Not all FFmpeg runtime DLLs were copied.' }

New-Item -Path (Join-Path $Root 'dist/installer') -ItemType Directory -Force | Out-Null
$Iscc = Get-Command ISCC.exe -ErrorAction SilentlyContinue
if (-not $Iscc) {
    $ProgramFilesX86 = ${env:ProgramFiles(x86)}
    $Candidates = @()
    if ($ProgramFilesX86) { $Candidates += (Join-Path $ProgramFilesX86 'Inno Setup 6\ISCC.exe') }
    if ($env:ProgramFiles) { $Candidates += (Join-Path $env:ProgramFiles 'Inno Setup 6\ISCC.exe') }
    $Candidates = @($Candidates | Where-Object { Test-Path $_ -PathType Leaf })
    if ($Candidates.Count -gt 0) { $IsccPath = $Candidates[0] } else { $IsccPath = $null }
} else { $IsccPath = $Iscc.Source }
if ($IsccPath) {
    & $IsccPath (Join-Path $Root 'packaging/windows/Noi.iss')
    if ($LASTEXITCODE -ne 0) { throw 'Inno Setup installer compilation failed.' }
    $SetupPath = Join-Path $Root 'dist/installer/Noi-Setup-1.5.2-x64.exe'
    if (-not (Test-Path $SetupPath -PathType Leaf)) { throw 'Inno Setup did not produce the expected installer.' }
    Write-Host "Installer: $SetupPath" -ForegroundColor Green
} else {
    Write-Warning 'Inno Setup 6 not found. The standalone app folder is ready; install Inno Setup and run ISCC.exe packaging/windows/Noi.iss to create the installer.'
}

Write-Host "Application: $ExePath" -ForegroundColor Green
Write-Host "FFmpeg runtime DLLs bundled: $($CopiedDlls.Count)" -ForegroundColor Green
