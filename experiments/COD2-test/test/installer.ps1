# Tests the installer's file handling on copies, without opening its window.
# Usage: installer.ps1 -Stock <original gfx_d3d_x86_s.dll> -Work <empty scratch folder> [-Build1 <installer of test build 1>] [-Build2 <installer of test build 2>] [-Build3 <installer of test build 3>]
param([Parameter(Mandatory)][string]$Stock, [Parameter(Mandatory)][string]$Work, [string]$Build1, [string]$Build2, [string]$Build3)
$ErrorActionPreference = 'Stop'
New-Item -ItemType Directory -Force $Work | Out-Null
$name = 'gfx_d3d_x86_s.dll'; $file = "$Work\$name"; $bak = "$file.bak"
if (Get-ChildItem $Work) { throw 'Use an empty work folder.' }
$source = [IO.File]::ReadAllBytes($Stock)
$players = "$Work\main\players"; $record = "$Work\COD-Ultrawide-COD2.txt"
function Reset { [IO.File]::WriteAllBytes($file, $source); foreach ($p in $bak, "$Work\main", $record) { if (Test-Path $p) { Remove-Item $p -Recurse -Force } } }
Reset
Copy-Item "$PSScriptRoot\..\bin\COD2-Ultrawide-patcher.exe" $Work
$others = 'CoD2SP_s.exe','CoD2MP_s.exe','gfx_d3d_mp_x86_s.dll'
foreach ($o in $others) { Set-Content "$Work\$o" "marker $o" }
$flags = [Reflection.BindingFlags]'NonPublic,Static,Public'
$N = [Reflection.Assembly]::LoadFile("$Work\COD2-Ultrawide-patcher.exe").GetType('Game')
function Call($m, $a = @()) { try { $N.GetMethod($m, $flags).Invoke($null, $a) } catch { 'ERR ' + $_.Exception.GetBaseException().Message } }
function Hash($f) { if (Test-Path $f -PathType Leaf) { (Get-FileHash $f).Hash } else { 'none' } }
# A fixed display, so the result does not depend on this PC or on its monitor being on.
$listed = @(@(1920,1080,60), @(1920,1080,240), @(2560,1080,60), @(3440,1440,60), @(3440,1440,100), @(3840,1080,120), @(5120,1440,60), @(5120,1440,120), @(5120,1440,75))
function Display($modes, $desk) {
  $a = New-Object 'int[][]' $modes.Count; for ($k = 0; $k -lt $modes.Count; $k++) { $a[$k] = [int[]]$modes[$k] }
  $N.GetField('testModes', $flags).SetValue($null, $a); $N.GetField('testDesktop', $flags).SetValue($null, [int[]]$desk); $script:desk = [int[]]$desk }
$script:desk = [int[]]@(5120,1440); $N.GetField('Screen', $flags).SetValue($null, [Func[int[]]]{ ,[int[]]$script:desk[0..1] })
Display $listed @(5120,1440,120)
$script:fail = 0; $script:count = 0
function Check($label, $ok) { $script:count++; if (!$ok) { $script:fail++ }; "{0}  {1}" -f $(if ($ok) { 'ok  ' } else { 'FAIL' }), $label }
$orig = '5B364ADCA51D945E3AF2EC321BE0646B38CB61AD129849939ACA548D4EEFA584'
$ratios = @(@(2560,1080), @(5120,2160), @(3440,1440), @(3840,1600), @(3840,1200), @(5120,1600), @(3840,1080), @(7680,2160), @(5120,1440))
$otherHashes = $others | ForEach-Object { Hash "$Work\$_" }
$fixups = New-Object Collections.Generic.List[int]; $at = 0x1AC000
while ($at -lt 0x1AC000 + 0x13694) { $page = [BitConverter]::ToInt32($source, $at); $len = [BitConverter]::ToInt32($source, $at + 4)
  for ($k = $at + 8; $k -lt $at + $len; $k += 2) { $v = [BitConverter]::ToUInt16($source, $k); if ($v -ge 0x3000) { $fixups.Add($page + ($v -band 0xFFF)) } }; $at += $len }
# Expected file, worked out here and not taken from the installer.
function Patched($i) {
  $b = $source.Clone(); $r = [double]$ratios[$i][0] / $ratios[$i][1]
  [BitConverter]::GetBytes([float]$r).CopyTo($b, 0x116F4)
  $was = [BitConverter]::ToDouble($source, 0x19BF90); $want = [Math]::Atan([Math]::Tan($was) * $r * 9 / 16)
  $got = [BitConverter]::ToDouble([IO.File]::ReadAllBytes($file), 0x19BF90)
  if ([Math]::Abs($got - $want) -gt 1e-14) { return $false }
  [BitConverter]::GetBytes($got).CopyTo($b, 0x19BF90)
  if ($script:noMovie) { } else {   # the movie part: a call to 0x10B500 and 154 bytes there, tested in renderer.py
    $code = [IO.File]::ReadAllBytes($file)[0x10B500..0x10B599]; $sha = [Security.Cryptography.SHA256]::Create().ComputeHash([byte[]]$code)
    if ([BitConverter]::ToString($sha).Replace('-', '') -ne 'DEF0310205F2348368FD3BA2F5A3FAEC3AED724CE3D832214CE076F4815B84E9') { return $false }
    ([byte[]]$code).CopyTo($b, 0x10B500); [BitConverter]::GetBytes([int](0x10B500 - 0x2F686)).CopyTo($b, 0x2F682) }
  # New load address: 0x30000000 more in the header and at each place the relocation table lists. Only the top byte changes.
  $b[0x157] += 0x30; foreach ($at in $fixups) { $b[$at + 3] += 0x30 }
  [Convert]::ToBase64String($b) -ceq [Convert]::ToBase64String([IO.File]::ReadAllBytes($file)) }

Check 'the supplied file is the stock file' ((Hash $file) -eq $orig)
Check 'original is recognised, looking makes no backup' ((Call Detect) -eq -1 -and (Call CheckBackup @([int]-1)) -eq $false -and !(Test-Path $bak))
$cur = -1
foreach ($i in 8,0,1,2,3,4,5,6,7) { Display @(,@($ratios[$i][0],$ratios[$i][1],60)) @($ratios[$i][0],$ratios[$i][1],60); $e = Call Change @([int](Call Detect),[int]$i)
  Check "preset $i applied, only the two numbers, the movie part and the load address change $e" ((Patched $i) -and (Call Detect) -eq $i -and (Hash $bak) -eq $orig) }
$was = Hash $file
Check 'applying the same preset again changes nothing' ($null -eq (Call Change @([int]7,[int]7)) -and (Hash $file) -eq $was)
foreach ($i in 0..8) { Display @(,@($ratios[$i][0],$ratios[$i][1],60)) @($ratios[$i][0],$ratios[$i][1],60); Call Change @([int](Call Detect),[int]$i) | Out-Null; Call Change @([int]$i,[int]-1) | Out-Null
  Check "restore from preset $i is byte for byte" ((Hash $file) -eq $orig -and (Call Detect) -eq -1 -and (Hash $bak) -eq $orig) }
Display $listed @(5120,1440,120)
Check 'the backup is accepted again later' ((Call CheckBackup @([int]-1)) -eq $true -and $null -eq (Call Change @([int]-1,[int]8)) -and (Patched 8))

# The game's settings. The sample has the shape of a real config.cfg, with one byte outside ASCII.
$latin = [Text.Encoding]::GetEncoding(28591)
$cfg = "// generated by Call of Duty, do not modify`nunbindall`nbind W `"+forward`"`nbind F1 `"say r_mode`"`nseta cg_subtitlePosX `"120`"`nseta cg_subtitlePosY `"400`"`nseta name `"Zo$([char]0xEB)`"`nseta r_aspectRatio `"auto`"`nseta r_displayRefresh `"60 Hz`"`nseta r_fullscreen `"1`"`nseta r_mode `"1024x768`"`nseta r_mode_note `"1024x768`"`nseta sensitivity `"5`"`n"
$done = $cfg.Replace('"60 Hz"', '"120 Hz"').Replace('r_mode "1024x768"', 'r_mode "5120x1440"').Replace('PosX "120"', 'PosX "640"') + "seta logfile `"2`"`n"
function Put($who, $text) { New-Item -ItemType Directory -Force "$players\$who" | Out-Null; [IO.File]::WriteAllBytes("$players\$who\config.cfg", $latin.GetBytes($text)) }
function Get($who) { $latin.GetString([IO.File]::ReadAllBytes("$players\$who\config.cfg")) }
function Report { $N.GetField('Report', $flags).GetValue($null) }
Reset; [IO.File]::WriteAllBytes("$Work\__CoD2SP_s", [byte[]](4,97,0,0)); Set-Content "$Work\__CoD2MP_s" 'mp'; Put 'One' $cfg; Set-Content "$players\One\config_mp.cfg" 'seta r_mode "800x600"'; Set-Content "$players\active.txt" 'One'
$mp = Hash "$players\One\config_mp.cfg"; $act = Hash "$players\active.txt"
$e = Call Change @([int]-1,[int]8)
Check "settings: only the wanted lines change, one is added $e" ((Get 'One') -ceq $done -and (Report) -like 'Done. The game will start at 5120 x 1440, 120 Hz*')
Check 'a full copy of the former config is kept' ($latin.GetString([IO.File]::ReadAllBytes("$players\One\config.cfg.before-ultrawide")) -ceq $cfg)
Check 'the leftover of a campaign crash is removed, the multiplayer one is not' (!(Test-Path "$Work\__CoD2SP_s") -and (Test-Path "$Work\__CoD2MP_s"))
Check 'nothing left to do' ((Call SettingsToDo @([int]8)) -eq '' -and (Call SettingsToDo @([int]2)) -eq 'Set resolution')
Call Change @([int]8,[int]2) | Out-Null
Check 'switching to 3440 x 1440 sets that size and its best rate' ((Get 'One') -ceq $done.Replace('5120x1440','3440x1440').Replace('120 Hz','100 Hz').Replace('"640"','"373"'))
Call Change @([int]2,[int]-1) | Out-Null
Check 'undo after switching gives the former config byte for byte' ((Get 'One') -ceq $cfg -and !(Test-Path $record) -and (Hash $file) -eq $orig)
Call Change @([int]-1,[int]8) | Out-Null
Put 'One' ($done.Replace('bind W "+forward"', 'bind UPARROW "+forward"').Replace('sensitivity "5"', 'sensitivity "9"') + "seta cg_new `"1`"`n")
Call Change @([int]8,[int]-1) | Out-Null
Check 'undo keeps binds and settings changed since' ((Get 'One') -ceq ($cfg.Replace('bind W "+forward"', 'bind UPARROW "+forward"').Replace('sensitivity "5"', 'sensitivity "9"') + "seta cg_new `"1`"`n"))
Put 'One' $cfg; Call Change @([int]-1,[int]8) | Out-Null; Put 'One' $done.Replace('5120x1440', '1920x1080'); Call Change @([int]8,[int]-1) | Out-Null
Check 'undo keeps a resolution the player picked since' ((Get 'One') -ceq $cfg.Replace('r_mode "1024x768"', 'r_mode "1920x1080"') -and (Report) -like '*you changed yourself were kept*')
Put 'One' $cfg; Call Change @([int]-1,[int]8) | Out-Null; Put 'One' $done.Replace('5120x1440', '640x480')
Check 'settings the game reset are noticed' ((Call SettingsToDo @([int]8)) -eq 'Set resolution')
Call Change @([int]8,[int]8) | Out-Null; $again = (Get 'One') -ceq $done; Call Change @([int]8,[int]-1) | Out-Null
Check 'and set again, and undo then gives the last values the player had' ($again -and (Get 'One') -ceq $cfg.Replace('r_mode "1024x768"', 'r_mode "640x480"'))
Check 'multiplayer settings and the active profile are untouched' ((Hash "$players\One\config_mp.cfg") -eq $mp -and (Hash "$players\active.txt") -eq $act)
Reset; Put 'One' $cfg; Put 'Two' $cfg.Replace("`n", "`r`n"); New-Item -ItemType Directory "$players\Empty" | Out-Null
Call Change @([int]-1,[int]8) | Out-Null
Check 'every profile is set, Windows line endings stay' ((Get 'One') -ceq $done -and (Get 'Two') -ceq $done.Replace("`n", "`r`n") -and !(Get-ChildItem "$players\Empty"))
Call Change @([int]8,[int]-1) | Out-Null; Check 'and every profile is undone' ((Get 'One') -ceq $cfg -and (Get 'Two') -ceq $cfg.Replace("`n", "`r`n"))
Reset; Put 'One' $cfg.TrimEnd("`n"); Call Change @([int]-1,[int]8) | Out-Null
Check 'a last line without an ending is not joined to ours' ((Get 'One') -ceq $done)
Reset; $e = Call Change @([int]-1,[int]8)
Check 'no profile yet: file patched, player told what to do' ((Patched 8) -and (Report) -like '*start it once*' -and !(Test-Path $record) -and !(Test-Path "$Work\main"))
Reset; Put 'One' $cfg; Set-ItemProperty "$players\One\config.cfg" IsReadOnly $true; $e = Call Change @([int]-1,[int]8); Set-ItemProperty "$players\One\config.cfg" IsReadOnly $false
Check "read-only config: nothing changes. $e" ($e -like 'ERR Windows would not change config.cfg of profile One*' -and (Hash $file) -eq $orig -and (Get 'One') -ceq $cfg -and !(Test-Path $record))
Reset; Put 'One' $cfg; Set-Content $record 'a note'; $e = Call Change @([int]-1,[int]8)
Check 'a foreign file with the record name: nothing changes' ($e -like 'ERR COD-Ultrawide-COD2.txt is not*' -and (Hash $file) -eq $orig -and (Get 'One') -ceq $cfg)
Display @(@(1920,1080,60), @(2560,1440,60)) @(5120,1440,120); Reset; Put 'One' $cfg; Call Change @([int]-1,[int]8) | Out-Null
Check 'monitor asleep, size not listed: the desktop mode is used' ((Get 'One') -ceq $done)
Reset; Put 'One' $cfg; Call Change @([int]-1,[int]2) | Out-Null
Check 'no size of that shape: resolution left alone, player told' ((Get 'One') -ceq ($cfg.Replace('PosX "120"', 'PosX "373"') + "seta logfile `"2`"`n") -and (Report) -like '*lists no such resolution*')
Display $listed @(5120,1440,120)
foreach ($t in @(0,2560,1080,369), @(1,5120,2160,369), @(2,3440,1440,373), @(3,3840,1600,376), @(4,3840,1200,568), @(5,5120,1600,568), @(6,3840,1080,640), @(7,7680,2160,640), @(8,5120,1440,640)) {
  Display @(,@($t[1],$t[2],60)) @($t[1],$t[2],60); Reset; Put 'One' $cfg; Call Change @([int]-1,[int]$t[0]) | Out-Null; $x = [int]([regex]::Match((Get 'One'), 'PosX "(\d+)"').Groups[1].Value)
  $shift = $x - 120 - (240 * $t[1] / $t[2] - 320) # distance from the place the text has on 4:3
  Call Change @([int]$t[0],[int]-1) | Out-Null
  Check "subtitles at $($t[1]) x $($t[2]): $x, the 4:3 place, and undone" ($x -eq $t[3] -and [Math]::Abs($shift) -le $(if ($t[3] -eq 640) { 14 } else { 0.5 }) -and (Get 'One') -ceq $cfg) }
Display $listed @(5120,1440,120)
Reset; $bare = $cfg.Replace("seta cg_subtitlePosX `"120`"`n", ''); Put 'One' $bare; Call Change @([int]-1,[int]8) | Out-Null
$there = (Get 'One') -like '*cg_subtitlePosX "640"*'; Call Change @([int]8,[int]-1) | Out-Null
Check 'a config without a subtitle position gets one, and loses it on undo' ($there -and (Get 'One') -ceq $bare)
Reset; Put 'One' $cfg; Call Change @([int]-1,[int]8) | Out-Null; Put 'One' $done.Replace('"640"', '"500"')
Check 'a subtitle position changed since is left alone, no button for it' ((Call SettingsToDo @([int]8)) -eq '')
Call Change @([int]8,[int]-1) | Out-Null; Check 'also on undo' ((Get 'One') -ceq $cfg.Replace('PosX "120"', 'PosX "500"'))
Reset; Put 'One' $cfg; Call Change @([int]-1,[int]8) | Out-Null; Put 'One' $done.Replace('"120 Hz"', '"60 Hz"')
Check 'another refresh rate picked in the game is fine' ((Call SettingsToDo @([int]8)) -eq '')

# Choosing the size
Reset; Put 'One' $cfg; Call Change @([int]-1,[int]8) | Out-Null; $was = Hash $file; $e = Call Change @([int]8,[int]6)
Check "5120 x 1440 to 3840 x 1080: same game file, other resolution $e" ((Hash $file) -eq $was -and (Get 'One') -ceq $done.Replace('5120x1440', '3840x1080') -and (Call Detect) -eq 6 -and (Call SettingsToDo @([int]6)) -eq '')
Call Change @([int]6,[int]7) | Out-Null
Check 'a size Windows does not list: resolution left alone, player told' ((Get 'One') -ceq $done.Replace('5120x1440', '3840x1080') -and (Report) -like '*lists no such resolution*')
Call Change @([int](Call Detect),[int]-1) | Out-Null; Check 'and undone' ((Get 'One') -ceq $cfg -and (Hash $file) -eq $orig)
foreach ($t in @(2560,720,'32:9',640), @(3440,968,'32:9',640), @(5760,1620,'32:9',640), @(3840,1620,'21:9',369), @(3440,1080,'3.19:1',564), @(5120,2160,'21:9',369)) {
  $w, $h, $shape, $x = $t; Display @(@(1920,1080,60), @($w,$h,60), @($w,$h,144)) @($w,$h,60); Reset; Put 'One' $cfg
  Call Detect | Out-Null; $i = Call Preferred; $c = $N.GetField('Choices', $flags).GetValue($null)
  Call Change @([int]-1,[int]$i) | Out-Null; $b = [IO.File]::ReadAllBytes($file); $want = [Math]::Atan([Math]::Tan([BitConverter]::ToDouble($source, 0x19BF90)) * $w / $h * 9 / 16)
  $good = (Get 'One') -ceq $done.Replace('5120x1440', "${w}x$h").Replace('120 Hz', '144 Hz').Replace('"640"', "`"$x`"") -and [BitConverter]::ToSingle($b, 0x116F4) -eq [float]($w / $h) -and [Math]::Abs([BitConverter]::ToDouble($b, 0x19BF90) - $want) -lt 1e-7 -and (Call Detect) -eq $i
  Display $listed @(1920,1080,240); Copy-Item "$Work\COD2-Ultrawide-patcher.exe" "$Work\again$w-$h.exe"   # opened again, on another monitor
  $again = [Reflection.Assembly]::LoadFile("$Work\again$w-$h.exe").GetType('Game'); $again.GetField('Screen', $flags).SetValue($null, [Func[int[]]]{ ,[int[]]@(1920,1080) })
  $at = $again.GetMethod('Detect', $flags).Invoke($null, @()); $still = $again.GetField('Choices', $flags).GetValue($null)[$at]
  $still = $still.Width -eq $w -and $still.Height -eq $h -and !$again.GetProperty('Outdated', $flags).GetValue($null)
  Call Change @([int]$i,[int]-1) | Out-Null
  Check "this screen's own $w x $h [$($c[$i])]: offered, applied, still known on another monitor, undone" ($c[$i].Width -eq $w -and $c[$i].Height -eq $h -and "$($c[$i])" -like "$shape *" -and $good -and $still -and (Hash $file) -eq $orig -and (Get 'One') -ceq $cfg) }
foreach ($t in @(1920,1080), @(1920,1200), @(5760,1080), @(0,0)) { Display $listed @($t[0],$t[1],60); $before = $N.GetField('Choices', $flags).GetValue($null).Count; Call Detect | Out-Null
  Check "a screen of $($t[0]) x $($t[1]) adds nothing, 5120 x 1440 is offered" ($N.GetField('Choices', $flags).GetValue($null).Count -eq $before -and (Call Preferred) -eq 8) }
Display @(,@(2560,720,60)) @(2560,720,60); Reset; Put 'One' $cfg; Call Detect | Out-Null; Call Change @([int]-1,[int](Call Preferred)) | Out-Null; Put 'One' $cfg; Display $listed @(3440,1440,100)
Check 'settings and screen both changed: still ours, can be restored' ((Call Detect) -ge 0 -and $null -eq (Call Change @([int](Call Detect),[int]-1)) -and (Hash $file) -eq $orig)
Display $listed @(5120,1440,120)
if ($Build3) {
  Reset; Put 'One' $cfg; Copy-Item $Build3 "$Work\build3.exe"
  $B = [Reflection.Assembly]::LoadFile("$Work\build3.exe").GetType('Game')
  $B.GetField('testModes', $flags).SetValue($null, $N.GetField('testModes', $flags).GetValue($null)); $B.GetField('testDesktop', $flags).SetValue($null, [int[]]@(5120,1440,120))
  foreach ($now in '653', '640') { Reset; Put 'One' $cfg   # 640: after the game has run
    $B.GetMethod('Change', $flags).Invoke($null, @([int]-1,[int]4)) | Out-Null; $old = (Get 'One') -ceq $done.Replace('"640"', '"653"'); Put 'One' (Get 'One').Replace('"653"', "`"$now`"")
    $script:noMovie = $true; $file3 = Patched 8; $script:noMovie = $false
    Check "test build 3 with $now`: recognised, asks for the update" ($old -and $file3 -and (Call Detect) -eq 8 -and $N.GetProperty('Outdated', $flags).GetValue($null))
    $e = Call Change @([int]8,[int]8); Check "updated in place, settings stay $e" ((Patched 8) -and (Get 'One') -ceq $done.Replace('"640"', "`"$now`"") -and (Call Detect) -eq 8 -and !$N.GetProperty('Outdated', $flags).GetValue($null) -and (Call SettingsToDo @([int]8)) -eq '')
    Call Change @([int]8,[int]-1) | Out-Null; Check 'and restored completely, with the subtitles' ((Hash $file) -eq $orig -and (Get 'One') -ceq $cfg -and !(Test-Path $record)) }
}
if ($Build2) {
  Reset; Put 'One' $cfg; Copy-Item $Build2 "$Work\build2.exe"
  $B = [Reflection.Assembly]::LoadFile("$Work\build2.exe").GetType('Game')
  $B.GetField('testModes', $flags).SetValue($null, $N.GetField('testModes', $flags).GetValue($null)); $B.GetField('testDesktop', $flags).SetValue($null, [int[]]@(5120,1440,120))
  $B.GetMethod('Change', $flags).Invoke($null, @([int]-1,[int]4)) | Out-Null; $script:noMovie = $true; $file2 = Patched 8; $script:noMovie = $false
  Check 'test build 2: recognised, asks for the update' ($file2 -and (Get 'One') -ceq $done.Replace('"640"', '"120"') -and (Call Detect) -eq 8 -and (Call SettingsToDo @([int]8)) -eq 'Update patch')
  Call Change @([int]8,[int]8) | Out-Null
  Check 'the subtitle position and the movie part change' ((Get 'One') -ceq $done -and (Patched 8) -and (Call SettingsToDo @([int]8)) -eq '')
  Call Change @([int]8,[int]-1) | Out-Null; Check 'and all of it is undone' ((Hash $file) -eq $orig -and (Get 'One') -ceq $cfg -and !(Test-Path $record))
}
if ($Build1) {
  Reset; Put 'One' $cfg; Copy-Item $Build1 "$Work\build1.exe"
  $B = [Reflection.Assembly]::LoadFile("$Work\build1.exe").GetType('Game'); $B.GetMethod('Change', $flags).Invoke($null, @([int]-1,[int]4)) | Out-Null
  Check 'a file from test build 1 is recognised' ((Hash $file) -ne $orig -and (Call Detect) -eq 8 -and $N.GetProperty('Outdated', $flags).GetValue($null))
  Call Change @([int]8,[int]8) | Out-Null
  Check 'updated in place, with settings' ((Patched 8) -and (Get 'One') -ceq $done -and !$N.GetProperty('Outdated', $flags).GetValue($null))
  Call Change @([int]8,[int]-1) | Out-Null; Check 'and undone completely' ((Hash $file) -eq $orig -and (Get 'One') -ceq $cfg)
}

# Files that are not ours.
foreach ($at in 0x157, 0x500, 0x116F5, 0x19BF92, 0x1C0000) { Reset
  $b = $source.Clone(); $b[$at] = $b[$at] -bxor 1; [IO.File]::WriteAllBytes($file, $b); $odd = Hash $file
  Check ("a file changed at 0x{0:X} is refused and kept" -f $at) ("$(Call Detect)" -like 'ERR Unknown version*' -and "$(Call Change @([int]-1,[int]8))" -like 'ERR Unknown*' -and (Hash $file) -eq $odd -and !(Test-Path $bak)) }
foreach ($at in 0x2F683, 0x10B510, 0x10B599, 0x10B59A) { Reset; Call Change @([int]-1,[int]8) | Out-Null
  $b = [IO.File]::ReadAllBytes($file); $b[$at] = $b[$at] -bxor 1; [IO.File]::WriteAllBytes($file, $b); $odd = Hash $file
  Check ("our own file changed at 0x{0:X} is refused and kept" -f $at) ("$(Call Detect)" -like 'ERR Unknown version*' -and (Hash $file) -eq $odd) }
Reset; $b = $source.Clone(); [BitConverter]::GetBytes([float](32/9)).CopyTo($b, 0x116F4); [IO.File]::WriteAllBytes($file, $b)
Check 'a hand edit of the ratio alone is refused' ("$(Call Detect)" -like 'ERR Unknown version*')
[IO.File]::WriteAllBytes($file, [byte[]](1..200))
Check 'a foreign file of another size is refused' ("$(Call Detect)" -like 'ERR Unexpected file size*')
Remove-Item $file; Check 'no game file asks for the right folder' ("$(Call Detect)" -like 'ERR Place COD2*')
Reset; Call Detect | Out-Null; $b = $source.Clone(); $b[9999] = $b[9999] -bxor 1; [IO.File]::WriteAllBytes($file, $b); $odd = Hash $file
Check 'a file changed since the window opened is caught' ("$(Call Change @([int]-1,[int]8))" -like 'ERR*' -and (Hash $file) -eq $odd)

# Backups that cannot be trusted.
Reset; Set-Content $bak 'someone else'; $foreign = Hash $bak
Check 'a foreign backup is refused and kept' ("$(Call CheckBackup @([int]-1))" -like 'ERR*' -and "$(Call Change @([int]-1,[int]8))" -like 'ERR*' -and (Hash $file) -eq $orig -and (Hash $bak) -eq $foreign)
Reset; New-Item -ItemType Directory $bak | Out-Null
Check 'a folder with the backup name is refused' ("$(Call Change @([int]-1,[int]8))" -like 'ERR A folder*' -and (Hash $file) -eq $orig)
Reset; Call Change @([int]-1,[int]8) | Out-Null; $was = Hash $file; Remove-Item $bak
Check 'patched file without its backup: refused, not guessed' ("$(Call Change @([int]8,[int]-1))" -like 'ERR The original backup is missing*' -and (Hash $file) -eq $was)

# Files that Windows will not let go of.
Reset; $lock = [IO.File]::Open($file, 'Open', 'Read', 'Read'); $e = "$(Call Change @([int]-1,[int]8))"; $lock.Close()
Check "locked game file: $e" ($e -like 'ERR Windows would not change*' -and (Hash $file) -eq $orig)
Reset; Set-ItemProperty $file IsReadOnly $true; $e = "$(Call Change @([int]-1,[int]8))"; Set-ItemProperty $file IsReadOnly $false
Check "read-only game file ends original or fully patched: $e" (((Hash $file) -eq $orig -and $e -like 'ERR*') -or (Patched 8))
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
Reset; Put 'One' $cfg
$o = Window; Screen $o 'original' $false 'Apply patch' $true 'Changes gfx_d3d*'
Check '32:9 is preselected' ((Field $o list).SelectedIndex -eq 8)
Click $o 8; Screen $o 'after Apply' $true 'Already applied' $false 'Done. The game will start*'
Check 'and the files agree' ((Patched 8) -and (Hash $bak) -eq $orig -and (Get 'One') -ceq $done)
$o = Window; Screen $o 'reopened' $true 'Already applied' $false 'Patch active and resolution set*'
Put 'One' $cfg; $o = Window; Screen $o 'settings reset by the game' $true 'Set resolution' $true '*Click Set resolution.'
Click $o 8; Screen $o 'after Set resolution' $true 'Already applied' $false 'Done.*'
Put 'One' $done.Replace('"640"', '"120"'); [IO.File]::WriteAllLines($record, [string[]]([IO.File]::ReadAllLines($record) | Where-Object { $_ -notlike '*subtitle*' }))
$o = Window; Screen $o 'test build 2 installed' $true 'Update patch' $true 'An older version*'
Click $o 8; Screen $o 'after Update patch' $true 'Already applied' $false 'Done.*'
Check 'the list shows one size per line' ((Field $o list).Items.Count -eq $N.GetField('Choices', $flags).GetValue($null).Count)
(Field $o list).SelectedIndex = 2; Screen $o 'another size picked' $true 'Apply patch' $true '*'
Put 'One' $done.Replace('5120x1440', '1920x1080')
Click $o -1; Screen $o 'after Restore' $false 'Apply patch' $true 'Original file restored*'
Check 'and the file agrees' ((Hash $file) -eq $orig)
Reset; $o = Window; Click $o 8; Screen $o 'no profile yet' $true 'Already applied' $false 'File patched. The game has no settings yet*'
Put 'One' $cfg; Call Change @([int]8,[int]8) | Out-Null; Copy-Item $bak $file -Force
$o = Window; Screen $o 'file verified by Steam, settings still ours' $true 'Apply patch' $true '*'
Click $o -1; Check 'Restore then still undoes the settings' ((Get 'One') -ceq $cfg -and !(Test-Path $record))
Reset; $b = $source.Clone(); [BitConverter]::GetBytes([float](32/9)).CopyTo($b, 0x116F4); [BitConverter]::GetBytes([long]0x3FF088DD452D0A97).CopyTo($b, 0x19BF90); [IO.File]::WriteAllBytes($file, $b); [IO.File]::WriteAllBytes($bak, $source)
$o = Window; Screen $o 'test build 1 installed' $true 'Update patch' $true 'An older version*' 
$b = $source.Clone(); $b[9999] = $b[9999] -bxor 1; [IO.File]::WriteAllBytes($file, $b)
$o = Window; Screen $o 'unknown file' $false 'Apply patch' $false 'Unknown version*'
foreach ($i in 0..8) { Reset; Call Change @([int]-1,[int]$i) | Out-Null; Copy-Item $file "$Work\patched-$i.bin" } # for renderer.py
Reset
Check 'game EXEs and the multiplayer renderer are untouched' (!(Compare-Object $otherHashes ($others | ForEach-Object { Hash "$Work\$_" })))
"$script:count checks, $script:fail failed"
if ($script:fail) { exit 1 }
