[CmdletBinding()]
param(
    [Parameter(ValueFromRemainingArguments = $true)]
    [string[]] $LoaderArgs
)
$ErrorActionPreference = 'Stop'
$ScriptRoot = Split-Path -Parent $MyInvocation.MyCommand.Path
$Loader = Join-Path $ScriptRoot '..\scripts\duck_loader.py'
$Python = Get-Command python3 -ErrorAction SilentlyContinue
if (-not $Python) { $Python = Get-Command python -ErrorAction SilentlyContinue }
if (-not $Python) { throw 'Python 3.10+ was not found. Install Python, then retry.' }
& $Python.Source $Loader @LoaderArgs
exit $LASTEXITCODE
