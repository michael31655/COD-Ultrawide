# Tests the installer's file handling on copies, without showing its window. Starts no game program.
# Usage: installer.ps1 -Stock <folder with the original DLLs> -Work <empty scratch folder>
param([Parameter(Mandatory)][string]$Stock, [Parameter(Mandatory)][string]$Work)
$ErrorActionPreference = 'Stop'
if (Test-Path $Work) { Remove-Item $Work -Recurse -Force }; New-Item -ItemType Directory $Work | Out-Null
Copy-Item "$PSScriptRoot\..\bin\UO-test-installer.exe" $Work
$C = 'uo_cgamex86.dll'; $U = 'uo_uix86.dll'
$others = 'CoDUOSP.exe','CoDSP.exe','uo_gamex86.dll','cgamex86.dll','uix86.dll','cgamex86.dll.bak','uix86.dll.bak'   # stand-ins, to see that nothing else changes
foreach ($n in $others) { Set-Content "$Work\$n" "stand-in $n" }
New-Item -ItemType Directory "$Work\Main" | Out-Null; Set-Content "$Work\Main\config.cfg" 'seta r_mode "4"'
$sc = [IO.File]::ReadAllBytes("$Stock\$C"); $su = [IO.File]::ReadAllBytes("$Stock\$U")
$flags = [Reflection.BindingFlags]'NonPublic,Static,Public'; $any = [Reflection.BindingFlags]'NonPublic,Public,Instance'
$asm = [Reflection.Assembly]::LoadFile("$Work\UO-test-installer.exe"); $G = $asm.GetType('Game'); $W = $asm.GetType('MenuWindow')
function Call($m, $a = @()) { try { $G.GetMethod($m, $flags).Invoke($null, $a) } catch { 'ERR ' + $_.Exception.GetBaseException().Message } }
function Prop($p) { $G.GetProperty($p, $flags).GetValue($null) }
function Hash($f) { if (Test-Path -LiteralPath "$Work\$f") { (Get-FileHash -LiteralPath "$Work\$f").Hash } else { 'none' } }
function Reset { foreach ($n in $C, $U, "$C.bak", "$U.bak") { if (Test-Path "$Work\$n") { Remove-Item "$Work\$n" -Recurse -Force } }
  [IO.File]::WriteAllBytes("$Work\$C", $sc); [IO.File]::WriteAllBytes("$Work\$U", $su); Call Detect | Out-Null }
$hc = '38F65A0DFB63B69B2029524C8A7445256BF6281BD338213C4CEDFF17B30E4E9B'; $hu = 'DD1C36329C30A89BAEA4C119A8F19F0D58D52FDC81BC45DF2B429D5530959513'
$script:fail = 0; $script:count = 0
function Check($name, $ok) { $script:count++; if (!$ok) { $script:fail++ }; "{0}  {1}" -f $(if ($ok) { 'ok  ' } else { 'FAIL' }), $name }
function Original { (Hash $C) -eq $hc -and (Hash $U) -eq $hu }
function Saved { (Hash "$C.bak") -eq $hc -and (Hash "$U.bak") -eq $hu }
function Clean { !(Get-ChildItem $Work -Recurse -Filter *.tmp) }
$otherHash = ($others + 'Main\config.cfg' | ForEach-Object { Hash $_ }) -join ','
$count = ($G.GetField('Choices', $flags).GetValue($null)).Count; $last = $count - 1

Check 'the copies are the stock files' ($(Reset; Original))
Check 'original game: not installed' ((Call Detect) -eq -1 -and !(Prop Outdated) -and !(Prop RestoreOnly))
Check 'looking makes no backup' ((Hash "$C.bak") -eq 'none' -and (Hash "$U.bak") -eq 'none')
$cur = -1; $seen = @{}
foreach ($i in @($last) + (0..($last - 1))) {
  $r = Call Change @([int]$cur, [int]$i); $cur = $i
  Check "preset $i installed, both backups original" ($null -eq $r -and (Call Detect) -eq $i -and !(Prop Outdated) -and (Saved) -and !(Original))
  $b = [IO.File]::ReadAllBytes("$Work\$C"); $b[$b.Length - 4] = 0; $seen[[BitConverter]::ToString([Security.Cryptography.SHA256]::Create().ComputeHash($b))] = 1 }
Check 'presets differ only in the stored number' ($seen.Count -eq 1)
Check 'launch options for 5120 x 1440' ((Call LaunchOptions @([int]$last)) -ceq '+set r_mode -1 +set r_customwidth 5120 +set r_customheight 1440')
Check 'backups verified by the menu' ((Call CheckBackup @([int]$cur)) -eq $true)
Call Change @([int]$cur, [int]-1) | Out-Null
Check 'undo gives the original bytes, backups stay' ((Original) -and (Saved) -and (Call Detect) -eq -1)
Call Change @([int]-1, [int]$last) | Out-Null; Check 'installing again with backups present' ((Call Detect) -eq $last -and (Saved))
Call Change @([int]$last, [int]-1) | Out-Null; Check 'and undo again' (Original)

# Unknown files
foreach ($n in $C, $U) { Reset; $b = [IO.File]::ReadAllBytes("$Work\$n"); $b[0x5000] = $b[0x5000] -bxor 1; [IO.File]::WriteAllBytes("$Work\$n", $b); $odd = Hash $n
  Check "changed $n is refused" ("$(Call Detect)" -like "ERR Unknown version*$n*" -and "$(Call Change @([int]-1, [int]$last))" -like 'ERR Unknown*' -and (Hash $n) -eq $odd -and (Hash "$C.bak") -eq 'none') }
Reset; Set-Content "$Work\$C" 'someone else''s file'; $odd = Hash $C
Check 'a foreign file is refused and kept' ("$(Call Change @([int]-1, [int]$last))" -like 'ERR Unknown*' -and (Hash $C) -eq $odd -and (Hash $U) -eq $hu)
Reset; Call Change @([int]-1, [int]$last) | Out-Null; Set-Content "$Work\$C" 'updated by Steam'; $odd = Hash $C
Check 'unknown file beside our other file: removal only' ((Call Detect) -eq $last -and (Prop RestoreOnly) -and "$(Call Change @([int]$last, [int]0))" -like 'ERR Only Remove*')
$r = Call Change @([int]$last, [int]-1); Check 'which restores ours and leaves the unknown file' ($null -eq $r -and (Hash $U) -eq $hu -and (Hash $C) -eq $odd)
Reset; Remove-Item "$Work\$U"; Check 'missing file asks for the right folder' ("$(Call Detect)" -like 'ERR Place UO*')

# Half-installed, damaged, restored by Steam
Reset; Call Change @([int]-1, [int]$last) | Out-Null; [IO.File]::WriteAllBytes("$Work\$C", $sc)
Check 'one file restored by Steam is noticed' ((Call Detect) -eq $last -and (Prop Outdated))
Call Change @([int]$last, [int]$last) | Out-Null; Check 'and Update mod completes it' ((Call Detect) -eq $last -and !(Prop Outdated))
[IO.File]::WriteAllBytes("$Work\$C", $sc); Call Change @([int]$last, [int]-1) | Out-Null; Check 'or Remove mod does' (Original)
Call Change @([int]-1, [int]2) | Out-Null; $b = [IO.File]::ReadAllBytes("$Work\$U"); $b[0x3f100] = $b[0x3f100] -bxor 1; [IO.File]::WriteAllBytes("$Work\$U", $b)
Check 'a damaged file of ours is noticed' ((Call Detect) -eq 2 -and (Prop Outdated)); Call Change @([int]2, [int]2) | Out-Null
Check 'and replaced' ((Call Detect) -eq 2 -and !(Prop Outdated))
[IO.File]::WriteAllBytes("$Work\$C", $sc); [IO.File]::WriteAllBytes("$Work\$U", $su); Check 'both restored by Steam counts as not installed' ((Call Detect) -eq -1)

# Backups
Reset; Set-Content "$Work\$C.bak" 'not ours'; $odd = Hash "$C.bak"
Check 'a foreign .bak stops the install and is kept' ("$(Call Change @([int]-1, [int]$last))" -like 'ERR uo_cgamex86.dll.bak is not*' -and (Original) -and (Hash "$C.bak") -eq $odd)
Reset; New-Item -ItemType Directory "$Work\$U.bak" | Out-Null
Check 'a folder named .bak stops the install' ("$(Call Change @([int]-1, [int]$last))" -like 'ERR A folder*' -and (Original))
Reset; Call Change @([int]-1, [int]$last) | Out-Null; Remove-Item "$Work\$C.bak"; $was = Hash $C
Check 'undo without a backup changes nothing' ("$(Call Change @([int]$last, [int]-1))" -like 'ERR The backup uo_cgamex86*' -and (Hash $C) -eq $was -and (Hash $U) -ne $hu)

# Locked and read-only files: the two files stay a pair
foreach ($n in $C, $U) {
  Reset; $lock = [IO.File]::Open("$Work\$n", 'Open', 'Read', 'Read'); $r = "$(Call Change @([int]-1, [int]$last))"; $lock.Close()
  Check "locked $n on install: $r" ($r -like "ERR Windows would not change $n*" -and (Original))
  Call Change @([int]-1, [int]$last) | Out-Null; $a = (Hash $C) + (Hash $U)
  $lock = [IO.File]::Open("$Work\$n", 'Open', 'Read', 'Read'); $r = "$(Call Change @([int]$last, [int]-1))"; $lock.Close()
  Check "locked $n on undo" ($r -like "ERR Windows would not change $n*" -and ((Hash $C) + (Hash $U)) -eq $a) }
Reset; (Get-Item "$Work\$U").IsReadOnly = $true; $r = "$(Call Change @([int]-1, [int]$last))"; (Get-Item "$Work\$U").IsReadOnly = $false
Check 'read-only file: still a pair' (($r -like 'ERR*' -and (Original)) -or ($r -eq '' -and (Call Detect) -eq $last))
Reset; $r = "$(Call Change @([int]2, [int]$last))"; Check 'a folder changed since the window opened is caught' ($r -like 'ERR The game folder changed*' -and (Original))
Check 'no temporary files left' (Clean)
Check 'no other file was touched' ((($others + 'Main\config.cfg' | ForEach-Object { Hash $_ }) -join ',') -eq $otherHash)

# The real window, built but never shown: buttons, texts and whether every text fits.
Add-Type -AssemblyName System.Windows.Forms, System.Drawing
function Field($o, $f) { $W.GetField($f, $any).GetValue($o) }
function Window { [Activator]::CreateInstance($W, $any, $null, @(), $null) }
function Click($o, $sel) { $W.GetMethod('RunChange', $any).Invoke($o, @([int]$sel)) | Out-Null }
function Screen($o, $label, $leftOn, $right, $rightOn, $msg) {
  $a = Field $o apply; $r = Field $o restore; $s = Field $o state; $m = Field $o message; $b = Field $o backupStatus; $fits = $true
  foreach ($l in $s, $b) { if ([Windows.Forms.TextRenderer]::MeasureText($l.Text, $l.Font).Width -gt ($l.Width - $l.Padding.Horizontal)) { $fits = $false } }
  if ([Windows.Forms.TextRenderer]::MeasureText($m.Text, $m.Font, (New-Object Drawing.Size ($m.Width - 6), 0), 'WordBreak').Height -gt $m.Height) { $fits = $false }
  Check "screen, $label [$($s.Text)] [$($b.Text)]" ($fits -and $r.Enabled -eq $leftOn -and $a.Text -eq $right -and $a.Enabled -eq $rightOn -and $m.Text -like $msg) }
Reset; $o = Window; Screen $o 'original game' $false 'Install mod' $true 'Install changes*'
Check '5120 x 1440 is preselected' ((Field $o list).SelectedIndex -eq $last)
Click $o $last; Screen $o 'after install' $true 'Installed' $false 'Mod installed.*r_customwidth 5120*'
$o = Window; Screen $o 'reopened' $true 'Installed' $false 'Installed.*r_customwidth 5120*'
(Field $o list).SelectedIndex = 1; Screen $o 'another preset picked' $true 'Change preset' $true '*'
Click $o 1; Screen $o 'preset changed' $true 'Installed' $false '*r_customwidth 5120 +set r_customheight 2160'
[IO.File]::WriteAllBytes("$Work\$C", $sc); $o = Window; Screen $o 'half installed' $true 'Update mod' $true '*incomplete*'
Click $o -1; Screen $o 'after Remove mod' $false 'Install mod' $true 'Mod removed*'; Check 'and the files are original' (Original)
Set-Content "$Work\$C" 'x'; $o = Window; Screen $o 'unknown file' $false 'Install mod' $false 'Unknown version*'
Reset; "$script:count checks, $script:fail failed"
if ($script:fail) { exit 1 }
