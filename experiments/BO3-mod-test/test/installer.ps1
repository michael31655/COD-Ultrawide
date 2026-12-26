# Tests the installer's file handling and screens on a made-up game folder. The real game is not used and no window is shown.
param([string]$Work = (Join-Path ([IO.Path]::GetTempPath()) 'bo3-mod-installer'))
$ErrorActionPreference = 'Stop'
if (Get-Process BlackOps3 -ErrorAction SilentlyContinue) { throw 'Close the game first. The installer refuses to work while it runs.' }
if (Test-Path $Work) { Remove-Item $Work -Recurse -Force }
New-Item -ItemType Directory -Force $Work, "$Work\players", "$Work\mods\someone_else\zone" | Out-Null
$zone = "$Work\mods\cod_ultrawide_test\zone"; $built = "$PSScriptRoot\..\bin\zone"
Set-Content "$Work\BlackOps3.exe" 'stand-in, never run'
Set-Content "$Work\players\cp_savegame_offline_0.cgp" 'save'
Set-Content "$Work\mods\someone_else\zone\cp_mod.ff" 'other mod'
Copy-Item "$PSScriptRoot\..\bin\BO3-Ultrawide-patcher.exe" $Work
$flags = [Reflection.BindingFlags]'NonPublic,Static,Public'
$N = [Reflection.Assembly]::LoadFile("$Work\BO3-Ultrawide-patcher.exe").GetType('Game')
function Call($m, $a = @()) { try { $N.GetMethod($m, $flags).Invoke($null, $a) } catch { 'ERR ' + $_.Exception.GetBaseException().Message } }
function Change($from, $to) { Call Change @([int]$from, [int]$to) }
function Prop($p) { $N.GetProperty($p, $flags).GetValue($null) }
function Snapshot($dir) { if (Test-Path $dir) { @(Get-ChildItem $dir -Recurse -File | Sort-Object FullName | ForEach-Object { $_.FullName.Substring((Resolve-Path $dir).Path.Length) + '=' + (Get-FileHash $_.FullName).Hash }) -join "`n" } else { 'none' } }
$script:fail = 0; $script:count = 0
function Check($name, $ok) { $script:count++; if (!$ok) { $script:fail++ }; "{0}  {1}" -f $(if ($ok) { 'ok  ' } else { 'FAIL' }), $name }
function Others { (Get-FileHash "$Work\BlackOps3.exe").Hash + (Snapshot "$Work\players") + (Snapshot "$Work\mods\someone_else") }
$want = Snapshot $built; $others = Others

Check 'no mod at first' ((Call Detect) -eq -1)
Check 'install' ($null -eq (Change -1 0) -and (Snapshot $zone) -eq $want -and (Call Detect) -eq 0 -and !(Prop Outdated))
Check 'installing again is fine' ($null -eq (Change 0 0) -and (Snapshot $zone) -eq $want)
Check 'remove leaves no folder behind' ($null -eq (Change 0 -1) -and !(Test-Path "$Work\mods\cod_ultrawide_test") -and (Call Detect) -eq -1)
Check 'EXE, saves and the other mod are unchanged' ((Others) -eq $others)

# The copy placed by hand before this installer existed is the same set of files.
New-Item -ItemType Directory -Force (Split-Path $zone) | Out-Null; Copy-Item $built $zone -Recurse
Check 'a copy placed by hand is recognized' ((Call Detect) -eq 0 -and !(Prop Outdated))
Check 'and removed' ($null -eq (Change 0 -1) -and !(Test-Path "$Work\mods\cod_ultrawide_test"))
New-Item -ItemType Directory -Force (Split-Path $zone) | Out-Null; Copy-Item $built $zone -Recurse
Set-Content "$zone\cp_mod.ff" 'older build'
Check 'an older copy needs an update' ((Call Detect) -eq 0 -and (Prop Outdated))
Check 'and is updated' ($null -eq (Change 0 0) -and (Snapshot $zone) -eq $want -and !(Prop Outdated))
Remove-Item "$zone\cp_mod.ff"
Check 'a missing file is noticed and put back' ((Call Detect) -eq 0 -and (Prop Outdated) -and $null -eq (Change 0 0) -and (Snapshot $zone) -eq $want)
Remove-Item "$zone\workshop.json"
Check 'a missing info file is put back too' ((Prop Outdated) -or ((Call Detect) -eq 0 -and (Prop Outdated)))
Change 0 0 | Out-Null; Check 'and verified' ((Snapshot $zone) -eq $want)

# Files that are not ours.
Set-Content "$zone\console.log" 'made by the game'
Check 'an extra file is kept when removing' ($null -eq (Change 0 -1) -and (Test-Path "$zone\console.log") -and @(Get-ChildItem $zone).Count -eq 1 -and (Call Detect) -eq -1)
Check 'and does not stop a new install' ($null -eq (Change -1 0) -and (Call Detect) -eq 0)
Change 0 -1 | Out-Null; Remove-Item "$Work\mods\cod_ultrawide_test" -Recurse -Force
New-Item -ItemType Directory -Force $zone | Out-Null; Set-Content "$zone\workshop.json" '{ "FolderName": "not_ours" }'; Set-Content "$zone\cp_mod.ff" 'x'; $foreign = Snapshot $zone
Check 'a different mod in our folder is refused and kept' ("$(Call Detect)" -like 'ERR Another mod*' -and "$(Change -1 0)" -like 'ERR Another mod*' -and "$(Change 0 -1)" -like 'ERR Another mod*' -and (Snapshot $zone) -eq $foreign)
Remove-Item "$Work\mods\cod_ultrawide_test" -Recurse -Force
New-Item -ItemType Directory -Force "$Work\elsewhere\zone" | Out-Null; Set-Content "$Work\elsewhere\zone\cp_mod.ff" 'x'
New-Item -ItemType Junction -Path "$Work\mods\cod_ultrawide_test" -Target "$Work\elsewhere" | Out-Null
Check 'a folder link is refused and its target kept' ("$(Call Detect)" -like 'ERR Something else*' -and "$(Change 0 -1)" -like 'ERR Something else*' -and (Test-Path "$Work\elsewhere\zone\cp_mod.ff"))
[IO.Directory]::Delete("$Work\mods\cod_ultrawide_test")

# Changes while the window is open, locked files, the running game.
Call Detect | Out-Null; Change -1 0 | Out-Null
Check 'a folder changed since the window opened is caught' ("$(Change -1 0)" -like 'ERR The game folder changed*')
$lock = [IO.File]::Open("$zone\cp_mod.ff", 'Open', 'Read', 'Read'); $e = "$(Change 0 -1)"; $lock.Close()
Check "locked file: $e" ($e -like 'ERR Windows would not change cp_mod.ff*' -and (Test-Path "$zone\cp_mod.ff") -and (Test-Path "$zone\workshop.json"))
Check 'the half-removed mod can be repaired' ((Call Detect) -eq 0 -and (Prop Outdated) -and $null -eq (Change 0 0) -and (Snapshot $zone) -eq $want)
Copy-Item "$env:WINDIR\System32\PING.EXE" "$Work\running.exe"; New-Item -ItemType Directory "$Work\run" | Out-Null; Move-Item "$Work\running.exe" "$Work\run\BlackOps3.exe"
$p = Start-Process "$Work\run\BlackOps3.exe" '-n 30 127.0.0.1' -WindowStyle Hidden -PassThru; Start-Sleep -Milliseconds 500
$e = "$(Change 0 -1)"; $p.Kill(); $p.WaitForExit()
Check 'refuses while the game runs' ($e -like 'ERR Close Black Ops III*' -and (Snapshot $zone) -eq $want)
Rename-Item "$Work\BlackOps3.exe" 'away.exe'
Check 'wrong folder with the mod: removal only' ((Call Detect) -eq 0 -and (Prop RestoreOnly) -and "$(Change 0 0)" -like 'ERR Only Remove*' -and $null -eq (Change 0 -1))
Check 'wrong folder without the mod says where to put it' ("$(Call Detect)" -like 'ERR Place BO3-Ultrawide-patcher.exe*')
Rename-Item "$Work\away.exe" 'BlackOps3.exe'
Rename-Item "$Work\mods" 'mods-away'
Check 'works without a mods folder, and removes the one it made' ($null -eq (Change -1 0) -and (Snapshot $zone) -eq $want -and $null -eq (Change 0 -1) -and !(Test-Path "$Work\mods"))
Rename-Item "$Work\mods-away" 'mods'
Check 'no temporary files left' (!(Get-ChildItem $Work -Recurse -Filter *.tmp))

# The real window, built but never shown: buttons, texts and whether every text fits.
Add-Type -AssemblyName System.Windows.Forms, System.Drawing
$W = $N.Assembly.GetType('MenuWindow'); $any = [Reflection.BindingFlags]'NonPublic,Public,Instance'
function Field($o, $f) { $W.GetField($f, $any).GetValue($o) }
function Screen($o, $label, $leftOn, $right, $rightOn, $msg) {
  $a = Field $o apply; $r = Field $o restore; $s = Field $o state; $m = Field $o message; $b = Field $o backupStatus
  $fits = $true
  foreach ($l in $s, $b) { if ([Windows.Forms.TextRenderer]::MeasureText($l.Text, $l.Font).Width -gt ($l.Width - $l.Padding.Horizontal)) { $fits = $false } }
  if ([Windows.Forms.TextRenderer]::MeasureText($m.Text, $m.Font, (New-Object Drawing.Size ($m.Width - 6), 0), 'WordBreak').Height -gt $m.Height) { $fits = $false }
  Check "screen, $label [$($s.Text)] [$($b.Text)] [$($a.Text)]" ($fits -and $r.Text -eq 'Remove mod' -and $r.Enabled -eq $leftOn -and $a.Text -eq $right -and $a.Enabled -eq $rightOn -and $m.Text -like $msg) }
function Window { [Activator]::CreateInstance($W, $any, $null, @(), $null) }
function Click($o, $sel) { $W.GetMethod('RunChange', $any).Invoke($o, @([int]$sel)) | Out-Null } # only used where it succeeds, so no message box
$o = Window; Screen $o 'first opened' $false 'Install mod' $true 'This test build looks for*'
$list = Field $o list; Check "one choice: $($list.Text)" ($list.Items.Count -eq 1 -and $list.Text -like 'Automatic*')
Click $o 0; Screen $o 'after Install mod' $true 'Installed' $false 'Mod installed. One more step*Mods*'
if ($o.IsHandleCreated -or $true) { $bmp = New-Object Drawing.Bitmap $o.Width, $o.Height; $o.CreateControl(); $o.DrawToBitmap($bmp, (New-Object Drawing.Rectangle 0, 0, $o.Width, $o.Height)); $bmp.Save("$Work\window.png") }
$o = Window; Screen $o 'reopened' $true 'Installed' $false 'Turn it on in the game*'
Set-Content "$zone\cp_mod.ff" 'older build'; $o = Window; Screen $o 'older build' $true 'Update mod' $true '*another build*'
Click $o 0; Screen $o 'after Update mod' $true 'Installed' $false 'Mod installed.*'
Click $o -1; Screen $o 'after Remove mod' $false 'Install mod' $true 'Mod removed.*'
Check 'EXE, saves and the other mod are still unchanged' ((Others) -eq $others)
"$script:count checks, $script:fail failed"
if ($script:fail) { exit 1 }
