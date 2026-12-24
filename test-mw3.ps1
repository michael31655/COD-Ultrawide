# Run in a new PowerShell 7 process on Windows. The supplied file is read-only input.
# Mirrors test.ps1 for the MW3 target: two aspect operands and the HUD divisor, players2 config, build 24615914.
param([Parameter(Mandatory=$true)][string]$OriginalFile, [switch]$UseRelease)
$ErrorActionPreference = 'Stop'
$stock = 'A97D2BBC7E495E4CF1A3B7E9A021E25B2C7B461D63F2B88D3CFE8782E8DC1023'
$inputFile = (Get-Item -LiteralPath $OriginalFile).FullName
if ((Get-FileHash -LiteralPath $inputFile).Hash -ne $stock) {
    throw 'Provide an original build 24615914 iw5sp.exe or its unmodified backup.'
}
if (Get-Process -Name iw5sp -ErrorAction SilentlyContinue) { throw 'Close MW3 first.' }
$toolSource = 'MW3-Ultrawide.exe'
if (!$UseRelease) {
    & (Join-Path $PSScriptRoot 'build.ps1') | Out-Null
    $toolSource = 'bin\MW3-Ultrawide.exe'
}
$work = Join-Path ([IO.Path]::GetTempPath()) ('mw3-test-' + [guid]::NewGuid().ToString('N'))
[void][IO.Directory]::CreateDirectory($work)
$target = Join-Path $work 'iw5sp.exe'
$backup = $target + '.original-24615914.bak'
$tool = Join-Path $work 'MW3-Ultrawide.exe'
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
    $other = Join-Path $decoy 'iw5sp.exe'
    Copy-Item -LiteralPath $inputFile -Destination $other
    [Environment]::CurrentDirectory = $decoy
    # Load from a physical path so the production same-folder check runs.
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
    $expected = [IO.File]::ReadAllBytes($target)
    $sha = [Security.Cryptography.SHA256]::Create()
    for ($i = 0; $i -lt $ratios.Count; $i++) {
        Invoke-TestChange ($i - 1) $i
        [BitConverter]::GetBytes([single]$ratios[$i]).CopyTo($expected, 0x1BCEF3)
        [BitConverter]::GetBytes([single]$ratios[$i]).CopyTo($expected, 0x1BCFDC)
        # Independently encode the new RIP-relative address of the mode aspect.
        [byte[]]$disp = 0x59,0x23,0x5C,0
        $disp.CopyTo($expected,0x8CF0F)
        $hash = [BitConverter]::ToString($sha.ComputeHash($expected)).Replace('-', '')
        Assert-PatchTest (($detect.Invoke($null, $null) -eq $i) -and
            ((Get-FileHash -LiteralPath $target).Hash -eq $hash) -and
            ((Get-FileHash -LiteralPath $backup).Hash -eq $stock)) "preset $i and backup"
    }
    $aspectHash = '52CE866ED5830853CD4204ADB807B7713A5BD60A795EB62FE87F1E84326C8109'
    $hudHash = '384474C379A2D5CCAF16A8FCD77D153F37927B9439B67ED45A74FD85EA5EDFA1'
    Assert-PatchTest ((Get-FileHash -LiteralPath $target).Hash -eq $hudHash) 'known HUD 32:9 hash'
    Invoke-TestChange 4 4
    Assert-PatchTest ((Get-FileHash -LiteralPath $target).Hash -eq $aspectHash) 'undo HUD alone matches deployed aspect-only file'
    $aspect = [IO.File]::ReadAllBytes($target)
    Invoke-TestChange 4 4
    Assert-PatchTest ((Get-FileHash -LiteralPath $target).Hash -eq $hudHash) 'upgrade aspect-only at same ratio'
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
    Assert-PatchTest ((Get-FileHash -LiteralPath $backup).Hash -eq $stock) 'HUD toggles preserve the original backup'
    Confirm-Rejection -1 1 'game file changed'
    [IO.File]::Delete($backup)
    Confirm-Rejection 4 -1 'backup is missing'
    Copy-Item -LiteralPath $inputFile -Destination $backup
    Invoke-TestChange 4 -1
    Assert-PatchTest ((Get-FileHash -LiteralPath $target).Hash -eq $stock) 'byte-for-byte restoration'
    # Half-patched file (one offset only, e.g. a manual hex edit) must fail closed.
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
    # Windows PowerShell keeps the loaded assembly open until the process exits.
    try { [IO.File]::Delete($tool); [IO.Directory]::Delete($work) }
    catch { Write-Verbose "Temporary patcher may remain at $tool" }
}
