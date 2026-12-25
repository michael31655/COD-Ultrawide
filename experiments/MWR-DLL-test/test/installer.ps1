# Tests the installers' file handling on copies. No window is shown. The game's own EXE is never started.
# Usage: installer.ps1 -Work <folder prepared by prepare.ps1> [-Real <scratch copy of h1_sp64_ship.exe>]
# Without -Real it tests the installer for the SYNTHETIC stand-in. With -Real it tests the finished installer
# in bin on a copy of the real EXE. Can run at the same time as run.ps1.
param([Parameter(Mandatory)][string]$Work, [string]$Real)
$ErrorActionPreference = 'Stop'
[Diagnostics.Process]::GetCurrentProcess().PriorityClass = 'BelowNormal'
$standin = [IO.File]::ReadAllBytes("$Work\game\h1_sp64_ship.exe"); $empty = "$Work\unprofiled"
$Stock = if ($Real) { $Real } else { "$Work\game\h1_sp64_ship.exe" }
$built = if ($Real) { "$PSScriptRoot\..\bin" } else { "$Work\synthetic" }
$kind = if ($Real) { 'REAL EXE COPY (never started)' } else { 'SYNTHETIC' }
$Work = "$Work\installer$(if ($Real) { '-real' })"
if (Test-Path $Work) { Remove-Item $Work -Recurse -Force }
New-Item -ItemType Directory -Force "$Work\players2", "$Work\elsewhere", "$Work\empty" | Out-Null
$source = [IO.File]::ReadAllBytes($Stock)
function Reset-Exe { [IO.File]::WriteAllBytes("$Work\h1_sp64_ship.exe", $source) }
Reset-Exe
# Files that stand beside the real EXE, with made-up contents. The installer must leave them alone.
foreach ($f in 'steam_api64.dll', 'bink2w64.dll', 'amd_ags_x64.dll', 'XGamepad.dll', 'dxgi.dll', 'players2\config.cfg') { Set-Content "$Work\$f" "made-up $f" }
Copy-Item "$built\MWR-DLL-test-installer.exe" $Work
function Listing { (Get-ChildItem $Work -Recurse -File | Where-Object { $_.FullName -notlike "$Work\empty\*" -and $_.FullName -notlike "$Work\elsewhere\*" } | ForEach-Object { $_.FullName + (Get-FileHash $_.FullName).Hash }) -join "`n" }
$before = Listing
$flags = [Reflection.BindingFlags]'NonPublic,Static,Public'
function Get-Game($n) { [Reflection.Assembly]::LoadFile("$Work\$n").GetType('Game') }
$N = Get-Game 'MWR-DLL-test-installer.exe'
function Call($g, $m, $a = @()) { try { $g.GetMethod($m, $flags).Invoke($null, $a) } catch { 'ERR ' + $_.Exception.GetBaseException().Message } }
function Prop($prop) { $N.GetProperty($prop, $flags).GetValue($null) }
function Hash($f) { if (Test-Path "$Work\$f") { (Get-FileHash "$Work\$f").Hash } else { 'none' } }
$script:fail = 0; $script:count = 0
function Check($name, $ok) { $script:count++; if (!$ok) { $script:fail++ }; "{0}  {1}" -f $(if ($ok) { 'ok  ' } else { 'FAIL' }), $name }
$orig = (Get-FileHash $Stock).Hash
$dll = [IO.File]::ReadAllBytes("$built\hid.dll")
$at = [Text.Encoding]::GetEncoding(28591).GetString($dll).IndexOf('COD-ULTRAWIDE-H1') + 20
function Mod-Ok($ratio) { # the installed file is the built DLL with only the ratio changed
  $b = [IO.File]::ReadAllBytes("$Work\hid.dll"); $x = $dll.Clone(); [BitConverter]::GetBytes([float]$ratio).CopyTo($x, $at)
  [Convert]::ToBase64String($b) -ceq [Convert]::ToBase64String($x) }
$ratios = (3440/1440), (3840/1600), (3840/1200), (3840/1080), (2560/1080) # 3 is 32:9, 4 is check only

Check 'original game, no mod' ((Call $N Detect) -eq -1 -and !(Prop RestoreOnly))
$cur = -1
foreach ($i in 4,0,1,2,3) { Call $N Change @([int]$cur,[int]$i) | Out-Null; $cur = $i
  Check "preset $i installed, EXE original" ((Mod-Ok $ratios[$i]) -and (Hash h1_sp64_ship.exe) -eq $orig -and (Call $N Detect) -eq $i) }
$extra = @(Compare-Object ($before -split "`n") ((Listing) -split "`n"))
Check 'installing adds hid.dll and changes no other file' ($extra.Count -eq 1 -and $extra[0].SideIndicator -eq '=>' -and $extra[0].InputObject -like '*\hid.dll*')
Check 'installing the same preset again is fine' ($null -eq (Call $N Change @([int]3,[int]3)) -and (Mod-Ok $ratios[3]))
Call $N Change @([int]3,[int]-1) | Out-Null
Check 'remove mod' ((Hash hid.dll) -eq 'none' -and (Hash h1_sp64_ship.exe) -eq $orig -and (Call $N Detect) -eq -1)
Check 'the folder is exactly as it was' ((Listing) -eq $before)

# Unknown game version.
Call $N Detect | Out-Null; Call $N Change @([int]-1,[int]4) | Out-Null
$b = $source.Clone(); $b[0x100000] = $b[0x100000] -bxor 1; [IO.File]::WriteAllBytes("$Work\h1_sp64_ship.exe", $b); $odd = Hash h1_sp64_ship.exe
Check 'unknown EXE with our mod offers removal only' ((Call $N Detect) -eq 4 -and (Prop RestoreOnly))
Check 'and refuses to install' ("$(Call $N Change @([int]4,[int]0))" -like 'ERR Only Remove*' -and (Hash h1_sp64_ship.exe) -eq $odd)
Call $N Change @([int]4,[int]-1) | Out-Null
Check 'and removes the mod without touching the EXE' ((Hash hid.dll) -eq 'none' -and (Hash h1_sp64_ship.exe) -eq $odd)
Check 'unknown EXE without the mod is refused' ("$(Call $N Detect)" -like 'ERR Unknown version*')
Reset-Exe
Set-Content "$Work\hid.dll" 'someone else'; $foreign = Hash hid.dll
Check 'a foreign hid.dll is refused and kept' ("$(Call $N Detect)" -like 'ERR Another mod*' -and "$(Call $N Change @([int]-1,[int]4))" -like 'ERR Another mod*' -and (Hash hid.dll) -eq $foreign)
Remove-Item "$Work\hid.dll"
Call $N Detect | Out-Null; [IO.File]::WriteAllBytes("$Work\h1_sp64_ship.exe", $b)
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
Remove-Item "$Work\h1_sp64_ship.exe"
Check 'campaign EXE gone: removal is still offered' ((Call $N Detect) -eq 4 -and (Prop RestoreOnly))
Check 'but not installing' ("$(Call $N Change @([int]4,[int]0))" -like 'ERR Only Remove*')
Call $N Change @([int]4,[int]-1) | Out-Null
Check 'and the mod is removed' ((Hash hid.dll) -eq 'none')
Check 'no EXE and no mod asks for the right folder' ("$(Call $N Detect)" -like 'ERR Place MWR-DLL*')
Reset-Exe; Call $N Detect | Out-Null; Call $N Change @([int]-1,[int]4) | Out-Null

# Files that Windows will not let go of. The EXE must end up original or as it was.
$lock = [IO.File]::Open("$Work\hid.dll", 'Open', 'Read', 'Read')
$e = "$(Call $N Change @([int]4,[int]0))"; $lock.Close()
Check "locked mod file: $e" ($e -like 'ERR Windows would not change hid.dll*' -and (Mod-Ok $ratios[4]))
Check 'no temporary files after failures' (!(Get-ChildItem $Work -Filter *.tmp))

# Campaign or multiplayer running from this folder blocks every change. A program elsewhere does not.
# Only the stand-in is ever started, under the game's names.
function Start-Copy($path) {
  [IO.File]::WriteAllBytes($path, $standin)
  $p = New-Object Diagnostics.ProcessStartInfo $path, 's'; $p.UseShellExecute = $false; $p.CreateNoWindow = $true
  [Diagnostics.Process]::Start($p) }
function Stop-Copy($p) { if (!$p.HasExited) { $p.Kill() }; $p.WaitForExit(); $p.Dispose() }
$p = Start-Copy "$Work\elsewhere\h1_sp64_ship.exe"
Check 'the same program in another folder does not block' ($null -eq (Call $N Change @([int]4,[int]3)) -and (Mod-Ok $ratios[3])); Stop-Copy $p
Call $N Change @([int]3,[int]-1) | Out-Null
foreach ($name in 'h1_sp64_ship.exe', 'h1_mp64_ship.exe') {
  $p = Start-Copy "$Work\$name"
  Check "nothing is installed while $name runs" ("$(Call $N Change @([int]-1,[int]4))" -like 'ERR Close Modern Warfare Remastered*' -and (Hash hid.dll) -eq 'none' -and !$p.HasExited); Stop-Copy $p }
Remove-Item "$Work\h1_mp64_ship.exe"; Reset-Exe
Call $N Detect | Out-Null; Call $N Change @([int]-1,[int]4) | Out-Null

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
$o = Window; Screen $o 'first opened' 'Remove mod' $false 'Install mod' $true '*never changed' 'BAN RISK: Activision*modifies game data*permanent online suspension*campaign is not clearly exempt. Remove the mod before playing multiplayer*Use Check only for the first run.'
$list = Field $o list
Check 'Check only is preselected' ($list.SelectedIndex -eq 4 -and "$($list.SelectedItem)" -like 'Check only*Changes nothing*')
Check 'the entries are 21:9, 24:10, 32:10, 32:9 and Check only' ((@($list.Items | ForEach-Object { $_.Family }) -join ',') -eq '21:9,24:10,32:10,32:9,Check only')
Check 'only Check only stores the game''s own 64:27' (@($list.Items | Where-Object { [BitConverter]::ToUInt32([BitConverter]::GetBytes($_.Ratio), 0) -le 0x4017B426 }).Count -eq 1 -and [BitConverter]::ToUInt32([BitConverter]::GetBytes($list.Items[4].Ratio), 0) -eq 0x4017B426)
Click $o 4; Screen $o 'after installing Check only' 'Remove mod' $true 'Installed' $false 'Mod installed*' 'Mod installed. Play only the campaign*Aspect Ratio on Auto*remove the mod before playing multiplayer*permanent online suspension*'
$o = Window; Screen $o 'check only, reopened' 'Remove mod' $true 'Installed' $false 'Mod installed*' 'Check only: nothing is changed. *permanent online suspension. Remove the mod before playing multiplayer.'
Click $o 3; Screen $o 'after Change ratio' 'Remove mod' $true 'Installed' $false 'Mod installed*' 'Mod installed.*'
Check 'and the files agree' ((Hash h1_sp64_ship.exe) -eq $orig -and (Mod-Ok $ratios[3]))
$o = Window; Screen $o '32:9, reopened' 'Remove mod' $true 'Installed' $false 'Mod installed*' 'Mod active. *permanent online suspension. Remove the mod before playing multiplayer.'
(Field $o list).SelectedIndex = 1; Screen $o 'another preset picked' 'Remove mod' $true 'Change ratio' $true 'Mod installed*' '*'
Click $o -1; Screen $o 'after Remove mod' 'Remove mod' $false 'Install mod' $true '*never changed' 'Mod removed.*'
Click $o 4; $x = [IO.File]::ReadAllBytes("$Work\hid.dll"); $x[0x700] = $x[0x700] -bxor 1; [IO.File]::WriteAllBytes("$Work\hid.dll", $x)
$o = Window; Screen $o 'damaged mod' 'Remove mod' $true 'Update mod' $true 'Mod installed*' '*damaged*'
Click $o 4; Screen $o 'after Update mod' 'Remove mod' $true 'Installed' $false 'Mod installed*' 'Mod installed.*'
[IO.File]::WriteAllBytes("$Work\h1_sp64_ship.exe", $b)
$o = Window; Screen $o 'unknown EXE' 'Remove mod' $true 'Installed' $false 'Mod installed*' 'h1_sp64_ship.exe is missing or not the version*'
Click $o -1; Screen $o 'unknown EXE after Remove mod' '*' $false '*' $false 'Mod file*' 'Mod removed. Unknown version*'

# An installer with an empty profile must refuse even beside a complete EXE.
Copy-Item "$empty\MWR-DLL-test-installer.exe" "$Work\empty"; [IO.File]::WriteAllBytes("$Work\empty\h1_sp64_ship.exe", $source)
$G = [Reflection.Assembly]::LoadFile("$Work\empty\MWR-DLL-test-installer.exe").GetType('Game')
Check 'empty profile: refused on opening' ("$(Call $G Detect)" -like 'ERR Not ready*')
foreach ($i in 0..4) { $e = "$(Call $G Change @([int]-1,[int]$i))"; Check "empty profile: preset $i is refused: $e" ($e -like 'ERR Not ready*') }
Check 'empty profile: nothing was written' (@(Get-ChildItem "$Work\empty" -File).Count -eq 2 -and (Hash empty\h1_sp64_ship.exe) -eq $orig)
$W = $G.Assembly.GetType('MenuWindow')
$o = Window; Screen $o 'empty profile' 'Remove mod' $false 'Install mod' $false 'Mod file*' 'Not ready*'
Check 'empty profile: the list is disabled too' (!(Field $o list).Enabled)
[IO.File]::WriteAllBytes("$Work\empty\hid.dll", $good)
$o = Window; Screen $o 'empty profile with a mod already there' 'Remove mod' $true 'Installed' $false 'Mod installed*' '*Click Remove mod.'
Check 'empty profile: it cannot be changed' ("$(Call $G Change @([int]4,[int]0))" -like 'ERR Not ready*')
Click $o -1; Check 'empty profile: but it can be removed' ((Hash empty\hid.dll) -eq 'none')
"$kind installer checks: $script:count, $script:fail failed"
exit [int]($script:fail -gt 0)
