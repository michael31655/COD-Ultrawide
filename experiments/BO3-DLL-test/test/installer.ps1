# Tests the installer's file handling on copies, without opening its window.
# Usage: installer.ps1 -Stock <original BlackOps3.exe> [-Work <empty scratch folder>]
param([Parameter(Mandatory)][string]$Stock, [string]$Work = (Join-Path ([IO.Path]::GetTempPath()) 'bo3-dll-installer'))
$ErrorActionPreference = 'Stop'
if (Get-Process BlackOps3 -ErrorAction SilentlyContinue) { throw 'Close the game, or wait for run.ps1 to finish. The installer refuses to work while BlackOps3.exe runs.' }
New-Item -ItemType Directory -Force $Work | Out-Null
$files = 'BlackOps3.exe','hid.dll','BO3-DLL-test-installer.exe'
foreach ($n in $files) { if (Test-Path "$Work\$n") { Remove-Item "$Work\$n" -Recurse -Force } }
$source = [IO.File]::ReadAllBytes($Stock)
function Reset-Exe { [IO.File]::WriteAllBytes("$Work\BlackOps3.exe", $source) }
Reset-Exe
Copy-Item "$PSScriptRoot\..\bin\BO3-DLL-test-installer.exe" $Work
$flags = [Reflection.BindingFlags]'NonPublic,Static,Public'
function Get-Game($n) { [Reflection.Assembly]::LoadFile("$Work\$n").GetType('Game') }
$N = Get-Game 'BO3-DLL-test-installer.exe'
function Call($g, $m, $a = @()) { try { $g.GetMethod($m, $flags).Invoke($null, $a) } catch { 'ERR ' + $_.Exception.GetBaseException().Message } }
function Prop($prop) { $N.GetProperty($prop, $flags).GetValue($null) }
function Hash($f) { if (Test-Path "$Work\$f") { (Get-FileHash "$Work\$f").Hash } else { 'none' } }
$script:fail = 0; $script:count = 0
function Check($name, $ok) { $script:count++; if (!$ok) { $script:fail++ }; "{0}  {1}" -f $(if ($ok) { 'ok  ' } else { 'FAIL' }), $name }
$orig = '51CA63BBC660E0826943C60DA67606F6BCB4B3B519528B5E0548C68C9423A323'
$dll = [IO.File]::ReadAllBytes("$PSScriptRoot\..\mod\hid.dll")
$at = [Text.Encoding]::GetEncoding(28591).GetString($dll).IndexOf('COD-ULTRAWIDE-B3') + 20
function Mod-Ok($ratio) { # the installed file is the built DLL with only the ratio changed
  $b = [IO.File]::ReadAllBytes("$Work\hid.dll"); $x = $dll.Clone(); [BitConverter]::GetBytes([float]$ratio).CopyTo($x, $at)
  [Convert]::ToBase64String($b) -ceq [Convert]::ToBase64String($x) }
$ratios = (2560/1080), (3440/1440), (3840/1600), (3840/1200), (3840/1080), (1920/1080)

Check 'original game, no mod' ((Call $N Detect) -eq -1 -and !(Prop RestoreOnly))
$cur = -1
foreach ($i in 4,5,0,1,2,3) { Call $N Change @([int]$cur,[int]$i) | Out-Null; $cur = $i
  Check "preset $i installed, EXE original" ((Mod-Ok $ratios[$i]) -and (Hash BlackOps3.exe) -eq $orig -and (Call $N Detect) -eq $i) }
Check 'installing adds one file only' (@(Get-ChildItem -LiteralPath $Work -File).Count -eq 3)
Check 'installing the same preset again is fine' ($null -eq (Call $N Change @([int]3,[int]3)) -and (Mod-Ok $ratios[3]))
Call $N Change @([int]3,[int]-1) | Out-Null
Check 'remove mod' ((Hash hid.dll) -eq 'none' -and (Hash BlackOps3.exe) -eq $orig -and (Call $N Detect) -eq -1)

# Unknown game version.
Call $N Detect | Out-Null; Call $N Change @([int]-1,[int]4) | Out-Null
$b = $source.Clone(); $b[0x100000] = $b[0x100000] -bxor 1; [IO.File]::WriteAllBytes("$Work\BlackOps3.exe", $b); $odd = Hash BlackOps3.exe
Check 'unknown EXE with our mod offers removal only' ((Call $N Detect) -eq 4 -and (Prop RestoreOnly))
Check 'and refuses to install' ("$(Call $N Change @([int]4,[int]0))" -like 'ERR Only Remove*' -and (Hash BlackOps3.exe) -eq $odd)
Call $N Change @([int]4,[int]-1) | Out-Null
Check 'and removes the mod without touching the EXE' ((Hash hid.dll) -eq 'none' -and (Hash BlackOps3.exe) -eq $odd)
Check 'unknown EXE without the mod is refused' ("$(Call $N Detect)" -like 'ERR Unknown version*')
Reset-Exe
Set-Content "$Work\hid.dll" 'someone else'; $foreign = Hash hid.dll
Check 'a foreign hid.dll is refused and kept' ("$(Call $N Detect)" -like 'ERR Another mod*' -and "$(Call $N Change @([int]-1,[int]4))" -like 'ERR Another mod*' -and (Hash hid.dll) -eq $foreign)
Remove-Item "$Work\hid.dll"
Call $N Detect | Out-Null; [IO.File]::WriteAllBytes("$Work\BlackOps3.exe", $b)
Check 'a file changed since the window opened is caught' ("$(Call $N Change @([int]-1,[int]4))" -like 'ERR*' -and (Hash hid.dll) -eq 'none')
Reset-Exe
Check 'no temporary files left' (!(Get-ChildItem $Work -Filter *.tmp))

# Damaged or older mod file.
Reset-Exe; Call $N Detect | Out-Null; Call $N Change @([int]-1,[int]4) | Out-Null
$good = [IO.File]::ReadAllBytes("$Work\hid.dll")
$x = $good.Clone(); $x[0x700] = $x[0x700] -bxor 1; [IO.File]::WriteAllBytes("$Work\hid.dll", $x)
Check 'a damaged mod file is noticed' ((Call $N Detect) -eq 4 -and (Prop Outdated))
Call $N Change @([int]4,[int]4) | Out-Null; Check 'and replaced' ((Mod-Ok $ratios[4]) -and !(Prop Outdated))

$x = $good.Clone(); [BitConverter]::GetBytes([float]1.5).CopyTo($x, $at); [IO.File]::WriteAllBytes("$Work\hid.dll", $x)
Check 'our mod file with a damaged ratio is still ours' ((Call $N Detect) -eq 4 -and (Prop Outdated))
Call $N Change @([int]4,[int]4) | Out-Null; Check 'and replaced too' ((Mod-Ok $ratios[4]) -and !(Prop Outdated))
Remove-Item "$Work\BlackOps3.exe"
Check 'campaign EXE gone: removal is still offered' ((Call $N Detect) -eq 4 -and (Prop RestoreOnly))
Check 'but not installing' ("$(Call $N Change @([int]4,[int]0))" -like 'ERR Only Remove*')
Call $N Change @([int]4,[int]-1) | Out-Null
Check 'and the mod is removed' ((Hash hid.dll) -eq 'none')
Check 'no EXE and no mod asks for the right folder' ("$(Call $N Detect)" -like 'ERR Place BO3-DLL*')
Reset-Exe; Call $N Detect | Out-Null; Call $N Change @([int]-1,[int]4) | Out-Null

# Files that Windows will not let go of. The EXE must end up original or as it was.
$lock = [IO.File]::Open("$Work\hid.dll", 'Open', 'Read', 'Read')
$e = "$(Call $N Change @([int]4,[int]0))"; $lock.Close()
Check "locked mod file: $e" ($e -like 'ERR Windows would not change hid.dll*' -and (Mod-Ok $ratios[4]))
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
Call $N Detect | Out-Null; Call $N Change @([int]4,[int]-1) | Out-Null
$o = Window; Screen $o 'first opened' 'Remove mod' $false 'Install mod' $true '*never changed' 'Install adds one file*'
Click $o 4; Screen $o 'after Install mod' 'Remove mod' $true 'Installed' $false 'Mod installed*' 'Mod installed. Block the game*'
Check 'and the files agree' ((Hash BlackOps3.exe) -eq $orig -and (Mod-Ok $ratios[4]))
$o = Window; Screen $o 'reopened' 'Remove mod' $true 'Installed' $false 'Mod installed*' 'Mod active.*'
Check '32:9 is preselected' ((Field $o list).SelectedIndex -eq 4)
(Field $o list).SelectedIndex = 1; Screen $o 'another preset picked' 'Remove mod' $true 'Change ratio' $true 'Mod installed*' '*'
Click $o 5; $o = Window; Screen $o 'check only' 'Remove mod' $true 'Installed' $false 'Mod installed*' 'Check only: nothing*'
Click $o -1; Screen $o 'after Remove mod' 'Remove mod' $false 'Install mod' $true '*never changed' 'Mod removed.*'
Click $o 4; $x = [IO.File]::ReadAllBytes("$Work\hid.dll"); $x[0x700] = $x[0x700] -bxor 1; [IO.File]::WriteAllBytes("$Work\hid.dll", $x)
$o = Window; Screen $o 'damaged mod' 'Remove mod' $true 'Update mod' $true 'Mod installed*' '*damaged*'
Click $o 4; Screen $o 'after Update mod' 'Remove mod' $true 'Installed' $false 'Mod installed*' 'Mod installed.*'
[IO.File]::WriteAllBytes("$Work\BlackOps3.exe", $b)
$o = Window; Screen $o 'unknown EXE' 'Remove mod' $true 'Installed' $false 'Mod installed*' 'BlackOps3.exe is missing or not the version*'
Click $o -1; Screen $o 'unknown EXE after Remove mod' '*' $false '*' $false 'Mod file*' 'Mod removed. Unknown version*'
"$script:count checks, $script:fail failed"
if ($script:fail) { exit 1 }
