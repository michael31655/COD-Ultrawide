param([Parameter(Mandatory=$true)][string]$OriginalFile, [switch]$UseRelease)
$ErrorActionPreference = 'Stop'
$stock = '2F8C9CFDA1B8C0FB308FD9719577154E8222FC7654F5E8F1BF54579BCA69D805'
$wide = 'B541A95A469C727173C8F7BFAF3ED6AD630D6650D33EB5EF9429ADA14C0BA7E6'
$buildId = '25374375'
$processName = 'iw4sp'
$toolName = 'MW2-Ultrawide-patcher.exe'
$offset = 0x384088
$gameName = "$processName.exe"
$inputFile = (Get-Item -LiteralPath $OriginalFile).FullName
if ((Get-FileHash -LiteralPath $inputFile).Hash -ne $stock) {
    throw "Provide an original build $buildId $gameName or its unmodified backup."
}
if (Get-Process -Name $processName -ErrorAction SilentlyContinue) { throw "Close $gameName first." }
. (Join-Path $PSScriptRoot 'paths.ps1')
$toolSource = Get-PatcherPath MW2 -UseRelease:$UseRelease
$work = Join-Path ([IO.Path]::GetTempPath()) ("$processName-test-" + [guid]::NewGuid().ToString('N'))
[void][IO.Directory]::CreateDirectory($work)
$target = Join-Path $work $gameName
$backup = $target + '.bak'
$tool = Join-Path $work $toolName
$initial = [Environment]::CurrentDirectory
function Assert-PatchTest($condition, $description) {
    if (-not $condition) { throw "Failed $description" }
    Write-Output "PASS $description"
}
function Invoke-TestChange([int]$from, [int]$to) {
    $change.Invoke($null, [object[]]@($from, $to))
}
function Confirm-Rejection([int]$from, [int]$to, [string]$reason) {
    try { Invoke-TestChange $from $to }
    catch {
        if ($_.Exception.GetBaseException().Message -notlike "*$reason*") { throw }
        Write-Output "PASS refused operation ($reason)"
        return
    }
    throw "Expected rejection ($reason)"
}
try {
    Copy-Item -LiteralPath $toolSource -Destination $tool
    $decoy = [IO.Directory]::CreateDirectory((Join-Path $work 'other')).FullName
    $other = Join-Path $decoy $gameName
    Copy-Item -LiteralPath $inputFile -Destination $other
    [Environment]::CurrentDirectory = $decoy
    $assembly = [Reflection.Assembly]::LoadFrom($tool)
    if ($assembly.Location -ne $tool) { throw 'Run tests/test-single.ps1 in a fresh process.' }
    $game = $assembly.GetType('Game', $true)
    $flags = [Reflection.BindingFlags]'NonPublic,Static'
    $detect = $game.GetMethod('Detect', $flags)
    $change = $game.GetMethod('Change', $flags)
    $preferred = $game.GetMethod('Preferred', $flags)
    Confirm-Rejection -1 0 'same folder'
    Copy-Item -LiteralPath $inputFile -Destination $target
    $players = [IO.Directory]::CreateDirectory((Join-Path $work 'players')).FullName
    $config = Join-Path $players 'config.cfg'
    Set-Content -LiteralPath $config -Encoding Ascii -Value 'seta r_mode "3440x1440"'
    Assert-PatchTest ($preferred.Invoke($null, $null) -eq 1) '3440x1440 preference'
    Set-Content -LiteralPath $config -Encoding Ascii -Value 'seta r_mode "5120x1440"'
    Assert-PatchTest ($preferred.Invoke($null, $null) -eq 4) '5120x1440 preference'
    $ratios = @((2560/1080), (3440/1440), (3840/1600), (3840/1200), (5120/1440))
    $movies = @(
        'AC67 8b05bb7e1004 8b05bf7e1004',
        'AC8C 8b059a7e1004 8b05967e1004',
        'ACA9 f30f59058f7e1004 f30f59051fc33500',
        'ACBC f30f5e05c4a13700 f30f5e057c7e1004',
        'AD66 f3440f114218 f3440f11421c',
        'AD6C f30f11721c f30f117218',
        'AE2E f30f117a14 f30f117a10',
        'AE33 f3440f114218 f3440f11421c',
        'AE39 f30f11721c f30f117218',
        'AE3E 897a10 897a14',
        'AF0E f30f117214 f30f117210',
        'AF13 f3440f114218 f3440f11421c',
        'AF19 f3440f114a1c f3440f114a18',
        'AF1F 897a10 897a14'
    )
    function Set-Movies([byte[]]$data, [int]$column) {
        foreach ($edit in $movies) {
            $part = $edit.Split(' '); $at = [Convert]::ToInt32($part[0], 16)
            for ($k = 0; $k -lt $part[$column].Length; $k += 2) { $data[$at + $k / 2] = [Convert]::ToByte($part[$column].Substring($k, 2), 16) }
        }
    }
    $root = Split-Path $PSScriptRoot -Parent
    $edges = @([regex]::Matches(((Get-Content -Raw -LiteralPath (Join-Path $root 'games\MW2\MW2-Ultrawide.cs')) -split 'EdgeEdits =')[1], '"([0-9A-F]{6}) ([0-9a-f]+) ([0-9a-f]+)"'))
    function Set-Edges([byte[]]$data, [int]$group) {
        foreach ($edit in $edges) {
            $at = [Convert]::ToInt32($edit.Groups[1].Value, 16)
            for ($k = 0; $k -lt $edit.Groups[$group].Length / 2; $k++) { $data[$at + $k] = [Convert]::ToByte($edit.Groups[$group].Value.Substring(2 * $k, 2), 16) }
        }
    }
    Assert-PatchTest ($edges.Count -eq 5) 'edge edits found'
    $expected = [IO.File]::ReadAllBytes($target)
    Set-Movies $expected 2
    Set-Edges $expected 3
    $sha = [Security.Cryptography.SHA256]::Create()
    for ($i = 0; $i -lt $ratios.Count; $i++) {
        Invoke-TestChange ($i - 1) $i
        [BitConverter]::GetBytes([single]$ratios[$i]).CopyTo($expected, $offset)
        $hash = [BitConverter]::ToString($sha.ComputeHash($expected)).Replace('-', '')
        Assert-PatchTest (($detect.Invoke($null, $null) -eq $i) -and
            ((Get-FileHash -LiteralPath $target).Hash -eq $hash) -and
            ((Get-FileHash -LiteralPath $backup).Hash -eq $stock)) "preset $i and backup"
    }
    $new = (Get-FileHash -LiteralPath $target).Hash
    $plain = [IO.File]::ReadAllBytes($target)
    Set-Edges $plain 2
    [IO.File]::WriteAllBytes($target, $plain)
    Assert-PatchTest (($detect.Invoke($null, $null) -eq 4) -and !$game.GetProperty('EdgesActive', $flags).GetValue($null)) 'release 0.5.2 patch recognised, edges missing'
    Invoke-TestChange 4 4
    Assert-PatchTest (((Get-FileHash -LiteralPath $target).Hash -eq $new) -and $game.GetProperty('EdgesActive', $flags).GetValue($null)) 'update from release 0.5.2 adds the edges'
    $broken = [IO.File]::ReadAllBytes($target); $edit = $edges[1]; $broken[[Convert]::ToInt32($edit.Groups[1].Value, 16) + 2] = 0x9d
    [IO.File]::WriteAllBytes($target, $broken)
    Confirm-Rejection 4 4 'incomplete patch'
    [IO.File]::WriteAllBytes($target, $expected)
    Set-Movies $plain 1
    Assert-PatchTest ([BitConverter]::ToString($sha.ComputeHash($plain)).Replace('-', '') -eq $wide) 'known 32:9 output below the movie fix'
    Confirm-Rejection -1 1 'game file changed'
    [IO.File]::Delete($backup)
    Confirm-Rejection 4 -1 'backup is missing'
    Copy-Item -LiteralPath $inputFile -Destination $backup
    Invoke-TestChange 4 -1
    Assert-PatchTest ((Get-FileHash -LiteralPath $target).Hash -eq $stock) 'byte-for-byte restoration'
    $expected[100] = $expected[100] -bxor 1
    [IO.File]::WriteAllBytes($backup, $expected)
    Confirm-Rejection -1 0 'backup does not match'
    Assert-PatchTest ((Get-FileHash -LiteralPath $target).Hash -eq $stock) 'bad backup left target unchanged'
    [IO.File]::WriteAllBytes($target, $expected)
    Confirm-Rejection 4 -1 'unknown version'
    Assert-PatchTest ((Get-FileHash -LiteralPath $other).Hash -eq $stock) 'working directory ignored'
} finally {
    [Environment]::CurrentDirectory = $initial
    if ($sha) { $sha.Dispose() }
    foreach ($file in @($target, $backup, $other, $config)) {
        if ($file -and [IO.File]::Exists($file)) { [IO.File]::Delete($file) }
    }
    foreach ($folder in @($players, $decoy)) {
        if ($folder -and [IO.Directory]::Exists($folder)) { [IO.Directory]::Delete($folder) }
    }
    try { [IO.File]::Delete($tool); [IO.Directory]::Delete($work) }
    catch { Write-Verbose "Temporary patcher may remain at $tool" }
}
