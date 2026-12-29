param([Parameter(Mandatory)][string]$Exe, [Parameter(Mandatory)][string]$Stock, [Parameter(Mandatory)][string]$Config, [Parameter(Mandatory)][string]$Work)
$ErrorActionPreference = 'Stop'
if (Test-Path $Work) { Remove-Item $Work -Recurse -Force }; New-Item -ItemType Directory "$Work\Main", "$Work\uo" | Out-Null
$exeCopy = "$Work\UO-Ultrawide-patcher.exe"; Copy-Item $Exe $exeCopy
foreach ($n in 'Main\config.cfg', 'uo\uoconfig_mp.cfg') { Set-Content "$Work\$n" 'seta cg_fov "80"' }
$others = 'Main\config.cfg', 'uo\uoconfig_mp.cfg'
$latin = [Text.Encoding]::GetEncoding(28591); $cfgFile = "$Work\uo\uoconfig.cfg"; $record = "$Work\COD-Ultrawide-UO.settings"
$without = [IO.File]::ReadAllText($Config, $latin)
if ($without -match 'cg_fov') { throw 'The settings file for this test must not hold cg_fov' }
$with = $without -replace '(?m)^seta cg_flamethrowermin "0"\n', "`$0seta cg_fov ""80""`n"
if ($with -notmatch 'cg_fov') { $with = $without + "seta cg_fov ""80""`n" }
$flags = [Reflection.BindingFlags]'NonPublic,Static,Public'
$asm = [Reflection.Assembly]::LoadFile($exeCopy); $G = $asm.GetType('Game'); $S = $asm.GetType('Settings')
$G.GetField('Screen', $flags).SetValue($null, [Func[int[]]] { ,[int[]]@(5120, 1440) })
$S.GetField('ReadLayer', $flags).SetValue($null, [Func[string, string]] { param($e) '' })
$S.GetField('WriteLayer', $flags).SetValue($null, [Action[string, string]] { param($e, $v) if ($script:late) { throw (New-Object IO.IOException 'registry refused') } })
$S.GetField('ScalingInUse', $flags).SetValue($null, [Func[bool]] { [bool]$script:late })
function Call($m, $a = @()) { try { $G.GetMethod($m, $flags).Invoke($null, $a) } catch { 'ERR ' + $_.Exception.GetBaseException().Message } }
function Prop($p) { $G.GetProperty($p, $flags).GetValue($null) }
function Set-View($v) { $G.GetField('Fov', $flags).SetValue($null, [int]$v) }
function Cfg { [IO.File]::ReadAllText($cfgFile, $latin) }
function PutCfg($t) { [IO.File]::WriteAllText($cfgFile, $t, $latin) }
function Val { $m = [regex]::Matches((Cfg), '(?m)^seta cg_fov "([^"]*)"'); if ($m.Count) { $m[$m.Count - 1].Groups[1].Value } else { 'none' } }
function Rec { if (Test-Path $record) { ([IO.File]::ReadAllLines($record) | Where-Object { $_ -like 'cg_fov*' }) -join '|' } else { 'no file' } }
function Go($from, $to, $fov) { Set-View $fov; $r = Call Change @([int]$from, [int]$to, $false); Set-View -1; $r }
$script:late = $false
function Reset($text) { $script:late = $false; foreach ($f in $record, $cfgFile, "$cfgFile.before-ultrawide", "$Work\uo_cgamex86.dll.bak", "$Work\uo_uix86.dll.bak") { if (Test-Path $f) { Remove-Item $f } }
  Copy-Item "$Stock\uo_cgamex86.dll", "$Stock\uo_uix86.dll" $Work -Force; if ($null -ne $text) { PutCfg $text }; $script:last = Call Preferred; Call Detect | Out-Null }
$script:count = 0; $script:fail = 0
function Check($name, $ok) { $script:count++; if (!$ok) { $script:fail++; "FAIL  $name   [$(if (Test-Path $cfgFile) { Val })] [$(Rec)]" } }
$otherHash = ($others | ForEach-Object { (Get-FileHash "$Work\$_").Hash }) -join ','

foreach ($form in @('line there', $with), @('no line', $without), @('Windows line ends', $with.Replace("`n", "`r`n")), @('no quotes', $with.Replace('seta cg_fov "80"', "seta`tcg_fov`t80"))) {
  $text = $form[1]
  foreach ($v in 65..105) {
    Reset $text; $r = Go -1 $last $v
    $good = $null -eq $r -and !(Prop SettingsChanged) -and !(Prop FovChangedInGame) -and (Prop FovNow) -eq $v
    if ($form[0] -eq 'line there') { $good = $good -and (Cfg).Contains("seta cg_fov ""$v""`n") -and (Rec) -eq "cg_fov`t=80`t$v" -and ([regex]::Matches((Cfg), 'cg_fov').Count) -eq 1 }
    if ($form[0] -eq 'no line') { $good = $good -and (Cfg).EndsWith("seta cg_fov ""$v""`n") -and (Rec) -eq "cg_fov`tnone`t$v" }
    $r = Go $last -1 -1; Check "$($form[0]), $v set and removed $r" ($good -and $null -eq $r -and (Cfg) -ceq $text -and !(Test-Path $record)) } }

Reset $with; $r = Go -1 $last -1; $plain = Cfg; Check "not set: the line is left alone $r" ($null -eq $r -and (Val) -eq '80' -and (Rec) -eq '')
Check 'and the slider starts at the game''s 80' ((Prop FovNow) -eq 80)
Reset $with; Go -1 $last 0; Check 'given 0: the same file as not set' ((Cfg) -ceq $plain -and (Rec) -eq '')
Reset $without; Go -1 $last -1; Check 'no line and not set: no line added, slider at 80' ((Val) -eq 'none' -and (Prop FovNow) -eq 80)
Reset $with; Go -1 $last 80; Check 'the original value can be chosen and is shown again' ((Val) -eq '80' -and (Prop FovNow) -eq 80 -and (Rec) -eq "cg_fov`t=80`t80"); Go $last -1 -1; Check 'and removed' ((Cfg) -ceq $with)

Reset $with; Go -1 $last 95; Go $last $last 105; Check 'changed in the installer: the old value stays 80' ((Val) -eq '105' -and (Rec) -eq "cg_fov`t=80`t105"); Go $last -1 -1; Check 'and comes back' ((Cfg) -ceq $with)
Reset $with; Go -1 $last 95; Go $last 0 -1; Check 'another size keeps the FOV and its record' ((Val) -eq '95' -and (Rec) -eq "cg_fov`t=80`t95"); Go 0 -1 -1; Check 'and removal still puts 80 back' ((Cfg) -ceq $with)
Reset $with; Go -1 $last 95; Go $last $last 0; Check 'given back while the mod stays' ((Cfg) -ceq $plain -and (Rec) -eq '')
Reset $without; Go -1 $last 95; Go $last $last 0; Check 'given back where no line was' ((Val) -eq 'none' -and (Rec) -eq ''); Go $last -1 -1; Check 'then removed' ((Cfg) -ceq $without)

Reset $with; Go -1 $last 95; PutCfg ((Cfg) -replace 'cg_fov "95"', 'cg_fov "90"'); Call Detect | Out-Null
Check 'changed later in the game: noticed, not called a fault' ((Prop FovChangedInGame) -and !(Prop SettingsChanged) -and !(Prop Outdated) -and (Prop FovNow) -eq 90)
Go $last $last -1; Check 'an update keeps it' ((Val) -eq '90'); Go $last $last 0; Check 'giving back keeps it' ((Val) -eq '90')
Reset $with; Go -1 $last 95; PutCfg ((Cfg) -replace 'cg_fov "95"', 'cg_fov "90"'); Go $last -1 -1; Check 'removing keeps it' ((Cfg) -ceq ($with -replace 'cg_fov "80"', 'cg_fov "90"'))
Reset $with; Go -1 $last 95; PutCfg ((Cfg) -replace 'cg_fov "95"', 'cg_fov "90"'); Go $last $last 100; Check 'a new choice in the installer wins, 90 is the old value now' ((Val) -eq '100' -and (Rec) -eq "cg_fov`t=90`t100")
Go $last -1 -1; Check 'and 90 comes back' ((Val) -eq '90')
Reset $with; Go -1 $last 95; PutCfg ((Cfg) -replace 'seta cg_fov "95"\n', ''); Go $last -1 -1; Check 'line lost later: none is made' ((Cfg) -ceq $without)

foreach ($own in @('90', 90), @('120', 105), @('60', 65), @('92.5', 93), @('nonsense', 80), @('', 80)) {
  Reset ($with -replace 'cg_fov "80"', "cg_fov ""$($own[0])"""); $was = Cfg; $shown = Prop FovNow
  Go -1 $last -1; $kept = Val; Go $last $last 95; $set = Val; Go $last -1 -1
  Check "own value [$($own[0])]: slider $shown, kept, replaced, back" ($shown -eq $own[1] -and ($kept -eq $own[0]) -and $set -eq '95' -and (Cfg) -ceq $was) }
Reset ($with + "bind J ""toggle cg_fov 80 70""`n"); $was = Cfg; Go -1 $last 95; Check 'a key bind with the same word is not touched' ((Cfg).Contains('bind J "toggle cg_fov 80 70"') -and (Val) -eq '95'); Go $last -1 -1; Check 'also after removal' ((Cfg) -ceq $was)
Reset ($with + "seta cg_fov ""85""`n"); $was = Cfg; Go -1 $last 95; Check 'the last of two lines counts' ((Val) -eq '95' -and (Rec) -eq "cg_fov`t=85`t95"); Go $last -1 -1; Check 'and comes back' ((Cfg) -ceq $was)

Reset $null; $r = Go -1 $last 95; Check "no settings file: installs without FOV, makes no file $r" ($null -eq $r -and !(Test-Path $cfgFile) -and (Rec) -eq '' -and (Prop FovNow) -eq 80 -and !(Prop FovChangedInGame))
PutCfg $with; $r = Go $last $last 95; Check 'after the first start it can be set' ($null -eq $r -and (Val) -eq '95'); Go $last -1 -1; Check 'and removed' ((Val) -eq '80')
Reset $with; Go -1 $last 95; $lines = [IO.File]::ReadAllLines($record) | Where-Object { $_ -notlike 'cg_fov*' }; [IO.File]::WriteAllLines($record, $lines); PutCfg ((Cfg) -replace 'cg_fov "95"', 'cg_fov "80"')
$r = Go $last $last 95; Check "a record of build 8 is completed $r" ($null -eq $r -and (Rec) -eq "cg_fov`t=80`t95"); Go $last -1 -1; Check 'and removed' ((Cfg) -ceq $with)

foreach ($old in 'none', '80', '90') {
  Reset $(if ($old -eq 'none') { $without } else { $with -replace 'cg_fov "80"', "cg_fov ""$old""" }); Go -1 $last 95
  PutCfg ((Cfg) -replace 'cg_fov "95"', 'cg_fov "80"'); Call Detect | Out-Null
  Check "last mission wrote 80, before the mod ${old}: noticed, no fault, chosen number still known" ((Prop FovChangedInGame) -and !(Prop SettingsChanged) -and !(Prop Outdated) -and (Prop FovNow) -eq 80 -and (Rec) -like "cg_fov`t*`t95")
  Go $last $last -1; Check '  an update leaves 80' ((Val) -eq '80')
  Go $last $last 95; Check '  95 can be chosen again' ((Val) -eq '95' -and (Rec) -eq "cg_fov`t=80`t95" -and !(Prop FovChangedInGame))
  Go $last -1 -1; Check '  removing gives 80' ((Val) -eq '80') }
foreach ($wrong in 64, 106, 1, -2, 1000) { Reset $with; $r = "$(Go -1 $last $wrong)"; Check "$wrong is refused: $r" ($r -like 'ERR*' -and (Cfg) -ceq $with -and !(Test-Path $record) -and (Call Detect) -eq -1) }
Reset $with; $script:late = $true; $r = "$(Go -1 $last 95)"; Check "a late failure puts everything back: $r" ($r -like 'ERR *registry refused*' -and (Cfg) -ceq $with -and !(Test-Path $record))
Reset $with; $before = Cfg; Go -1 $last 95; $a = (Cfg) -split "`n"; $b = $plain -split "`n"; $diff = 0..($a.Count - 1) | Where-Object { $a[$_] -cne $b[$_] }
Check 'against an install without FOV only that one line differs' ($a.Count -eq $b.Count -and @($diff).Count -eq 1 -and $a[@($diff)[0]] -ceq 'seta cg_fov "95"')
Check 'the saved copy is the file from before' ([IO.File]::ReadAllText("$cfgFile.before-ultrawide", $latin) -ceq $before)
Check 'multiplayer and 2003 campaign files not touched' ((($others | ForEach-Object { (Get-FileHash "$Work\$_").Hash }) -join ',') -eq $otherHash)
"$script:count checks, $script:fail failed"
if ($script:fail) { exit 1 }
