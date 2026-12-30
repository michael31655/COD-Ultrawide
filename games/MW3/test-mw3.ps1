param([Parameter(Mandatory=$true)][string]$OriginalFile, [switch]$UseRelease)
$ErrorActionPreference = 'Stop'
$root = Split-Path (Split-Path $PSScriptRoot -Parent) -Parent
$stock = 'A97D2BBC7E495E4CF1A3B7E9A021E25B2C7B461D63F2B88D3CFE8782E8DC1023'
$inputFile = (Get-Item -LiteralPath $OriginalFile).FullName
if ((Get-FileHash -LiteralPath $inputFile).Hash -ne $stock) {
    throw 'Provide an original build 24615914 iw5sp.exe or its unmodified backup.'
}
if (Get-Process -Name iw5sp -ErrorAction SilentlyContinue) { throw 'Close MW3 first.' }
. (Join-Path $root 'tests\paths.ps1')
$toolSource = Get-PatcherPath 'MW3' -UseRelease:$UseRelease
$work = Join-Path ([IO.Path]::GetTempPath()) ('mw3-test-' + [guid]::NewGuid().ToString('N'))
[void][IO.Directory]::CreateDirectory($work)
$target = Join-Path $work 'iw5sp.exe'
$backup = $target + '.bak'
$tool = Join-Path $work 'MW3-Ultrawide-patcher.exe'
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
    $other = Join-Path $decoy 'iw5sp.exe'
    Copy-Item -LiteralPath $inputFile -Destination $other
    [Environment]::CurrentDirectory = $decoy
    $assembly = [Reflection.Assembly]::LoadFrom($tool)
    if ($assembly.Location -ne $tool) { throw 'Run test-mw3.ps1 in a fresh process.' }
    $game = $assembly.GetType('Game', $true)
    $flags = [Reflection.BindingFlags]'NonPublic,Static'
    $detect = $game.GetMethod('Detect', $flags)
    $change = $game.GetMethod('Change', $flags)
    $preferred = $game.GetMethod('Preferred', $flags)
    Confirm-Rejection -1 0 'same folder'
    Copy-Item -LiteralPath $inputFile -Destination $target
    Assert-PatchTest ($preferred.Invoke($null, $null) -eq 4) 'no players2 config falls back to 32:9'
    Assert-PatchTest (($detect.Invoke($null,$null) -eq -1) -and !(Test-Path -LiteralPath $backup)) 'opening a stock file creates no backup'
    $players = [IO.Directory]::CreateDirectory((Join-Path $work 'players2')).FullName
    $config = Join-Path $players 'config.cfg'
    Set-Content -LiteralPath $config -Encoding Ascii -Value 'seta r_mode "3440x1440"'
    Assert-PatchTest ($preferred.Invoke($null, $null) -eq 1) '3440x1440 preference'
    Set-Content -LiteralPath $config -Encoding Ascii -Value 'seta r_mode "5120x1440"'
    Assert-PatchTest ($preferred.Invoke($null, $null) -eq 4) '5120x1440 preference'
    $ratios = @((2560/1080), (3440/1440), (3840/1600), (3840/1200), (5120/1440))
    $edges = @([regex]::Matches(((Get-Content -Raw -LiteralPath (Join-Path $root 'games\MW3\MW3-Ultrawide.cs')) -split 'EdgeEdits =')[1], '"([0-9A-F]{6}) ([0-9a-f]+) ([0-9a-f]+)"'))
    function Set-Edges([byte[]]$data, [int]$group) {
        foreach ($edit in $edges) {
            $at = [Convert]::ToInt32($edit.Groups[1].Value, 16)
            for ($k = 0; $k -lt $edit.Groups[$group].Length / 2; $k++) { $data[$at + $k] = [Convert]::ToByte($edit.Groups[$group].Value.Substring(2 * $k, 2), 16) }
        }
    }
    Assert-PatchTest ($edges.Count -eq 5) 'edge edits found'
    $expected = [IO.File]::ReadAllBytes($target)
    $sha = [Security.Cryptography.SHA256]::Create()
    foreach ($edit in [regex]::Matches((Get-Content -Raw -LiteralPath (Join-Path $PSScriptRoot 'MW3-Ultrawide.cs')), '"([0-9A-F]{6}) ([0-9a-f]+) ([0-9a-f]+)"')) {
        $at = [Convert]::ToInt32($edit.Groups[1].Value, 16)
        for ($k = 0; $k -lt $edit.Groups[3].Length / 2; $k++) { $expected[$at + $k] = [Convert]::ToByte($edit.Groups[3].Value.Substring(2 * $k, 2), 16) }
    }
    for ($i = 0; $i -lt $ratios.Count; $i++) {
        Invoke-TestChange ($i - 1) $i
        [BitConverter]::GetBytes([single]$ratios[$i]).CopyTo($expected, 0x1BCEF3)
        [BitConverter]::GetBytes([single]$ratios[$i]).CopyTo($expected, 0x1BCFDC)
        [byte[]]$disp = 0x59,0x23,0x5C,0
        $disp.CopyTo($expected,0x8CF0F)
        $hash = [BitConverter]::ToString($sha.ComputeHash($expected)).Replace('-', '')
        Assert-PatchTest (($detect.Invoke($null, $null) -eq $i) -and
            ((Get-FileHash -LiteralPath $target).Hash -eq $hash) -and
            ((Get-FileHash -LiteralPath $backup).Hash -eq $stock)) "preset $i and backup"
    }
    $hudHash = 'A1547C8B61EF3C40A309DB38BBC6EBF20726121C5D1FCC06C91ECD0D2CC82F8B'
    $new = (Get-FileHash -LiteralPath $target).Hash
    $plain = [IO.File]::ReadAllBytes($target)
    Set-Edges $plain 2
    [IO.File]::WriteAllBytes($target, $plain)
    Assert-PatchTest ((Get-FileHash -LiteralPath $target).Hash -eq $hudHash) 'known 32:9 hash with HUD and movies, below the edges'
    Assert-PatchTest (($detect.Invoke($null, $null) -eq 4) -and !$game.GetProperty('EdgesActive', $flags).GetValue($null)) 'release 0.5.2 patch recognised, edges missing'
    Invoke-TestChange 4 4
    Assert-PatchTest (((Get-FileHash -LiteralPath $target).Hash -eq $new) -and $game.GetProperty('EdgesActive', $flags).GetValue($null)) 'update from release 0.5.2 adds the edges'
    $hudHash = $new
    $broken = [IO.File]::ReadAllBytes($target); $broken[[Convert]::ToInt32($edges[1].Groups[1].Value, 16) + 2] = 0x9d
    [IO.File]::WriteAllBytes($target, $broken)
    Confirm-Rejection 4 4 'incomplete'
    $aspect = [IO.File]::ReadAllBytes($inputFile)
    [BitConverter]::GetBytes([single](32/9)).CopyTo($aspect, 0x1BCEF3)
    [BitConverter]::GetBytes([single](32/9)).CopyTo($aspect, 0x1BCFDC)
    [IO.File]::WriteAllBytes($target,$aspect)
    Assert-PatchTest ($detect.Invoke($null, $null) -eq 4) 'older aspect-only patch recognised'
    Invoke-TestChange 4 4
    Assert-PatchTest ((Get-FileHash -LiteralPath $target).Hash -eq $hudHash) 'update aspect-only at same ratio'
    [IO.File]::WriteAllBytes($target,$aspect)
    Confirm-Rejection 4 -1 'game file changed'
    $invalid = [IO.File]::ReadAllBytes($inputFile)
    $disp.CopyTo($invalid,0x8CF0F)
    [IO.File]::WriteAllBytes($target,$invalid)
    Confirm-Rejection -1 0 'unknown version'
    $aspect[0x8CF0F] = 0x59
    [IO.File]::WriteAllBytes($target,$aspect)
    Confirm-Rejection 4 -1 'unknown version'
    [IO.File]::WriteAllBytes($target,$expected)
    Assert-PatchTest ((Get-FileHash -LiteralPath $backup).Hash -eq $stock) 'updates preserve the original backup'
    Confirm-Rejection -1 1 'game file changed'
    [IO.File]::Delete($backup)
    Confirm-Rejection 4 -1 'backup is missing'
    Copy-Item -LiteralPath $inputFile -Destination $backup
    Invoke-TestChange 4 -1
    Assert-PatchTest ((Get-FileHash -LiteralPath $target).Hash -eq $stock) 'byte-for-byte restoration'
    $half = [IO.File]::ReadAllBytes($inputFile)
    [BitConverter]::GetBytes([single]$ratios[4]).CopyTo($half, 0x1BCEF3)
    [IO.File]::WriteAllBytes($target, $half)
    Confirm-Rejection -1 0 'Unknown version'
    $half = [IO.File]::ReadAllBytes($inputFile)
    [BitConverter]::GetBytes([single]$ratios[4]).CopyTo($half, 0x1BCFDC)
    [IO.File]::WriteAllBytes($target, $half)
    Confirm-Rejection -1 0 'Unknown version'
    Copy-Item -LiteralPath $inputFile -Destination $target -Force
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
