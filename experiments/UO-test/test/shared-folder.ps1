# Uses the installers of both games in one folder: every order of installing and removing them, with settings files and
# a stand-in for the Windows compatibility setting. Starts no game program, does not touch the registry.
# Usage: shared-folder.ps1 -Stock <folder with the original uo_*.dll> -StockCod1 <folder with the original cgamex86.dll and uix86.dll>
#   -Work <empty scratch folder> [-Build1 <older UO installer>] [-Cod1Build1 <older COD1 installer>]
param([Parameter(Mandatory)][string]$Stock, [Parameter(Mandatory)][string]$StockCod1, [Parameter(Mandatory)][string]$Work, [string]$Build1, [string]$Cod1Build1)
$ErrorActionPreference = 'Stop'
if (Test-Path $Work) { Remove-Item $Work -Recurse -Force }; New-Item -ItemType Directory $Work, "$Work\Main", "$Work\uo" | Out-Null; $Work = (Resolve-Path $Work).Path
Copy-Item "$PSScriptRoot\..\bin\UO-Ultrawide-patcher.exe", "$PSScriptRoot\..\..\COD1-test\bin\COD1-Ultrawide-patcher.exe" $Work
$flags = [Reflection.BindingFlags]'NonPublic,Static,Public'
$layers = @{}
$games = @{
  U = @{ dll = 'uo_cgamex86.dll', 'uo_uix86.dll'; from = $Stock; cfg = 'uo\uoconfig.cfg'; exe = 'UO-Ultrawide-patcher.exe'; old = $Build1; game = 'CoDUOSP.exe'; rec = 'COD-Ultrawide-UO.settings' }
  C = @{ dll = 'cgamex86.dll', 'uix86.dll'; from = $StockCod1; cfg = 'Main\config.cfg'; exe = 'COD1-Ultrawide-patcher.exe'; old = $Cod1Build1; game = 'CoDSP.exe'; rec = 'COD-Ultrawide-COD1.settings' } }
foreach ($g in $games.Values) {
  $a = [Reflection.Assembly]::LoadFile("$Work\$($g.exe)"); $g.type = $a.GetType('Game')
  $all = @($a.GetType('Settings'))
  if ($g.old) { Copy-Item $g.old "$Work\old-$($g.exe)"; $b = [Reflection.Assembly]::LoadFile("$Work\old-$($g.exe)"); $g.oldtype = $b.GetType('Game'); $all += $b.GetType('Settings') }   # build 1 has no Settings
  foreach ($s in $all | Where-Object { $_ }) {
  $s.GetField('ReadLayer', $flags).SetValue($null, [Func[string, string]] { param($e) if ($layers.ContainsKey($e)) { $layers[$e] } else { [NullString]::Value } })
  $s.GetField('WriteLayer', $flags).SetValue($null, [Action[string, string]] { param($e, $v) if ([string]::IsNullOrEmpty($v)) { $layers.Remove($e) } else { $layers[$e] = $v } })
  $s.GetField('ScalingInUse', $flags).SetValue($null, [Func[bool]] { $true }) }
}
function Detect($g) { $g.type.GetMethod('Detect', $flags).Invoke($null, @()) }
function Change($g, $to) { $from = Detect $g; $g.type.GetMethod('Change', $flags).Invoke($null, @([int]$from, [int]$to, $false)) | Out-Null }
function OldInstall($g) { $g.oldtype.GetMethod('Detect', $flags).Invoke($null, @()) | Out-Null; $m = $g.oldtype.GetMethod('Change', $flags); $m.Invoke($null, @([int]-1, [int]8, $false)[0..($m.GetParameters().Count - 1)]) | Out-Null }
# Everything that belongs to one game: files, backups, settings, record, Windows setting.
function Look($g) { (($g.dll + ($g.dll | ForEach-Object { "$_.bak" }) + $g.cfg + "$($g.cfg).before-ultrawide" + $g.rec) | ForEach-Object { if (Test-Path "$Work\$_") { (Get-FileHash "$Work\$_").Hash } else { '-' } }) -join ',' ; "$($layers["$Work\$($g.game)"])" }
function Live($g) { (($g.dll + $g.cfg + $g.rec) | ForEach-Object { if (Test-Path "$Work\$_") { (Get-FileHash "$Work\$_").Hash } else { '-' } }) -join ',' ; "$($layers["$Work\$($g.game)"])" }
$mp = 'Main\config_mp.cfg', 'uo\uoconfig_mp.cfg', 'Main\cgame_mp_x86.dll', 'uo\uo_ui_mp_x86.dll'
function Fresh {
  Get-ChildItem $Work -Recurse -File | Where-Object { $_.Extension -ne '.exe' } | Remove-Item -Force; $layers.Clear()
  foreach ($g in $games.Values) { foreach ($d in $g.dll) { Copy-Item "$($g.from)\$d" $Work }
    [IO.File]::WriteAllText("$Work\$($g.cfg)", "unbindall`nbind W `"+forward`"`nseta r_customheight `"1024`"`nseta r_customwidth `"1600`"`nseta r_fullscreen `"0`"`nseta r_ignorehwgamma `"0`"`nseta r_mode `"$(if ($g.cfg -like 'uo*') { 8 } else { 10 })`"`n") }
  foreach ($f in $mp) { [IO.File]::WriteAllText("$Work\$f", "seta r_mode `"4`" // $f") }
  $script:names = (Get-ChildItem $Work -Recurse -File | ForEach-Object FullName) -join '|' }
$script:n = 0; $script:bad = 0
function Check($name, $ok) { $script:n++; if (!$ok) { $script:bad++ }; "{0}  {1}" -f $(if ($ok) { 'ok  ' } else { 'FAIL' }), $name }

Fresh; $start = @{ U = (Live $games.U); C = (Live $games.C) }; $mpHash = ($mp | ForEach-Object { (Get-FileHash "$Work\$_").Hash }) -join ','
$other = @{ U = 'C'; C = 'U' }
$orders = 'UCuc', 'UCcu', 'CUuc', 'CUcu', 'UuCc', 'CcUu'   # capital: install, small: remove
foreach ($o in $orders) { foreach ($old in $(if ($Build1 -and $Cod1Build1) { '', 'U', 'C', 'UC' } else { , '' })) {
  Fresh; $ok = $true; $why = ''
  foreach ($k in 'U', 'C') { if ($old.Contains($k)) { OldInstall $games[$k] } }
  foreach ($c in $o.ToCharArray()) {
    $k = "$c".ToUpper(); $g = $games[$k]; $h = $games[$other[$k]]; $before = Look $h
    if ([char]::IsUpper($c)) { Change $g 8 } else { Change $g -1 }
    if ("$before" -cne "$(Look $h)") { $ok = $false; $why += " $c changed the other game;" }
    if ([char]::IsUpper($c)) { if ((Detect $g) -ne 8 -or $g.type.GetProperty('Outdated', $flags).GetValue($null) -or $g.type.GetProperty('SettingsChanged', $flags).GetValue($null) -or "$(Live $g)" -ceq "$($start[$k])") { $ok = $false; $why += " $c not installed;" } }
    elseif ((Detect $g) -ne -1 -or "$(Live $g)" -cne "$($start[$k])") { $ok = $false; $why += " $c not original;" }
  }
  Check "order $o$(if ($old) { ", old build of $old there before" })$why" $ok
  Check '  multiplayer files untouched' ((($mp | ForEach-Object { (Get-FileHash "$Work\$_").Hash }) -join ',') -eq $mpHash)
  $left = Get-ChildItem $Work -Recurse -File | Where-Object { !$names.Contains($_.FullName) } | ForEach-Object Name
  Check '  only the saved originals are left' (!($left | Where-Object { $_ -notlike '*.dll.bak' -and $_ -notlike '*.before-ultrawide' }))
} }
"$script:n checks, $script:bad failed"; if ($script:bad) { exit 1 }
