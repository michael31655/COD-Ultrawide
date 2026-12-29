# Tests the installer's file handling on copies, without showing its window. Starts no game program.
# Usage: installer.ps1 -Stock <folder with the original DLLs> -Work <empty scratch folder> -Build1 <folder with both DLLs, their .bak and config.cfg as test build 1 left them>
# The Windows registry is replaced by a stand-in. Nothing outside -Work is written.
param([Parameter(Mandatory)][string]$Stock, [Parameter(Mandatory)][string]$Work, [Parameter(Mandatory)][string]$Build1)
$ErrorActionPreference = 'Stop'
if (Test-Path $Work) { Remove-Item $Work -Recurse -Force }; New-Item -ItemType Directory $Work | Out-Null
Copy-Item "$PSScriptRoot\..\bin\COD1-Ultrawide-patcher.exe" $Work
$C = 'cgamex86.dll'; $U = 'uix86.dll'
$others = 'CoDSP.exe','gamex86.dll','uo_cgamex86.dll','uo_uix86.dll'   # stand-ins, to see that nothing else changes
foreach ($n in $others) { Set-Content "$Work\$n" "stand-in $n" }
New-Item -ItemType Directory "$Work\Main","$Work\uo" | Out-Null
foreach ($n in 'Main\config_mp.cfg','uo\uoconfig.cfg') { Set-Content "$Work\$n" 'seta r_mode "4"'; $others += $n }
$latin = [Text.Encoding]::GetEncoding(28591); $cfgFile = "$Work\Main\config.cfg"; $cfg = [IO.File]::ReadAllText("$Build1\config.cfg", $latin); $record = 'COD-Ultrawide-COD1.settings'
$sc = [IO.File]::ReadAllBytes("$Stock\$C"); $su = [IO.File]::ReadAllBytes("$Stock\$U")
$flags = [Reflection.BindingFlags]'NonPublic,Static,Public'; $any = [Reflection.BindingFlags]'NonPublic,Public,Instance'
$asm = [Reflection.Assembly]::LoadFile("$Work\COD1-Ultrawide-patcher.exe"); $G = $asm.GetType('Game'); $W = $asm.GetType('MenuWindow')
$script:desk = [int[]]@(5120, 1440); $G.GetField('Screen', $flags).SetValue($null, [Func[int[]]] { ,[int[]]$script:desk })
function Call($m, $a = @()) { try { $G.GetMethod($m, $flags).Invoke($null, $a) } catch { 'ERR ' + $_.Exception.GetBaseException().Message } }
function Prop($p) { $G.GetProperty($p, $flags).GetValue($null) }
function Hash($f) { if (Test-Path -LiteralPath "$Work\$f") { (Get-FileHash -LiteralPath "$Work\$f").Hash } else { 'none' } }
$S = $asm.GetType('Settings'); $script:layer = ''; $script:scaled = $true; $script:layerFails = $false   # '' = no entry
$S.GetField('ReadLayer', $flags).SetValue($null, [Func[string, string]]{ param($e) if ($e -ne "$Work\CoDSP.exe") { throw 'wrong exe' }; $script:layer })
$S.GetField('WriteLayer', $flags).SetValue($null, [Action[string, string]]{ param($e, $v) if ($script:layerFails) { throw (New-Object IO.IOException 'registry refused') }; $script:layer = "$v" })
$S.GetField('ScalingInUse', $flags).SetValue($null, [Func[bool]]{ $script:scaled })
function Cfg { [IO.File]::ReadAllText($cfgFile, $latin) }
function PutCfg($t) { [IO.File]::WriteAllText($cfgFile, $t, $latin) }
function Val($n) { $m = [regex]::Matches((Cfg), "(?m)^seta $n ""([^""]*)"""); if ($m.Count) { $m[$m.Count - 1].Groups[1].Value } else { 'none' } }
function Video { ('r_mode','r_customwidth','r_customheight','r_fullscreen','r_ignorehwgamma' | ForEach-Object { Val $_ }) -join ' ' }
function Reset { $script:layer = ''; $script:scaled = $true; $script:layerFails = $false
  foreach ($n in $record, 'Main\config.cfg', 'Main\config.cfg.before-ultrawide') { if (Test-Path "$Work\$n") { (Get-Item "$Work\$n").IsReadOnly = $false; Remove-Item "$Work\$n" } }
  PutCfg $cfg
  foreach ($n in $C, $U, "$C.bak", "$U.bak") { if (Test-Path "$Work\$n") { Remove-Item "$Work\$n" -Recurse -Force } }
  [IO.File]::WriteAllBytes("$Work\$C", $sc); [IO.File]::WriteAllBytes("$Work\$U", $su); Call Detect | Out-Null }
$hc = '6E51C61F3780654CBAECDEF149810CCF3AB665AAEAFA5AE75A13F714ABC0F29B'; $hu = 'DD0738043C287A923357AFE53BF2084FDA8DD121ECE20FCD57828BF5D8C68A4E'
$script:fail = 0; $script:count = 0
function Check($name, $ok) { $script:count++; if (!$ok) { $script:fail++ }; "{0}  {1}" -f $(if ($ok) { 'ok  ' } else { 'FAIL' }), $name }
function Original { (Hash $C) -eq $hc -and (Hash $U) -eq $hu }
function Saved { (Hash "$C.bak") -eq $hc -and (Hash "$U.bak") -eq $hu }
function Clean { !(Get-ChildItem $Work -Recurse -Filter *.tmp) }
$otherHash = ($others | ForEach-Object { Hash $_ }) -join ','
$last = 7 - 0; $count = ($G.GetField('Choices', $flags).GetValue($null)).Count; $last = $count - 1

Check 'the copies are the stock files' ($(Reset; Original))
Check 'original game: not installed' ((Call Detect) -eq -1 -and !(Prop Outdated) -and !(Prop RestoreOnly))
Check 'looking makes no backup' ((Hash "$C.bak") -eq 'none' -and (Hash "$U.bak") -eq 'none')
$cur = -1; $seen = @{}
foreach ($i in @($last) + (0..($last - 1))) {
  $r = Call Change @([int]$cur, [int]$i, $false); $cur = $i
  Check "preset $i installed, both backups original" ($null -eq $r -and (Call Detect) -eq $i -and !(Prop Outdated) -and (Saved) -and !(Original))
  $size = (Call Size @([int]$i)) -split ' x '
  Check "and the game is set to $size" ((Video) -eq "-1 $($size[0]) $($size[1]) 1 1" -and $script:layer -eq '~ HIGHDPIAWARE')
  $b = [IO.File]::ReadAllBytes("$Work\$U"); $at = $latin.GetString($b).IndexOf('COD-ULTRAWIDE-S') + 16
  Check 'and the menu file holds the same size' ([BitConverter]::ToInt32($b, $at) -eq $size[0] -and [BitConverter]::ToInt32($b, $at + 4) -eq $size[1] -and [BitConverter]::ToInt32($b, $at + 8) -eq 0)
  [Array]::Clear($b, $at, 12); $seen[[BitConverter]::ToString([Security.Cryptography.SHA256]::Create().ComputeHash($b)) + (Hash $C)] = 1 }
Check 'presets differ only in the stored size' ($seen.Count -eq 1)
Check 'backups verified by the menu' ((Call CheckBackup @([int]$cur)) -eq $true)
Call Change @([int]$cur, [int]-1, $false) | Out-Null
Check 'undo gives the original bytes, settings and Windows entry, backups stay' ((Cfg) -ceq $cfg -and $script:layer -eq '' -and (Hash $record) -eq 'none' -and (Original) -and (Saved) -and (Call Detect) -eq -1)
Call Change @([int]-1, [int]$last, $false) | Out-Null; Check 'installing again with backups present' ((Call Detect) -eq $last -and (Saved))
Call Change @([int]$last, [int]-1, $false) | Out-Null; Check 'and undo again' (Original)

# Unknown files
foreach ($n in $C, $U) { Reset; $b = [IO.File]::ReadAllBytes("$Work\$n"); $b[0x5000] = $b[0x5000] -bxor 1; [IO.File]::WriteAllBytes("$Work\$n", $b); $odd = Hash $n
  Check "changed $n is refused" ("$(Call Detect)" -like "ERR Unknown version*$n*" -and "$(Call Change @([int]-1, [int]$last, $false))" -like 'ERR Unknown*' -and (Hash $n) -eq $odd -and (Hash "$C.bak") -eq 'none') }
Reset; Set-Content "$Work\$C" 'someone else''s file'; $odd = Hash $C
Check 'a foreign file is refused and kept' ("$(Call Change @([int]-1, [int]$last, $false))" -like 'ERR Unknown*' -and (Hash $C) -eq $odd -and (Hash $U) -eq $hu)
Reset; Call Change @([int]-1, [int]$last, $false) | Out-Null; Set-Content "$Work\$C" 'updated by Steam'; $odd = Hash $C
Check 'unknown file beside our other file: removal only' ((Call Detect) -eq $last -and (Prop RestoreOnly) -and "$(Call Change @([int]$last, [int]0, $false))" -like 'ERR Only Remove*')
$r = Call Change @([int]$last, [int]-1, $false); Check 'which restores ours and leaves the unknown file' ($null -eq $r -and (Hash $U) -eq $hu -and (Hash $C) -eq $odd)
Reset; Remove-Item "$Work\$U"; Check 'missing file asks for the right folder' ("$(Call Detect)" -like 'ERR Place COD1*')

# Half-installed, damaged, restored by Steam
Reset; Call Change @([int]-1, [int]$last, $false) | Out-Null; [IO.File]::WriteAllBytes("$Work\$C", $sc)
Check 'one file restored by Steam is noticed' ((Call Detect) -eq $last -and (Prop Outdated))
Call Change @([int]$last, [int]$last, $false) | Out-Null; Check 'and Update mod completes it' ((Call Detect) -eq $last -and !(Prop Outdated))
[IO.File]::WriteAllBytes("$Work\$C", $sc); Call Change @([int]$last, [int]-1, $false) | Out-Null; Check 'or Remove mod does' (Original)
foreach ($n in $C, $U) {   # the chosen size is stored in the menu file; without it the size of this screen is offered
  Reset; Call Change @([int]-1, [int]2, $false) | Out-Null; $b = [IO.File]::ReadAllBytes("$Work\$n"); $b[0x5000] = $b[0x5000] -bxor 1; [IO.File]::WriteAllBytes("$Work\$n", $b); $d = Call Detect
  Check "a damaged $n of ours is noticed" ($d -eq $(if ($n -eq $C) { 2 } else { Call Preferred }) -and (Prop Outdated)); $r = Call Change @([int]$d, [int]2, $false)
  Check "and replaced $r" ($null -eq $r -and (Call Detect) -eq 2 -and !(Prop Outdated) -and !(Prop SettingsChanged)) }
[IO.File]::WriteAllBytes("$Work\$C", $sc); [IO.File]::WriteAllBytes("$Work\$U", $su); Check 'both restored by Steam: our settings are still there, so Update and Remove are offered' ((Call Detect) -ge 0 -and (Prop Outdated))
$r = Call Change @([int](Call Detect), [int]-1, $false); Check 'and Remove mod puts the settings back' ($null -eq $r -and (Original) -and (Cfg) -ceq $cfg -and $script:layer -eq '' -and (Call Detect) -eq -1)

# Test build 1 to test build 2, with the files as they are on the test PC
function OldBuild { Reset; foreach ($n in $C, $U) { Copy-Item "$Build1\$n" "$Work\$n" -Force; Copy-Item "$Build1\$n.bak" "$Work\$n.bak" -Force } }
OldBuild; $d = Call Detect; Check 'build 1 is recognised' ($d -ge 0 -and (Prop Outdated) -and !(Prop RestoreOnly) -and (Hash $C) -ne $hc)
$r = Call Change @([int]$d, [int]$last, $false); Check "build 1 updated in one step $r" ($null -eq $r -and (Call Detect) -eq $last -and !(Prop Outdated) -and !(Prop SettingsChanged) -and (Saved) -and (Video) -eq '-1 5120 1440 1 1')
Call Change @([int]$last, [int]-1, $false) | Out-Null; Check 'then removed: original files and settings' ((Original) -and (Cfg) -ceq $cfg -and $script:layer -eq '')
OldBuild; $d = Call Detect; $r = Call Change @([int]$d, [int]-1, $false); Check 'build 1 removed directly' ($null -eq $r -and (Original) -and (Cfg) -ceq $cfg -and (Call Detect) -eq -1)

# The settings file
Reset; Call Change @([int]-1, [int]$last, $false) | Out-Null
$want = $cfg; foreach ($p in @(@('r_mode','-1'), @('r_customwidth','5120'), @('r_customheight','1440'), @('r_fullscreen','1'), @('r_ignorehwgamma','1'), @('com_hunkmegs','256'))) { $want = $want -replace "(?m)^seta $($p[0]) ""[^""]*""", "seta $($p[0]) ""$($p[1])""" }
Check 'only the six lines change' ((Cfg) -ceq $want -and $want -cne $cfg); Check 'the former file is kept as a copy' ([IO.File]::ReadAllText("$cfgFile.before-ultrawide", $latin) -ceq $cfg)
PutCfg (((Cfg) + "bind K ""+melee""`n") -replace 'seta r_mode "-1"', 'seta r_mode "8"')
Check 'another mode picked in the game is noticed' ((Call Detect) -eq $last -and (Prop SettingsChanged) -and !(Prop Outdated))
Call Change @([int]$last, [int]-1, $false) | Out-Null
Check 'undo keeps later changes and binds' ((Video) -eq '8 1600 1024 0 0' -and (Cfg).Contains('bind K "+melee"'))
Reset; Call Change @([int]-1, [int]$last, $false) | Out-Null; PutCfg ((Cfg) -replace 'seta r_mode "-1"', 'seta r_mode "8"')
$r = Call Change @([int]$last, [int]$last, $false); Check 'Set size again' ($null -eq $r -and (Video) -eq '-1 5120 1440 1 1' -and !(Prop SettingsChanged)); Call Change @([int]$last, [int]-1, $false) | Out-Null
Check 'and undo then gives the last own choice' ((Video) -eq '8 1600 1024 0 0')
Reset; Call Change @([int]-1, [int]$last, $true) | Out-Null; Check 'borderless is stored and set' ((Prop Borderless) -and (Video) -eq '-1 5120 1440 0 1' -and !(Prop SettingsChanged))
Call Change @([int]$last, [int]$last, $false) | Out-Null; Check 'and can be switched off' (!(Prop Borderless) -and (Video) -eq '-1 5120 1440 1 1'); Call Change @([int]$last, [int]-1, $false) | Out-Null; Check 'undo after that' ((Cfg) -ceq $cfg)
Reset; Remove-Item $cfgFile; $r = Call Change @([int]-1, [int]$last, $false); Check 'no settings file yet: installs, makes none' ($null -eq $r -and (Call Detect) -eq $last -and !(Prop SettingsChanged) -and !(Test-Path $cfgFile))
Check 'removing before the first start' ($null -eq (Call Change @([int]$last, [int]-1, $false)) -and !(Test-Path $cfgFile) -and (Original))
Call Change @([int]-1, [int]$last, $false) | Out-Null; PutCfg $want; Call Change @([int]$last, [int]-1, $false) | Out-Null; Check 'removing after the first start gives the game''s defaults' ((Video) -eq '3 1600 1024 1 0')
foreach ($form in @(@('Windows line ends', $cfg.Replace("`n", "`r`n")), @('odd characters', ($cfg + "seta name ""$([char]0xE9)$([char]0xFF)$([char]0x81)""`n")), @('no line end at the end', $cfg.TrimEnd("`n")), @('empty', ''),
  @('a line twice', ($cfg + "seta r_mode ""6""`n")), @('no quotes, tabs', $cfg.Replace('seta r_mode "10"', "seta`tr_mode`t10")))) {
  Reset; PutCfg $form[1]; $r = Call Change @([int]-1, [int]$last, $false); $ok = $null -eq $r -and (Call Detect) -eq $last -and !(Prop SettingsChanged); Call Change @([int]$last, [int]-1, $false) | Out-Null
  Check "settings file, $($form[0]): round trip $r" ($ok -and (Cfg).TrimEnd("`n") -ceq $form[1].TrimEnd("`n")) }
# The game's memory pool
Reset; Call Change @([int]-1, [int]$last, $false) | Out-Null; Check 'pool is 256' ((Val 'com_hunkmegs') -eq '256'); PutCfg ((Cfg) -replace 'com_hunkmegs "256"', 'com_hunkmegs "128"'); Check 'a smaller pool is noticed' ((Call Detect) -eq $last -and (Prop SettingsChanged))
Call Change @([int]$last, [int]$last, $false) | Out-Null; Check 'and set again' ((Val 'com_hunkmegs') -eq '256' -and (Call Detect) -eq $last -and !(Prop SettingsChanged)); Call Change @([int]$last, [int]-1, $false) | Out-Null; Check 'undo gives 128' ((Cfg) -ceq $cfg)
Reset; $big = $cfg -replace 'com_hunkmegs "128"', 'com_hunkmegs "512"'; PutCfg $big; Call Change @([int]-1, [int]$last, $false) | Out-Null; Check 'a larger pool of the player''s own stays' ((Val 'com_hunkmegs') -eq '512' -and (Call Detect) -eq $last -and !(Prop SettingsChanged)); Call Change @([int]$last, [int]-1, $false) | Out-Null; Check 'also after undo' ((Cfg) -ceq $big)
Reset; Call Change @([int]-1, [int]$last, $false) | Out-Null; $six = [IO.File]::ReadAllText("$Work\$record"); [IO.File]::WriteAllText("$Work\$record", ($six -replace "com_hunkmegs[^\n]*\n", '')); PutCfg ((Cfg) -replace 'com_hunkmegs "256"', 'com_hunkmegs "128"')
Check 'settings of build 3 are recognised' ($six -match 'com_hunkmegs' -and (Call Detect) -eq $last -and (Prop SettingsChanged)); $r = Call Change @([int]$last, [int]$last, $false); Check "and completed $r" ($null -eq $r -and (Val 'com_hunkmegs') -eq '256' -and [IO.File]::ReadAllText("$Work\$record") -ceq $six); Call Change @([int]$last, [int]-1, $false) | Out-Null; Check 'undo after that' ((Cfg) -ceq $cfg)
Reset; (Get-Item $cfgFile).IsReadOnly = $true; $r = "$(Call Change @([int]-1, [int]$last, $false))"; Check "read-only settings file: $r" ($r -like 'ERR config.cfg is read-only*' -and (Original) -and (Cfg) -ceq $cfg -and (Hash $record) -eq 'none')
Reset; $lock = [IO.File]::Open($cfgFile, 'Open', 'Read', 'Read'); $r = "$(Call Change @([int]-1, [int]$last, $false))"; $lock.Close(); Check 'settings file in use' ($r -like 'ERR Windows would not open config.cfg*' -and (Original))
Reset; $script:layerFails = $true; $r = "$(Call Change @([int]-1, [int]$last, $false))"; Check "a late failure puts everything back: $r" ($r -like 'ERR *registry refused*' -and (Original) -and (Cfg) -ceq $cfg -and (Hash $record) -eq 'none')
Reset; Call Change @([int]-1, [int]$last, $false) | Out-Null; Set-Content "$Work\$record" 'x'; $was = Cfg; $r = "$(Call Change @([int]$last, [int]-1, $false))"; Check 'a damaged record changes nothing' ($r -like 'ERR *is damaged*' -and (Cfg) -ceq $was -and !(Original))

# Windows scaling entry (stand-in)
Reset; $script:scaled = $false; Call Change @([int]-1, [int]$last, $false) | Out-Null; Check 'no scaling: no Windows entry' ($script:layer -eq '' -and !(Prop SettingsChanged))
Reset; $script:layer = '~ RUNASADMIN HIGHDPIAWARE'; Call Change @([int]-1, [int]$last, $false) | Out-Null; Call Change @([int]$last, [int]-1, $false) | Out-Null; Check 'an entry that was there stays' ($script:layer -eq '~ RUNASADMIN HIGHDPIAWARE')
Reset; $script:layer = '~ WIN7RTM DPIUNAWARE'; Call Change @([int]-1, [int]$last, $false) | Out-Null; $a = $script:layer; Call Change @([int]$last, [int]-1, $false) | Out-Null; Check "other flags are kept [$a]" ($a -eq '~ WIN7RTM HIGHDPIAWARE' -and $script:layer -eq '~ WIN7RTM DPIUNAWARE')
Reset; Call Change @([int]-1, [int]$last, $false) | Out-Null; $script:layer = '~ HIGHDPIAWARE WIN7RTM'; Call Change @([int]$last, [int]-1, $false) | Out-Null; Check "a flag added later stays [$script:layer]" ($script:layer -eq '~ WIN7RTM')

# A screen whose size is not in the list
foreach ($t in @(2560,720,'32:9'), @(3440,968,'32:9'), @(5760,1620,'32:9'), @(3440,1080,'3.19:1'), @(3840,1620,'21:9')) {
  $script:desk = [int[]]@($t[0], $t[1]); Reset; $i = Call Preferred; $all = $G.GetField('Choices', $flags).GetValue($null)
  $r = Call Change @([int]-1, [int]$i, $false); $b = [IO.File]::ReadAllBytes("$Work\$U"); $at = $latin.GetString($b).IndexOf('COD-ULTRAWIDE-S') + 16
  $good = $null -eq $r -and "$($all[$i])" -like "$($t[2]) *$($t[0]) x $($t[1])    (this screen)" -and (Cfg) -match "(?m)^seta r_customwidth ""$($t[0])""" -and (Cfg) -match "(?m)^seta r_customheight ""$($t[1])""" -and [BitConverter]::ToInt32($b, $at) -eq $t[0] -and [BitConverter]::ToInt32($b, $at + 4) -eq $t[1]
  Copy-Item "$Work\COD1-Ultrawide-patcher.exe" "$Work\again$i.exe"; $again = [Reflection.Assembly]::LoadFile("$Work\again$i.exe")   # the installer opened again, on another monitor
  $again.GetType('Settings').GetField('ScalingInUse', $flags).SetValue($null, [Func[bool]] { $false }); $again = $again.GetType('Game'); $again.GetField('Screen', $flags).SetValue($null, [Func[int[]]] { ,[int[]]@(3440, 1440) })
  $now = $again.GetMethod('Detect', $flags).Invoke($null, @()); $still = $again.GetField('Choices', $flags).GetValue($null)[$now]
  $still = $still.Width -eq $t[0] -and $still.Height -eq $t[1] -and !$again.GetProperty('Outdated', $flags).GetValue($null) -and !$again.GetProperty('SettingsChanged', $flags).GetValue($null)
  $r = Call Change @([int]$i, [int]-1, $false); Check "own size [$($all[$i])]: offered, installed, still known on another monitor, removed $r" ($good -and $still -and $null -eq $r -and (Original) -and (Cfg) -ceq $cfg) }
foreach ($t in @(1920,1080), @(1920,1200), @(5760,1080), @(0,0)) { $script:desk = [int[]]$t; $was = $G.GetField('Choices', $flags).GetValue($null).Count; Call Detect | Out-Null
  Check "a screen of $t adds nothing, 5120 x 1440 is offered" ($G.GetField('Choices', $flags).GetValue($null).Count -eq $was -and (Call Size @([int](Call Preferred))) -eq '5120 x 1440') }
$script:desk = [int[]]@(5120, 1440)

# Backups
Reset; Set-Content "$Work\$C.bak" 'not ours'; $odd = Hash "$C.bak"
Check 'a foreign .bak stops the install and is kept' ("$(Call Change @([int]-1, [int]$last, $false))" -like 'ERR cgamex86.dll.bak is not*' -and (Original) -and (Hash "$C.bak") -eq $odd)
Reset; New-Item -ItemType Directory "$Work\$U.bak" | Out-Null
Check 'a folder named .bak stops the install' ("$(Call Change @([int]-1, [int]$last, $false))" -like 'ERR A folder*' -and (Original))
Reset; Call Change @([int]-1, [int]$last, $false) | Out-Null; Remove-Item "$Work\$C.bak"; $was = Hash $C
Check 'undo without a backup changes nothing' ("$(Call Change @([int]$last, [int]-1, $false))" -like 'ERR The backup cgamex86*' -and (Hash $C) -eq $was -and (Hash $U) -ne $hu)

# Locked and read-only files: the two files stay a pair
foreach ($n in $C, $U) {
  Reset; $lock = [IO.File]::Open("$Work\$n", 'Open', 'Read', 'Read'); $r = "$(Call Change @([int]-1, [int]$last, $false))"; $lock.Close()
  Check "locked $n on install: $r" ($r -like "ERR Windows would not change $n*" -and (Original))
  Call Change @([int]-1, [int]$last, $false) | Out-Null; $a = (Hash $C) + (Hash $U)
  $lock = [IO.File]::Open("$Work\$n", 'Open', 'Read', 'Read'); $r = "$(Call Change @([int]$last, [int]-1, $false))"; $lock.Close()
  Check "locked $n on undo" ($r -like "ERR Windows would not change $n*" -and ((Hash $C) + (Hash $U)) -eq $a) }
Reset; (Get-Item "$Work\$U").IsReadOnly = $true; $r = "$(Call Change @([int]-1, [int]$last, $false))"; (Get-Item "$Work\$U").IsReadOnly = $false
Check 'read-only file: still a pair' (($r -like 'ERR*' -and (Original)) -or ($r -eq '' -and (Call Detect) -eq $last))
Reset; $r = "$(Call Change @([int]2, [int]$last, $false))"; Check 'a folder changed since the window opened is caught' ($r -like 'ERR The game folder changed*' -and (Original))
Check 'no temporary files left' (Clean)
Check 'no other file was touched' ((($others | ForEach-Object { Hash $_ }) -join ',') -eq $otherHash)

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
Reset; $o = Window; Screen $o 'original game' $false 'Install mod' $true 'Installs the HUD*'
Check '5120 x 1440 is preselected' ((Field $o list).SelectedIndex -eq $last)
Click $o $last; Screen $o 'after install' $true 'Installed' $false 'Mod installed: 5120 x 1440, fullscreen. Start the game normally*'
$o = Window; Screen $o 'reopened' $true 'Installed' $false 'Ready: 5120 x 1440*'
(Field $o list).SelectedIndex = 1; Screen $o 'another preset picked' $true 'Change preset' $true '*'
Click $o 1; Screen $o 'preset changed' $true 'Installed' $false 'Mod installed: 5120 x 2160*'
(Field $o borderless).Checked = $true; Screen $o 'borderless ticked' $true 'Change preset' $true '*'; Click $o 1; Screen $o 'borderless installed' $true 'Installed' $false 'Mod installed: 5120 x 2160, borderless*'
$o = Window; Check 'borderless is still ticked after reopening' ((Field $o borderless).Checked)
PutCfg ((Cfg) -replace 'seta r_mode "-1"', 'seta r_mode "8"'); $o = Window; Screen $o 'other mode picked in the game' $true 'Set size again' $true 'The game is now set*'; Click $o 1
[IO.File]::WriteAllBytes("$Work\$C", $sc); $o = Window; Screen $o 'half installed' $true 'Update mod' $true '*incomplete*'
Click $o -1; Screen $o 'after Remove mod' $false 'Install mod' $true 'Mod removed*'; Check 'and the files are original' (Original)
OldBuild; $o = Window; Screen $o 'build 1 installed' $true 'Update mod' $true '*another version*'; Check '5120 x 1440 is preselected over build 1' ((Field $o list).SelectedIndex -eq $last)
Click $o $last; Screen $o 'after Update mod' $true 'Installed' $false 'Mod installed: 5120 x 1440, fullscreen*'
Reset; Remove-Item $cfgFile; $o = Window; Click $o $last; Screen $o 'no settings file yet' $true 'Installed' $false '*first start restarts*'
Reset; Set-Content "$Work\$C" 'x'; $o = Window; Screen $o 'unknown file' $false 'Install mod' $false 'Unknown version*'
Reset; "$script:count checks, $script:fail failed"
if ($script:fail) { exit 1 }
