$ErrorActionPreference = 'Stop'
Set-Location (Join-Path $PSScriptRoot '..')
$answer = Read-Host 'I confirm that I reviewed the FASHN Human Parser NVIDIA SegFormer licence and my use is limited to permitted research/evaluation purposes. Type YES to continue'
if ($answer -cne 'YES') { throw 'Moi AI was not started; licence acknowledgement was not supplied.' }
python -m ai.server --host 127.0.0.1 --port 8765 --allow-research-evaluation --allow-cpu
