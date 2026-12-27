[CmdletBinding()]
param([switch]$Apply,[switch]$NoApply,[switch]$Uninstall)
$ErrorActionPreference='Stop'
$root=Split-Path -Parent $MyInvocation.MyCommand.Path
$assets=Join-Path $root 'dist\windows'
$target=Join-Path $env:LOCALAPPDATA 'DAK\Cursors\DAK-Signal'
$backup=Join-Path $env:APPDATA 'DAK\cursor-theme-backup.json'
$key='HKCU:\Control Panel\Cursors'
if($Uninstall){
  if(Test-Path -LiteralPath $backup){
    $saved=Get-Content -LiteralPath $backup -Raw | ConvertFrom-Json
    New-Item -Path $key -Force | Out-Null
    foreach($p in $saved.PSObject.Properties){
      if($null -eq $p.Value){Remove-ItemProperty -Path $key -Name $p.Name -ErrorAction SilentlyContinue}
      else{Set-ItemProperty -Path $key -Name $p.Name -Value ([string]$p.Value)}
    }
    Add-Type -TypeDefinition 'using System; using System.Runtime.InteropServices; public static class DakCursorRefresh { [DllImport("user32.dll")] public static extern bool SystemParametersInfo(uint a,uint b,IntPtr c,uint d); }' -ErrorAction SilentlyContinue
    [void][DakCursorRefresh]::SystemParametersInfo(0x0057,0,[IntPtr]::Zero,3)
    Remove-Item -LiteralPath $backup -Force
  }
  if(Test-Path -LiteralPath $target){Remove-Item -LiteralPath $target -Recurse -Force}
  Write-Host 'Removed DAK Signal; current-user settings restored when saved.'; exit 0
}
if(-not(Test-Path -LiteralPath $assets -PathType Container)){throw 'Build cursor assets first: python tools\build_theme.py'}
New-Item -ItemType Directory -Path $target -Force | Out-Null
Copy-Item -Path (Join-Path $assets '*') -Destination $target -Recurse -Force
Write-Host "Cursor assets copied to $target"
if($NoApply){Write-Host 'Cursor files copied. The host cursor scheme was left unchanged.'; exit 0}
if(Test-Path -LiteralPath $backup){
  $currentArrow = (Get-ItemProperty -Path $key -Name Arrow -ErrorAction SilentlyContinue).Arrow
  if($currentArrow -and $currentArrow.StartsWith($target,[StringComparison]::OrdinalIgnoreCase)){
    Write-Host 'DAK Signal is already the active Windows cursor scheme; updated assets are in place.'
    exit 0
  }
  throw "Backup exists at $backup and another cursor scheme is active. Run -Uninstall before applying again."
}
$roles=[ordered]@{
 Arrow='default.cur'; Help='help.cur'; AppStarting='working.ani'; Wait='busy.ani'; Crosshair='precision.cur'
 IBeam='text.cur'; NWPen='handwriting.cur'; No='unavailable.cur'; SizeNS='resize-vertical.cur'
 SizeWE='resize-horizontal.cur'; SizeNWSE='resize-diag-1.cur'; SizeNESW='resize-diag-2.cur'
 SizeAll='move.cur'; UpArrow='alt-select.cur'; Pin='alt-select.cur'; Hand='link-select.cur'; Person='special.cur'
}
New-Item -ItemType Directory -Path (Split-Path -Parent $backup) -Force | Out-Null
$old=[ordered]@{}
$current=if(Test-Path -LiteralPath $key){Get-ItemProperty -Path $key}else{$null}
foreach($name in $roles.Keys){
  $prop=if($null -ne $current){$current.PSObject.Properties[$name]}else{$null}
  $old[$name]=if($null -ne $prop){[string]$prop.Value}else{$null}
}
$scheme=if($null -ne $current){$current.PSObject.Properties['Scheme Source']}else{$null}
$old['Scheme Source']=if($null -ne $scheme){[string]$scheme.Value}else{$null}
$old | ConvertTo-Json -Depth 4 | Set-Content -LiteralPath $backup -Encoding UTF8
New-Item -Path $key -Force | Out-Null
foreach($role in $roles.GetEnumerator()){
  $path=Join-Path $target $role.Value
  if(-not(Test-Path -LiteralPath $path -PathType Leaf)){throw "Missing cursor file: $path"}
  New-ItemProperty -Path $key -Name $role.Key -PropertyType String -Value $path -Force | Out-Null
}
New-ItemProperty -Path $key -Name 'Scheme Source' -PropertyType DWord -Value 1 -Force | Out-Null
Add-Type -TypeDefinition 'using System; using System.Runtime.InteropServices; public static class DakCursorRefresh { [DllImport("user32.dll")] public static extern bool SystemParametersInfo(uint a,uint b,IntPtr c,uint d); }' -ErrorAction SilentlyContinue
if(-not [DakCursorRefresh]::SystemParametersInfo(0x0057,0,[IntPtr]::Zero,3)){throw 'Cursor values written but Windows did not refresh; sign out/in.'}
Write-Host 'DAK Signal is active for this Windows user. Run -Uninstall to roll back.'
