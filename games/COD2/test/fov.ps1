param([Parameter(Mandatory)][string]$Stock, [Parameter(Mandatory)][string]$Work, [string]$Before)
$ErrorActionPreference = 'Stop'
New-Item -ItemType Directory -Force $Work | Out-Null
if (Get-ChildItem $Work) { throw 'Use an empty work folder.' }
$file = "$Work\gfx_d3d_x86_s.dll"; $bak = "$file.bak"; $record = "$Work\COD-Ultrawide-COD2.txt"
$source = [IO.File]::ReadAllBytes($Stock); $orig = '5B364ADCA51D945E3AF2EC321BE0646B38CB61AD129849939ACA548D4EEFA584'
$flags = [Reflection.BindingFlags]'NonPublic,Static,Public'
$sizes = @(@(2560,1080), @(5120,2160), @(3440,1440), @(3840,1600), @(3840,1200), @(5120,1600), @(3840,1080), @(7680,2160), @(5120,1440))
$script:desk = [int[]]@(5120,1440)
function Open($exe) {
  $t = [Reflection.Assembly]::LoadFile($exe).GetType('Game')
  $a = New-Object 'int[][]' $sizes.Count; for ($k = 0; $k -lt $sizes.Count; $k++) { $a[$k] = [int[]]@($sizes[$k][0], $sizes[$k][1], 60) }
  $t.GetField('testModes', $flags).SetValue($null, $a); $t.GetField('testDesktop', $flags).SetValue($null, [int[]]@(5120,1440,120))
  $t.GetField('Screen', $flags).SetValue($null, [Func[int[]]]{ ,[int[]]$script:desk })
  $t }
Copy-Item "$PSScriptRoot\..\..\..\bin\COD2\COD2-Ultrawide-patcher.exe" "$Work\COD2-Ultrawide-patcher.exe"
$N = Open "$Work\COD2-Ultrawide-patcher.exe"
if ($Before) { Copy-Item $Before "$Work\before.exe"; $O = Open "$Work\before.exe" }
function Call($m, $a = @(), $t = $N) { try { $t.GetMethod($m, $flags).Invoke($null, $a) } catch { 'ERR ' + $_.Exception.GetBaseException().Message } }
function Set-Fov($f) { $N.GetField('Fov', $flags).SetValue($null, [int]$f) }
function Installed { $N.GetProperty('FovInstalled', $flags).GetValue($null) }
function Outdated { $N.GetProperty('Outdated', $flags).GetValue($null) }
function Hash($f) { (Get-FileHash $f).Hash }
function Reset { Set-Fov -1; [IO.File]::WriteAllBytes($file, $source); foreach ($p in $bak, "$Work\main", $record) { if (Test-Path $p) { Remove-Item $p -Recurse -Force } } }
$script:fail = 0; $script:count = 0
function Check($label, $ok) { $script:count++; if (!$ok) { $script:fail++ }; "{0}  {1}" -f $(if ($ok) { 'ok  ' } else { 'FAIL' }), $label }
$fixups = New-Object Collections.Generic.HashSet[int]; $at = 0x1AC000
while ($at -lt 0x1AC000 + 0x13694) { $page = [BitConverter]::ToInt32($source, $at); $len = [BitConverter]::ToInt32($source, $at + 4)
  for ($k = $at + 8; $k -lt $at + $len; $k += 2) { $v = [BitConverter]::ToUInt16($source, $k); if ($v -ge 0x3000) { $fixups.Add($page + ($v -band 0xFFF)) | Out-Null } }; $at += $len }

Reset
Check 'the supplied file is the stock file' ((Hash $file) -eq $orig)
Check 'the changed number is in the relocation table, so Windows moves it with the file' ($fixups.Contains(0x1366C))
Check 'it is the original scene function, named only there' ([BitConverter]::ToUInt32($source, 0x1366C) -eq 0x10025BF0)
$free = $true; for ($k = 0x10B600; $k -lt 0x10B600 + 111; $k++) { if ($source[$k] -or $fixups.Contains($k)) { $free = $false } }
Check 'the place for the code is unused zeros without relocations' $free
Check 'nothing installed: FOV 0' ((Call Detect) -eq -1 -and (Installed) -eq 0)

if ($Before) { foreach ($i in 0..8) {
  Reset; Call Detect @() $O | Out-Null; $e = Call Change @([int]-1,[int]$i) $O; $old = Hash $file
  $at = Call Detect; $c = $N.GetField('Choices', $flags).GetValue($null)
  Check "a file of the present installer, $($sizes[$i][0]) x $($sizes[$i][1]), is known: size line $at, FOV 0, no update asked" ($at -ge 0 -and $c[$at].Ratio -eq [float]($sizes[$i][0] / $sizes[$i][1]) -and (Installed) -eq 0 -and !(Outdated))
  Reset; Call Detect | Out-Null; $e = "$e$(Call Change @([int]-1,[int]$i))"
  Check "FOV not set, $($sizes[$i][0]) x $($sizes[$i][1]): the same file as from the present installer $e" ((Hash $file) -eq $old -and $old -ne $orig) } }

Reset; Call Detect | Out-Null; Call Change @([int]-1,[int]8) | Out-Null; $plain = [IO.File]::ReadAllBytes($file); $plainHash = Hash $file
$seen = New-Object Collections.Generic.HashSet[string]; $places = $true; $first = $null
foreach ($fov in 65..105) {
  Set-Fov $fov; $e = Call Change @([int]8,[int]8); $now = [IO.File]::ReadAllBytes($file)
  $want = $plain.Clone(); if (!$first) { $first = [byte[]]$now[0x10B600..0x10B66A] }
  $first.CopyTo($want, 0x10B600); [BitConverter]::GetBytes([float]$fov).CopyTo($want, 0x10B66B); [BitConverter]::GetBytes([uint32]0x4010B600).CopyTo($want, 0x1366C)
  Set-Fov -1
  $good = [Convert]::ToBase64String($want) -ceq [Convert]::ToBase64String($now) -and (Call Detect) -eq 8 -and (Installed) -eq $fov -and !(Outdated)
  if (!$seen.Add((Hash $file))) { $good = $false }
  Check "FOV ${fov}: only the number, the code and one address differ, read back $e" $good
  if ($fov -in 65, 80, 95, 105) { Copy-Item $file "$Work\fov-$fov.bin" } }
[IO.File]::WriteAllBytes("$Work\plain.bin", $plain)

Set-Fov 95; Call Change @([int]8,[int]8) | Out-Null; Set-Fov -1; $was = Hash $file
Call Change @([int]8,[int]8) | Out-Null; Check 'applying again keeps the FOV and the file' ((Hash $file) -eq $was -and (Installed) -eq 95)
$ok = $true; $from = 8; foreach ($i in 0..8) { $e = Call Change @([int]$from,[int]$i); $from = Call Detect; if ($e -or (Installed) -ne 95) { $ok = $false } }
Check 'changing the size through all nine keeps the FOV' ($ok -and $from -ge 0)
Set-Fov 0; Call Change @([int]$from,[int]8) | Out-Null; Check 'FOV 0 takes it out again, the file is the one without a FOV' ((Hash $file) -eq $plainHash -and (Installed) -eq 0)
Set-Fov 105; Call Change @([int](Call Detect),[int]8) | Out-Null; $there = Installed; $e = Call Change @([int]8,[int]-1)
Check "restore gives the original byte for byte $e" ($there -eq 105 -and (Hash $file) -eq $orig -and (Hash $bak) -eq $orig -and (Call Detect) -eq -1 -and (Installed) -eq 0)
foreach ($bad in 64, 106, 1, 160, -2) { Reset; Set-Fov $bad; $e = "$(Call Change @([int]-1,[int]8))"; Check "FOV $bad is refused, nothing changes" ($e -like 'ERR*' -and (Hash $file) -eq $orig -and !(Test-Path $bak)) }
$with = [IO.File]::ReadAllBytes("$Work\fov-95.bin")
foreach ($t in @('64', 64.0), @('106', 106.0), @('92.5', 92.5), @('NaN', [float]::NaN), @('0', 0.0)) { Reset
  $b = $with.Clone(); [BitConverter]::GetBytes([float]$t[1]).CopyTo($b, 0x10B66B); [IO.File]::WriteAllBytes($file, $b); $odd = Hash $file
  Check "a file holding FOV $($t[0]) is refused and kept" ("$(Call Detect)" -like 'ERR Unknown version*' -and (Installed) -eq 0 -and (Hash $file) -eq $odd) }
foreach ($at in 0x1366C, 0x10B600, 0x10B640, 0x10B66A, 0x10B66F) { Reset
  $b = $with.Clone(); $b[$at] = $b[$at] -bxor 1; [IO.File]::WriteAllBytes($file, $b); $odd = Hash $file
  Check ("a file changed at 0x{0:X} is refused and kept" -f $at) ("$(Call Detect)" -like 'ERR Unknown version*' -and (Hash $file) -eq $odd) }
if ($Before) { Reset; [IO.File]::WriteAllBytes($file, $with); Check 'the present installer refuses a file with a FOV instead of damaging it' ("$(Call Detect @() $O)" -like 'ERR Unknown version*') }

$csc = 'C:\Windows\Microsoft.NET\Framework64\v4.0.30319\csc.exe'
& $csc /nologo /platform:x86 "/out:$Work\cod_standin2.exe" "$PSScriptRoot\view.cs"
if ($LASTEXITCODE) { throw 'view.cs did not compile' }
foreach ($fov in 65, 80, 95, 105) {
  "stand-in, FOV $fov"
  $out = & "$Work\cod_standin2.exe" "$Work\plain.bin" "$Work\fov-$fov.bin" $fov; $code = $LASTEXITCODE; $out | ForEach-Object { "   $_" }
  Check "stand-in with FOV ${fov}: $($out[-1])" ($code -eq 0) }
"$script:count checks, $script:fail failed"
if ($script:fail) { exit 1 }
