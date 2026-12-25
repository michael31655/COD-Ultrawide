# Tests the installer's file handling on copies, without opening its window.
# Usage: installer.ps1 -Stock <original gfx_d3d_x86_s.dll> -Work <empty scratch folder>
param([Parameter(Mandatory)][string]$Stock, [Parameter(Mandatory)][string]$Work)
$ErrorActionPreference = 'Stop'
New-Item -ItemType Directory -Force $Work | Out-Null
$name = 'gfx_d3d_x86_s.dll'; $file = "$Work\$name"; $bak = "$file.bak"
if (Get-ChildItem $Work) { throw 'Use an empty work folder.' }
$source = [IO.File]::ReadAllBytes($Stock)
function Reset { [IO.File]::WriteAllBytes($file, $source); if (Test-Path $bak) { Remove-Item $bak -Recurse } }
Reset
Copy-Item "$PSScriptRoot\..\bin\COD2-test-installer.exe" $Work
$others = 'CoD2SP_s.exe','CoD2MP_s.exe','gfx_d3d_mp_x86_s.dll'
foreach ($o in $others) { Set-Content "$Work\$o" "marker $o" }
$flags = [Reflection.BindingFlags]'NonPublic,Static,Public'
$N = [Reflection.Assembly]::LoadFile("$Work\COD2-test-installer.exe").GetType('Game')
function Call($m, $a = @()) { try { $N.GetMethod($m, $flags).Invoke($null, $a) } catch { 'ERR ' + $_.Exception.GetBaseException().Message } }
function Hash($f) { if (Test-Path $f -PathType Leaf) { (Get-FileHash $f).Hash } else { 'none' } }
$script:fail = 0; $script:count = 0
function Check($label, $ok) { $script:count++; if (!$ok) { $script:fail++ }; "{0}  {1}" -f $(if ($ok) { 'ok  ' } else { 'FAIL' }), $label }
$orig = '5B364ADCA51D945E3AF2EC321BE0646B38CB61AD129849939ACA548D4EEFA584'
$ratios = @(@(2560,1080), @(3440,1440), @(3840,1600), @(3840,1200), @(3840,1080))
$otherHashes = $others | ForEach-Object { Hash "$Work\$_" }
# Expected file, worked out here and not taken from the installer.
function Patched($i) {
  $b = $source.Clone(); $r = [double]$ratios[$i][0] / $ratios[$i][1]
  [BitConverter]::GetBytes([float]$r).CopyTo($b, 0x116F4)
  $was = [BitConverter]::ToDouble($source, 0x19BF90); $want = [Math]::Atan([Math]::Tan($was) * $r * 9 / 16)
  $got = [BitConverter]::ToDouble([IO.File]::ReadAllBytes($file), 0x19BF90)
  if ([Math]::Abs($got - $want) -gt 1e-14) { return $false }
  [BitConverter]::GetBytes($got).CopyTo($b, 0x19BF90)
  [Convert]::ToBase64String($b) -ceq [Convert]::ToBase64String([IO.File]::ReadAllBytes($file)) }

Check 'the supplied file is the stock file' ((Hash $file) -eq $orig)
Check 'original is recognised, looking makes no backup' ((Call Detect) -eq -1 -and (Call CheckBackup @([int]-1)) -eq $false -and !(Test-Path $bak))
$cur = -1
foreach ($i in 4,0,1,2,3) { $e = Call Change @([int]$cur,[int]$i); $cur = $i
  Check "preset $i applied, only the two numbers change $e" ((Patched $i) -and (Call Detect) -eq $i -and (Hash $bak) -eq $orig) }
$was = Hash $file
Check 'applying the same preset again changes nothing' ($null -eq (Call Change @([int]3,[int]3)) -and (Hash $file) -eq $was)
foreach ($i in 0..4) { Call Detect | Out-Null; Call Change @([int](Call Detect),[int]$i) | Out-Null; Call Change @([int]$i,[int]-1) | Out-Null
  Check "restore from preset $i is byte for byte" ((Hash $file) -eq $orig -and (Call Detect) -eq -1 -and (Hash $bak) -eq $orig) }
Check 'the backup is accepted again later' ((Call CheckBackup @([int]-1)) -eq $true -and $null -eq (Call Change @([int]-1,[int]4)) -and (Patched 4))

# Files that are not ours.
foreach ($at in 0x500, 0x116F5, 0x19BF92, 0x1C0000) { Reset
  $b = $source.Clone(); $b[$at] = $b[$at] -bxor 1; [IO.File]::WriteAllBytes($file, $b); $odd = Hash $file
  Check ("a file changed at 0x{0:X} is refused and kept" -f $at) ("$(Call Detect)" -like 'ERR Unknown version*' -and "$(Call Change @([int]-1,[int]4))" -like 'ERR Unknown*' -and (Hash $file) -eq $odd -and !(Test-Path $bak)) }
Reset; $b = $source.Clone(); [BitConverter]::GetBytes([float](32/9)).CopyTo($b, 0x116F4); [IO.File]::WriteAllBytes($file, $b)
Check 'a hand edit of the ratio alone is refused' ("$(Call Detect)" -like 'ERR Unknown version*')
[IO.File]::WriteAllBytes($file, [byte[]](1..200))
Check 'a foreign file of another size is refused' ("$(Call Detect)" -like 'ERR Unexpected file size*')
Remove-Item $file; Check 'no game file asks for the right folder' ("$(Call Detect)" -like 'ERR Place COD2*')
Reset; Call Detect | Out-Null; $b = $source.Clone(); $b[9999] = $b[9999] -bxor 1; [IO.File]::WriteAllBytes($file, $b); $odd = Hash $file
Check 'a file changed since the window opened is caught' ("$(Call Change @([int]-1,[int]4))" -like 'ERR*' -and (Hash $file) -eq $odd)

# Backups that cannot be trusted.
Reset; Set-Content $bak 'someone else'; $foreign = Hash $bak
Check 'a foreign backup is refused and kept' ("$(Call CheckBackup @([int]-1))" -like 'ERR*' -and "$(Call Change @([int]-1,[int]4))" -like 'ERR*' -and (Hash $file) -eq $orig -and (Hash $bak) -eq $foreign)
Reset; New-Item -ItemType Directory $bak | Out-Null
Check 'a folder with the backup name is refused' ("$(Call Change @([int]-1,[int]4))" -like 'ERR A folder*' -and (Hash $file) -eq $orig)
Reset; Call Change @([int]-1,[int]4) | Out-Null; $was = Hash $file; Remove-Item $bak
Check 'patched file without its backup: refused, not guessed' ("$(Call Change @([int]4,[int]-1))" -like 'ERR The original backup is missing*' -and (Hash $file) -eq $was)

# Files that Windows will not let go of.
Reset; $lock = [IO.File]::Open($file, 'Open', 'Read', 'Read'); $e = "$(Call Change @([int]-1,[int]4))"; $lock.Close()
Check "locked game file: $e" ($e -like 'ERR Windows would not change*' -and (Hash $file) -eq $orig)
Reset; Set-ItemProperty $file IsReadOnly $true; $e = "$(Call Change @([int]-1,[int]4))"; Set-ItemProperty $file IsReadOnly $false
Check "read-only game file ends original or fully patched: $e" (((Hash $file) -eq $orig -and $e -like 'ERR*') -or (Patched 4))
Check 'no temporary files left' (!(Get-ChildItem $Work -Filter *.tmp))

# The real window, built but never shown: buttons, texts and whether every text fits.
Add-Type -AssemblyName System.Windows.Forms, System.Drawing
$W = $N.Assembly.GetType('MenuWindow'); $any = [Reflection.BindingFlags]'NonPublic,Public,Instance'
function Field($o, $f) { $W.GetField($f, $any).GetValue($o) }
function Window { [Activator]::CreateInstance($W, $any, $null, @(), $null) }
function Click($o, $sel) { $W.GetMethod('RunChange', $any).Invoke($o, @([int]$sel)) | Out-Null } # only used where it succeeds, so no message box
function Screen($o, $label, $leftOn, $right, $rightOn, $msg) {
  $a = Field $o apply; $r = Field $o restore; $m = Field $o message; $fits = $true
  foreach ($l in (Field $o state), (Field $o backupStatus)) { if ([Windows.Forms.TextRenderer]::MeasureText($l.Text, $l.Font).Width -gt ($l.Width - $l.Padding.Horizontal)) { $fits = $false } }
  if ([Windows.Forms.TextRenderer]::MeasureText($m.Text, $m.Font, (New-Object Drawing.Size ($m.Width - 6), 0), 'WordBreak').Height -gt $m.Height) { $fits = $false }
  Check "screen, $label [$((Field $o state).Text)] [$((Field $o backupStatus).Text)]" ($fits -and $r.Enabled -eq $leftOn -and $a.Text -eq $right -and $a.Enabled -eq $rightOn -and $m.Text -like $msg) }
Reset
$o = Window; Screen $o 'original' $false 'Apply patch' $true 'Changes one file*'
Check '32:9 is preselected' ((Field $o list).SelectedIndex -eq 4)
Click $o 4; Screen $o 'after Apply' $true 'Already applied' $false 'Patch verified*'
Check 'and the file agrees' ((Patched 4) -and (Hash $bak) -eq $orig)
$o = Window; Screen $o 'reopened' $true 'Already applied' $false 'Patch active*'
(Field $o list).SelectedIndex = 1; Screen $o 'another preset picked' $true 'Apply patch' $true '*'
Click $o -1; Screen $o 'after Restore' $false 'Apply patch' $true 'Original restored*'
Check 'and the file agrees' ((Hash $file) -eq $orig)
$b = $source.Clone(); $b[9999] = $b[9999] -bxor 1; [IO.File]::WriteAllBytes($file, $b)
$o = Window; Screen $o 'unknown file' $false 'Apply patch' $false 'Unknown version*'
foreach ($i in 0..4) { Reset; Call Change @([int]-1,[int]$i) | Out-Null; Copy-Item $file "$Work\patched-$i.bin" } # for renderer.py
Reset
Check 'game EXEs and the multiplayer renderer are untouched' (!(Compare-Object $otherHashes ($others | ForEach-Object { Hash "$Work\$_" })))
"$script:count checks, $script:fail failed"
if ($script:fail) { exit 1 }
