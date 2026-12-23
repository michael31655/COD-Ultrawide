# Run in a new PowerShell 7 process on Windows. The supplied file is read-only input.
param([Parameter(Mandatory=$true)][string]$OriginalFile, [switch]$UseRelease)
$ErrorActionPreference = 'Stop'
$stock = '2F8C9CFDA1B8C0FB308FD9719577154E8222FC7654F5E8F1BF54579BCA69D805'
$legacy = 'B541A95A469C727173C8F7BFAF3ED6AD630D6650D33EB5EF9429ADA14C0BA7E6'
$inputFile = (Get-Item -LiteralPath $OriginalFile).FullName
if ((Get-FileHash -LiteralPath $inputFile).Hash -ne $stock) {
    throw 'Provide an original build 25374375 iw4sp.exe or its unmodified backup.'
}
if (Get-Process -Name iw4sp -ErrorAction SilentlyContinue) { throw 'Close MW2 first.' }
$toolSource = 'MW2-Ultrawide.exe'
if (-not $UseRelease) {
    & (Join-Path $PSScriptRoot 'build.ps1') | Out-Null
    $toolSource = 'bin\MW2-Ultrawide.exe'
}
$work = Join-Path ([IO.Path]::GetTempPath()) ('mw2-test-' + [guid]::NewGuid().ToString('N'))
[void][IO.Directory]::CreateDirectory($work)
$target = Join-Path $work 'iw4sp.exe'
$backup = $target + '.original-25374375.bak'
$tool = Join-Path $work 'MW2-Ultrawide.exe'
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
    Copy-Item -LiteralPath (Join-Path $PSScriptRoot $toolSource) -Destination $tool
    $decoy = [IO.Directory]::CreateDirectory((Join-Path $work 'other')).FullName
    $other = Join-Path $decoy 'iw4sp.exe'
    Copy-Item -LiteralPath $inputFile -Destination $other
    [Environment]::CurrentDirectory = $decoy
    # Load from a physical path so the production same-folder check runs.
    $assembly = [Reflection.Assembly]::LoadFrom($tool)
    if ($assembly.Location -ne $tool) { throw 'Run test.ps1 in a fresh process.' }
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
    $expected = [IO.File]::ReadAllBytes($target)
    $sha = [Security.Cryptography.SHA256]::Create()
    for ($i = 0; $i -lt $ratios.Count; $i++) {
        Invoke-TestChange ($i - 1) $i
        [BitConverter]::GetBytes([single]$ratios[$i]).CopyTo($expected, 0x384088)
        $hash = [BitConverter]::ToString($sha.ComputeHash($expected)).Replace('-', '')
        Assert-PatchTest (($detect.Invoke($null, $null) -eq $i) -and
            ((Get-FileHash -LiteralPath $target).Hash -eq $hash) -and
            ((Get-FileHash -LiteralPath $backup).Hash -eq $stock)) "preset $i and backup"
    }
    Assert-PatchTest ((Get-FileHash -LiteralPath $target).Hash -eq $legacy) 'legacy 32:9 compatibility'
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
    # Windows PowerShell keeps the loaded assembly open until the process exits.
    try { [IO.File]::Delete($tool); [IO.Directory]::Delete($work) }
    catch { Write-Verbose "Temporary patcher may remain at $tool" }
}
