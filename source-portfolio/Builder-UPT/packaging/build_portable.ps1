param(
    [string]$Source = ".",
    [string]$Output = ".\dist",
    [string]$Name = "Builder-UPT",
    [string]$Version = "1.0.0"
)
$ErrorActionPreference = "Stop"
python -m pytest
if ($LASTEXITCODE -ne 0) { throw "Tests failed; refusing to package." }
python -m builder_upt.cli package $Source --output $Output --name $Name --version $Version --platform windows --arch $env:PROCESSOR_ARCHITECTURE
if ($LASTEXITCODE -ne 0) { throw "Packaging failed." }
Write-Host "Portable package created in $Output"
