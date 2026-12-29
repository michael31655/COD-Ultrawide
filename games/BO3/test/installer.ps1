# Tests the installer on a made-up game folder. No game files are used and no window is shown.
param([string]$Work = (Join-Path ([IO.Path]::GetTempPath()) 'bo3-layer-installer'))
$ErrorActionPreference = 'Stop'
if (Get-Process BlackOps3 -ErrorAction SilentlyContinue) { throw 'Close the game first. The installer refuses to work while it runs.' }
if (Test-Path $Work) { Remove-Item $Work -Recurse -Force }; New-Item -ItemType Directory "$Work\players" | Out-Null
Set-Content "$Work\BlackOps3.exe" 'stand-in, never run'; Set-Content "$Work\players\save.cgp" 'save'
$ini = "$Work\players\config.ini"; $rec = "$Work\COD-Ultrawide-BO3-FOV.txt"; $latin = [Text.Encoding]::GetEncoding(28591)
# Same layout as the game's file, plus bytes and lines that must come through unchanged.
function Ini($v) { [IO.File]::WriteAllBytes($ini, $latin.GetBytes("//Frame rate cap (0 for none)`r`nMaxFPS = `"100`" // 0 to 1000`r`n//FOV = `"70`"`r`nFOV = `"$v`" // 65 to 120`r`nMyFOV = `"66`"`r`nName = `"$([char]0xE9)$([char]0xFF)`"`n`r`nLast = `"1`"")) }
function Is($v) { $a = [IO.File]::ReadAllBytes($ini); Ini $v; $same = (Compare-Object $a ([IO.File]::ReadAllBytes($ini)) -SyncWindow 0) -eq $null; [IO.File]::WriteAllBytes($ini, $a); $same }
Ini 80
Copy-Item "$PSScriptRoot\..\bin\BO3-Ultrawide-patcher.exe" $Work
$dll = (Get-FileHash "$PSScriptRoot\..\bin\d3d11.dll").Hash; $mod = "$Work\d3d11.dll"
$flags = [Reflection.BindingFlags]'NonPublic,Static,Public'; $any = [Reflection.BindingFlags]'NonPublic,Public,Instance'
$N = [Reflection.Assembly]::LoadFile("$Work\BO3-Ultrawide-patcher.exe").GetType('Game')
function Call($m, $a = @()) { try { $N.GetMethod($m, $flags).Invoke($null, $a) } catch { 'ERR ' + $_.Exception.GetBaseException().Message } }
function Prop($p) { $N.GetProperty($p, $flags).GetValue($null) }
function Hash($f) { if (Test-Path $f) { (Get-FileHash $f).Hash } else { 'none' } }
function Is2($v) { [IO.File]::ReadAllText($ini) -match ('(?m)^FOV = "' + $v + '"') }
$script:fail = 0; $script:count = 0
function Check($name, $ok) { $script:count++; if (!$ok) { $script:fail++ }; "{0}  {1}" -f $(if ($ok) { 'ok  ' } else { 'FAIL' }), $name }
$others = (Hash "$Work\BlackOps3.exe") + (Hash "$Work\players\save.cgp")
Check 'clean game, no mod' ((Call Detect) -eq -1)
Call Change @([int]-1,[int]0) | Out-Null; Check 'install' ((Hash $mod) -eq $dll -and (Call Detect) -eq 0 -and !(Prop Outdated))
Check 'the mod and the old value added, nothing else' (@(Get-ChildItem $Work -File).Count -eq 4 -and (Test-Path $rec) -and @(Get-ChildItem "$Work\players").Count -eq 2)
Check 'Field of View 80 becomes 120, every other byte stays' (Is 120)
$b = [IO.File]::ReadAllBytes($mod); $b[0x700] = $b[0x700] -bxor 1; [IO.File]::WriteAllBytes($mod, $b)
Check 'another build is noticed' ((Call Detect) -eq 0 -and (Prop Outdated))
Call Change @([int]0,[int]0) | Out-Null; Check 'and updated' ((Hash $mod) -eq $dll)
$lock = [IO.File]::Open($mod, 'Open', 'Read', 'Read'); $e = "$(Call Change @([int]0,[int]-1))"; $lock.Close(); Check "locked file: $e" ($e -like 'ERR Windows would not change d3d11.dll*' -and (Hash $mod) -eq $dll)
Call Change @([int]0,[int]-1) | Out-Null; Check 'remove' ((Hash $mod) -eq 'none')
Check 'Field of View is back to 80, no file left' ((Is 80) -and !(Test-Path $rec))
function Note { Prop Note }
function Install($from) { Call Change @([int]$from,[int]0) | Out-Null }; function Remove { Call Change @([int]0,[int]-1) | Out-Null }
Install -1; Ini 95; Install 0; $a = Is 120; Remove; Check 'an update keeps the value from before the mod' ($a -and (Is 80))
Install -1; Ini 95; Remove; Check "the player's own change stays: $(Note)" ((Is 95) -and !(Test-Path $rec))
Ini 120; Install -1; Check "already 120: $(Note)" ((Is 120) -and !(Test-Path $rec)); Remove; Check "and stays: $(Note)" (Is 120)
Ini 80; Install -1; Remove-Item $mod; Install -1; Remove; Check 'mod file deleted by hand, then installed again' (Is 80)
Ini 80; Install -1; Remove-Item $mod; Ini 90; Install -1; Remove; Check 'a newer value replaces an old note' (Is 90)
Ini '77.5'; Install -1; $a = Is 120; Remove; Check 'a value with decimals' ($a -and (Is '77.5'))
Ini 80; Set-ItemProperty $ini IsReadOnly $true; Install -1; Check "read-only settings: $(Note)" ((Hash $mod) -eq $dll -and (Is2 80) -and (Note) -like '*could not be changed*'); Remove; Set-ItemProperty $ini IsReadOnly $false; Check 'and removed again' ((Is 80) -and !(Test-Path $rec))
Install -1; Set-ItemProperty $ini IsReadOnly $true; Remove; Check "read-only on removal: $(Note)" ((Hash $mod) -eq 'none' -and (Note) -like '*It was 80*' -and (Test-Path $rec)); Set-ItemProperty $ini IsReadOnly $false; Remove-Item $rec
Remove-Item $ini; Install -1; Check "no settings file yet: $(Note)" ((Hash $mod) -eq $dll -and !(Test-Path $ini) -and (Note) -like '*not set yet*'); Remove
foreach ($odd in 'no such line', "FOV = `"80`"`r`nFOV = `"90`"", 'FOV = "abc"') { [IO.File]::WriteAllText($ini, $odd); Install -1; Check "unknown settings are left alone: $(Note)" ([IO.File]::ReadAllText($ini) -eq $odd -and (Hash $mod) -eq $dll -and !(Test-Path $rec)); Remove }
Ini 80
Copy-Item "$env:WINDIR\System32\d3d11.dll" $mod; $f = Hash $mod
Check 'Remove refuses it too' ("$(Call Change @([int]0,[int]-1))" -like 'ERR Another mod*' -and (Hash $mod) -eq $f)
Check 'a foreign d3d11.dll is refused and kept' ("$(Call Detect)" -like 'ERR Another mod*' -and "$(Call Change @([int]-1,[int]0))" -like 'ERR Another mod*' -and (Hash $mod) -eq $f); Remove-Item $mod
New-Item -ItemType Directory "$Work\run" | Out-Null; Copy-Item "$env:WINDIR\System32\PING.EXE" "$Work\run\BlackOps3.exe"
$p = Start-Process "$Work\run\BlackOps3.exe" '-n 20 127.0.0.1' -WindowStyle Hidden -PassThru; Start-Sleep -Milliseconds 500
Check 'refuses while the game runs' ("$(Call Change @([int]-1,[int]0))" -like 'ERR Close Black Ops III*' -and (Hash $mod) -eq 'none'); $p.Kill(); $p.WaitForExit()
Add-Type -AssemblyName System.Windows.Forms, System.Drawing
$W = $N.Assembly.GetType('MenuWindow')
function Field($o, $f) { $W.GetField($f, $any).GetValue($o) }
function Window { [Activator]::CreateInstance($W, $any, $null, @(), $null) }
function Click($o, $sel) { $W.GetMethod('RunChange', $any).Invoke($o, @([int]$sel)) | Out-Null }
function Screen($o, $label, $leftOn, $right, $rightOn, $msg) {
  $a = Field $o apply; $r = Field $o restore; $s = Field $o state; $m = Field $o message; $b = Field $o backupStatus; $fits = $true
  foreach ($l in $s, $b) { if ([Windows.Forms.TextRenderer]::MeasureText($l.Text, $l.Font).Width -gt ($l.Width - $l.Padding.Horizontal)) { $fits = $false } }
  if ([Windows.Forms.TextRenderer]::MeasureText($m.Text, $m.Font, (New-Object Drawing.Size ($m.Width - 6), 0), 'WordBreak').Height -gt $m.Height) { $fits = $false }
  Check "screen, $label [$($s.Text)] [$($b.Text)] [$($a.Text)]" ($fits -and $r.Enabled -eq $leftOn -and $a.Text -eq $right -and $a.Enabled -eq $rightOn -and $m.Text -like $msg) }
$o = Window; Screen $o 'first opened' $false 'Install mod' $true 'Install adds d3d11.dll and sets*'
Click $o 0; Screen $o 'after Install mod' $true 'Installed' $false 'Mod installed. Field of View was 80 and is now 120.*'
$o = Window; Screen $o 'reopened' $true 'Installed' $false 'Field of View is 120*'
Ini 85; $o = Window; Screen $o 'view changed' $true 'Set view to 120' $true 'Field of View is 85*'; Click $o 0; Screen $o 'after Set view' $true 'Installed' $false 'Mod installed. Field of View was 85*'
Remove-Item $ini; $o = Window; Screen $o 'no settings file' $true 'Installed' $false 'Field of View is not set yet*'; [IO.File]::WriteAllText($ini, 'x'); $o = Window; Screen $o 'unknown settings' $true 'Installed' $false 'Set Field of View to 120*'; Ini 120
[IO.File]::WriteAllBytes($mod, $b); $o = Window; Screen $o 'another build' $true 'Update mod' $true '*'
Click $o 0; Screen $o 'after Update mod' $true 'Installed' $false 'Mod installed*'
Click $o -1; Screen $o 'after Remove mod' $false 'Install mod' $true 'Mod removed. Field of View is back to 80.*'
[IO.File]::WriteAllText($mod, 'someone else'); $o = Window; $m = Field $o message
Check "screen, another mod [$($m.Text)]" ($m.Text -like 'Another mod is using d3d11.dll*dxgi.dll.' -and !(Field $o apply).Enabled -and !(Field $o restore).Enabled -and [Windows.Forms.TextRenderer]::MeasureText($m.Text, $m.Font, (New-Object Drawing.Size ($m.Width - 6), 0), 'WordBreak').Height -le $m.Height); Remove-Item $mod
foreach ($old in Get-ChildItem "$PSScriptRoot\..\archive\test*\d3d11.dll" -ErrorAction SilentlyContinue) { Copy-Item $old $mod; $o = Window; $before = (Field $o apply).Text; Click $o 0; Check "$($old.Directory.Name) is updated" ($before -eq 'Update mod' -and (Field $o apply).Text -eq 'Installed'); Remove-Item $mod }
if ($env:SHOT) { $o = Window; Click $o 0; $o = Window; $o.ShowInTaskbar = $false; $o.StartPosition = 'Manual'; $o.Location = New-Object Drawing.Point -32000, -32000; $o.Show(); $x = New-Object Drawing.Bitmap $o.Width, $o.Height; $o.DrawToBitmap($x, (New-Object Drawing.Rectangle 0, 0, $o.Width, $o.Height)); $x.Save($env:SHOT); $o.Close(); Remove-Item $mod }
Check 'EXE and saves unchanged, no temporary files' ($others -eq (Hash "$Work\BlackOps3.exe") + (Hash "$Work\players\save.cgp") -and !(Get-ChildItem $Work -Filter *.tmp))
"$script:count checks, $script:fail failed"
