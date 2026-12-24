# Tests the installer's file handling on copies, without opening its window.
# Usage: installer.ps1 -Stock <original BlackOps.exe> [-Work <empty scratch folder>]
param([Parameter(Mandatory)][string]$Stock, [string]$Work = (Join-Path ([IO.Path]::GetTempPath()) 'bo1-dll-installer'))
$ErrorActionPreference = 'Stop'
$exp = Split-Path (Split-Path $PSScriptRoot); $root = Split-Path $exp
New-Item -ItemType Directory -Force $Work | Out-Null
$files = 'BlackOps.exe','BlackOps.exe.bak','XINPUT1_3.dll','BO1-DLL-test-installer.exe','BO1-HUD-test-patcher.exe','BO1-Ultrawide-patcher.exe'
foreach ($n in $files) { if (Test-Path "$Work\$n") { Remove-Item "$Work\$n" -Recurse -Force } }
$source = [IO.File]::ReadAllBytes($Stock)
function Reset-Exe { [IO.File]::WriteAllBytes("$Work\BlackOps.exe", $source) }
Reset-Exe
Copy-Item "$PSScriptRoot\..\bin\BO1-DLL-test-installer.exe", "$exp\BO1-HUD-test\bin\BO1-HUD-test-patcher.exe", "$root\games\BO1\BO1-Ultrawide-patcher.exe" $Work
$flags = [Reflection.BindingFlags]'NonPublic,Static,Public'
function Get-Game($n) { [Reflection.Assembly]::LoadFile("$Work\$n").GetType('Game') }
$N = Get-Game 'BO1-DLL-test-installer.exe'; $T = Get-Game 'BO1-HUD-test-patcher.exe'; $C = Get-Game 'BO1-Ultrawide-patcher.exe'
function Call($g, $m, $a = @()) { try { $g.GetMethod($m, $flags).Invoke($null, $a) } catch { 'ERR ' + $_.Exception.GetBaseException().Message } }
function Prop($prop) { $N.GetProperty($prop, $flags).GetValue($null) }
function Hash($f) { if (Test-Path "$Work\$f") { (Get-FileHash "$Work\$f").Hash } else { 'none' } }
$script:fail = 0; $script:count = 0
function Check($name, $ok) { $script:count++; if (!$ok) { $script:fail++ }; "{0}  {1}" -f $(if ($ok) { 'ok  ' } else { 'FAIL' }), $name }
$orig = '5F7E83FA34090B0162C70EF8689452EAEE7F2225E83DF62703E9202EE3209549'
$dll = [IO.File]::ReadAllBytes("$PSScriptRoot\..\mod\xinput1_3.dll")
$at = [Text.Encoding]::GetEncoding(28591).GetString($dll).IndexOf('COD-ULTRAWIDE-BO1') + 20
function Mod-Ok($ratio) { # the installed file is the built DLL with only the ratio changed
  $b = [IO.File]::ReadAllBytes("$Work\XINPUT1_3.dll"); $x = $dll.Clone(); [BitConverter]::GetBytes([float]$ratio).CopyTo($x, $at)
  [Convert]::ToBase64String($b) -ceq [Convert]::ToBase64String($x) }
$ratios = (2560/1080), (3440/1440), (3840/1600), (3840/1200), (3840/1080)

Check 'original game, no mod' ((Call $N Detect) -eq -1 -and !(Prop OldPatch) -and !(Prop RestoreOnly))
$cur = -1
foreach ($i in 4,0,1,2,3) { Call $N Change @([int]$cur,[int]$i) | Out-Null; $cur = $i
  Check "preset $i installed, EXE original" ((Mod-Ok $ratios[$i]) -and (Hash BlackOps.exe) -eq $orig -and (Call $N Detect) -eq $i) }
Check 'installing makes no backup file' (!(Test-Path "$Work\BlackOps.exe.bak"))
Check 'installing the same preset again is fine' ($null -eq (Call $N Change @([int]3,[int]3)) -and (Mod-Ok $ratios[3]))
Call $N Change @([int]3,[int]-1) | Out-Null
Check 'remove mod' ((Hash XINPUT1_3.dll) -eq 'none' -and (Hash BlackOps.exe) -eq $orig -and (Call $N Detect) -eq -1)

# The state of the player's folder: HUD test patch applied, verified backup present.
Call $C Detect | Out-Null; Call $C Change @([int]-1,[int]4) | Out-Null
$regular = Hash BlackOps.exe; $bak = Hash BlackOps.exe.bak
Check 'regular 32:9 patch is recognised' ((Call $N Detect) -eq 4 -and (Prop OldPatch))
Call $N Change @([int]4,[int]4) | Out-Null
Check 'install over the regular patch puts the original back and adds the mod' ((Hash BlackOps.exe) -eq $orig -and (Mod-Ok $ratios[4]) -and !(Prop OldPatch))
Call $N Change @([int]4,[int]-1) | Out-Null
Call $C Detect | Out-Null; Call $C Change @([int]-1,[int]4) | Out-Null
Check 'the regular patcher still works after removing the mod' ((Hash BlackOps.exe) -eq $regular)
foreach ($i in 0..4) {
  Reset-Exe; Call $T Detect | Out-Null; Call $T Change @([int]-1,[int]$i) | Out-Null
  if ($i -eq 4) { Check "HUD test EXE matches the one in the player's folder" ((Hash BlackOps.exe) -eq 'CEDF0E7E3D6376750777F75A8AB58E5B0A4C163ACA652BF6E2CEBA1511875F2C') }
  $seen = (Call $N Detect) -eq $i -and (Prop OldPatch)
  Call $N Change @([int]$i,[int]4) | Out-Null
  Check "HUD test patch, preset $i, is replaced by the mod" ($seen -and (Hash BlackOps.exe) -eq $orig -and (Mod-Ok $ratios[4]))
  Call $N Change @([int]4,[int]-1) | Out-Null }
Reset-Exe; Call $T Detect | Out-Null; Call $T Change @([int]-1,[int]4) | Out-Null; Call $N Detect | Out-Null
Call $N Change @([int]4,[int]-1) | Out-Null
Check 'Restore original on a patched EXE gives the original, no mod' ((Hash BlackOps.exe) -eq $orig -and (Hash XINPUT1_3.dll) -eq 'none')
Check 'the backup file was never changed' ((Hash BlackOps.exe.bak) -eq $bak -and $bak -eq $orig)

# Mod and regular patch together, as when the regular patcher is used while the mod is installed.
Call $N Detect | Out-Null; Call $N Change @([int]-1,[int]4) | Out-Null; Call $C Detect | Out-Null; Call $C Change @([int]-1,[int]4) | Out-Null
Check 'both at once is reported as a patched EXE' ((Call $N Detect) -eq 4 -and (Prop OldPatch))
Call $N Change @([int]4,[int]4) | Out-Null; Check 'and Install mod sorts it out' ((Hash BlackOps.exe) -eq $orig -and (Mod-Ok $ratios[4]))

# Unknown game version.
$b = $source.Clone(); $b[0x100000] = $b[0x100000] -bxor 1; [IO.File]::WriteAllBytes("$Work\BlackOps.exe", $b); $odd = Hash BlackOps.exe
Check 'unknown EXE with our mod offers removal only' ((Call $N Detect) -eq 4 -and (Prop RestoreOnly))
Check 'and refuses to install' ("$(Call $N Change @([int]4,[int]0))" -like 'ERR Only Remove*' -and (Hash BlackOps.exe) -eq $odd)
Call $N Change @([int]4,[int]-1) | Out-Null
Check 'and removes the mod without touching the EXE' ((Hash XINPUT1_3.dll) -eq 'none' -and (Hash BlackOps.exe) -eq $odd)
Check 'unknown EXE without the mod is refused' ("$(Call $N Detect)" -like 'ERR Unknown version*')
Reset-Exe
Set-Content "$Work\XINPUT1_3.dll" 'someone else'; $foreign = Hash XINPUT1_3.dll
Check 'a foreign XINPUT1_3.dll is refused and kept' ("$(Call $N Detect)" -like 'ERR Another mod*' -and "$(Call $N Change @([int]-1,[int]4))" -like 'ERR Another mod*' -and (Hash XINPUT1_3.dll) -eq $foreign)
Remove-Item "$Work\XINPUT1_3.dll"
Call $N Detect | Out-Null; [IO.File]::WriteAllBytes("$Work\BlackOps.exe", $b)
Check 'a file changed since the window opened is caught' ("$(Call $N Change @([int]-1,[int]4))" -like 'ERR*' -and (Hash XINPUT1_3.dll) -eq 'none')
Reset-Exe
Check 'no temporary files left' (!(Get-ChildItem $Work -Filter *.tmp))
Check 'confirmed patcher in the project is untouched' ((Get-FileHash "$root\games\BO1\BO1-Ultrawide-patcher.exe").Hash -eq 'FA25B45B9A12B029E7C79E52EC08DF8DE62DCB51EDC695E8B5E14C447C50BC26')

# Damaged or older mod file.
Reset-Exe; Call $N Detect | Out-Null; Call $N Change @([int]-1,[int]4) | Out-Null
$good = [IO.File]::ReadAllBytes("$Work\XINPUT1_3.dll")
$x = $good.Clone(); $x[0x700] = $x[0x700] -bxor 1; [IO.File]::WriteAllBytes("$Work\XINPUT1_3.dll", $x)
Check 'a damaged mod file is noticed' ((Call $N Detect) -eq 4 -and (Prop Outdated))
Call $N Change @([int]4,[int]4) | Out-Null; Check 'and replaced' ((Mod-Ok $ratios[4]) -and !(Prop Outdated))

# Files that Windows will not let go of. The EXE must end up original or as it was.
$lock = [IO.File]::Open("$Work\XINPUT1_3.dll", 'Open', 'Read', 'Read')
$e = "$(Call $N Change @([int]4,[int]0))"; $lock.Close()
Check "locked mod file: $e" ($e -like 'ERR Windows would not change XINPUT1_3.dll*' -and (Mod-Ok $ratios[4]))
Call $N Detect | Out-Null; Call $N Change @([int]4,[int]-1) | Out-Null
Call $T Detect | Out-Null; Call $T Change @([int]-1,[int]4) | Out-Null; $was = Hash BlackOps.exe; Call $N Detect | Out-Null
$lock = [IO.File]::Open("$Work\BlackOps.exe", 'Open', 'Read', 'Read')
$e = "$(Call $N Change @([int]4,[int]4))"; $lock.Close()
Check "locked EXE: nothing changed" ($e -like 'ERR Windows would not change BlackOps.exe*' -and (Hash BlackOps.exe) -eq $was -and (Hash XINPUT1_3.dll) -eq 'none')
Check 'no temporary files after failures' (!(Get-ChildItem $Work -Filter *.tmp))

# The real window, built but never shown: buttons, texts and whether every text fits.
Add-Type -AssemblyName System.Windows.Forms, System.Drawing
$W = $N.Assembly.GetType('MenuWindow'); $any = [Reflection.BindingFlags]'NonPublic,Public,Instance'
function Field($o, $f) { $W.GetField($f, $any).GetValue($o) }
function Screen($o, $label, $left, $leftOn, $right, $rightOn, $status, $msg) {
  $a = Field $o apply; $r = Field $o restore; $s = Field $o state; $m = Field $o message; $b = Field $o backupStatus
  $fits = $true
  foreach ($l in $s, $b) { if ([Windows.Forms.TextRenderer]::MeasureText($l.Text, $l.Font).Width -gt ($l.Width - $l.Padding.Horizontal)) { $fits = $false } }
  if ([Windows.Forms.TextRenderer]::MeasureText($m.Text, $m.Font, (New-Object Drawing.Size ($m.Width - 6), 0), 'WordBreak').Height -gt $m.Height) { $fits = $false }
  Check "screen, $label [$($s.Text)] [$($b.Text)]" ($fits -and $r.Text -like $left -and $r.Enabled -eq $leftOn -and $a.Text -like $right -and $a.Enabled -eq $rightOn -and $b.Text -like $status -and $m.Text -like $msg) }
function Window { [Activator]::CreateInstance($W, $any, $null, @(), $null) }
function Click($o, $sel) { $W.GetMethod('RunChange', $any).Invoke($o, @([int]$sel)) | Out-Null } # only used where it succeeds, so no message box
$o = Window; Screen $o 'opened on the HUD test patch' 'Restore original' $true 'Install mod' $true '*earlier patch' 'Click Install mod*'
Click $o 4; Screen $o 'after Install mod' 'Remove mod' $true 'Installed' $false 'Mod installed*' 'Mod installed and BlackOps.exe is original*'
Check 'and the files agree' ((Hash BlackOps.exe) -eq $orig -and (Mod-Ok $ratios[4]))
$o = Window; Screen $o 'reopened' 'Remove mod' $true 'Installed' $false 'Mod installed*' 'Ratio and HUD margin active*'
(Field $o list).SelectedIndex = 1; Screen $o 'another preset picked' 'Remove mod' $true 'Change ratio' $true 'Mod installed*' '*'
Click $o -1; Screen $o 'after Remove mod' 'Remove mod' $false 'Install mod' $true '*is original' 'Mod removed.*'
Click $o 4; $x = [IO.File]::ReadAllBytes("$Work\XINPUT1_3.dll"); $x[0x700] = $x[0x700] -bxor 1; [IO.File]::WriteAllBytes("$Work\XINPUT1_3.dll", $x)
$o = Window; Screen $o 'damaged mod' 'Remove mod' $true 'Update mod' $true 'Mod installed*' '*damaged*'
Click $o 4; Screen $o 'after Update mod' 'Remove mod' $true 'Installed' $false 'Mod installed*' 'Mod installed and*'
[IO.File]::WriteAllBytes("$Work\BlackOps.exe", $b)
$o = Window; Screen $o 'unknown EXE' 'Remove mod' $true 'Installed' $false 'Mod installed*' 'This BlackOps.exe is not*'
Click $o -1; Screen $o 'unknown EXE after Remove mod' '*' $false '*' $false 'Mod file*' 'Mod removed. Unknown version*'
Reset-Exe
"$script:count checks, $script:fail failed"
if ($script:fail) { exit 1 }
