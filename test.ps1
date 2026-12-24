# Run in a new PowerShell 7 process on Windows. The supplied file is read-only input.
param([Parameter(Mandatory=$true)][string]$OriginalFile, [switch]$UseRelease, [switch]$BO1)
$ErrorActionPreference = 'Stop'
if ($BO1) {
    $stock = '5F7E83FA34090B0162C70EF8689452EAEE7F2225E83DF62703E9202EE3209549'
    $wide = '1A3654C75A959D1E30881348CD68952ADEFCAE6DE258DEB1A96DD4B7E3169437'
    $buildId = '87954'
    $processName = 'BlackOps'
    $toolName = 'BO1-Ultrawide-Experimental.exe'
    $offset = 0x7603CC
} else {
    $stock = '2F8C9CFDA1B8C0FB308FD9719577154E8222FC7654F5E8F1BF54579BCA69D805'
    $wide = 'B541A95A469C727173C8F7BFAF3ED6AD630D6650D33EB5EF9429ADA14C0BA7E6'
    $buildId = '25374375'
    $processName = 'iw4sp'
    $toolName = 'MW2-Ultrawide.exe'
    $offset = 0x384088
}
$gameName = "$processName.exe"
$inputFile = (Get-Item -LiteralPath $OriginalFile).FullName
if ((Get-FileHash -LiteralPath $inputFile).Hash -ne $stock) {
    throw "Provide an original build $buildId $gameName or its unmodified backup."
}
if (Get-Process -Name $processName -ErrorAction SilentlyContinue) { throw "Close $gameName first." }
$toolSource = $toolName
if (-not $UseRelease) {
    & (Join-Path $PSScriptRoot 'build.ps1') | Out-Null
    $toolSource = Join-Path 'bin' $toolName
}
$work = Join-Path ([IO.Path]::GetTempPath()) ("$processName-test-" + [guid]::NewGuid().ToString('N'))
[void][IO.Directory]::CreateDirectory($work)
$target = Join-Path $work $gameName
$backup = $target + ".original-$buildId.bak"
$tool = Join-Path $work $toolName
$mp = $null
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
    $other = Join-Path $decoy $gameName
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
    if ($BO1) {
        $mp = Join-Path $work 'BlackOpsMP.exe'
        Copy-Item -LiteralPath $inputFile -Destination $mp
        Assert-PatchTest ($assembly.GetName().Name -eq 'BO1-Ultrawide-Experimental') 'experimental assembly name'
    }
    Confirm-Rejection -1 0 'same folder'
    if ($BO1) {
        [IO.File]::WriteAllBytes($target, [byte[]](0x4d,0x5a))
        Confirm-Rejection -1 0 'unexpected file size'
        $unknown = [IO.File]::ReadAllBytes($inputFile)
        [BitConverter]::GetBytes([single]1.9).CopyTo($unknown, $offset)
        [IO.File]::WriteAllBytes($target,$unknown)
        Confirm-Rejection -1 0 'unknown version'
        Assert-PatchTest (!(Test-Path -LiteralPath $backup)) 'no backup for unsupported files'
    }
    Copy-Item -LiteralPath $inputFile -Destination $target
    if ($BO1) {
        Assert-PatchTest (($detect.Invoke($null, $null) -eq -1) -and
            !(Test-Path -LiteralPath $backup) -and ((Get-FileHash -LiteralPath $target).Hash -eq $stock)) 'opening leaves stock file untouched'
        Assert-PatchTest ($preferred.Invoke($null, $null) -eq 4) 'missing config defaults to 32:9'
        Confirm-Rejection -1 5 'selection'
    }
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
        [BitConverter]::GetBytes([single]$ratios[$i]).CopyTo($expected, $offset)
        $hash = [BitConverter]::ToString($sha.ComputeHash($expected)).Replace('-', '')
        Assert-PatchTest (($detect.Invoke($null, $null) -eq $i) -and
            ((Get-FileHash -LiteralPath $target).Hash -eq $hash) -and
            ((Get-FileHash -LiteralPath $backup).Hash -eq $stock)) "preset $i and backup"
    }
    Assert-PatchTest ((Get-FileHash -LiteralPath $target).Hash -eq $wide) 'known 32:9 output'
    Confirm-Rejection -1 1 'game file changed'
    [IO.File]::Delete($backup)
    Confirm-Rejection 4 -1 'backup is missing'
    Copy-Item -LiteralPath $inputFile -Destination $backup
    if ($BO1) {
        Assert-PatchTest ((Get-FileHash -LiteralPath $target).Hash -eq $wide) 'missing backup refusal preserves patch'
    }
    Invoke-TestChange 4 -1
    Assert-PatchTest ((Get-FileHash -LiteralPath $target).Hash -eq $stock) 'byte-for-byte restoration'
    $expected[100] = $expected[100] -bxor 1
    [IO.File]::WriteAllBytes($backup, $expected)
    Confirm-Rejection -1 0 'backup does not match'
    Assert-PatchTest ((Get-FileHash -LiteralPath $target).Hash -eq $stock) 'bad backup left target unchanged'
    [IO.File]::WriteAllBytes($target, $expected)
    Confirm-Rejection 4 -1 'unknown version'
    Assert-PatchTest ((Get-FileHash -LiteralPath $other).Hash -eq $stock) 'working directory ignored'
    if ($BO1) {
        Assert-PatchTest ((Get-FileHash -LiteralPath $mp).Hash -eq $stock) 'multiplayer decoy ignored'
        Assert-PatchTest ((Get-FileHash -LiteralPath $inputFile).Hash -eq $stock) 'supplied file unchanged'
        Assert-PatchTest (!(Get-ChildItem -LiteralPath $work -Filter '*.tmp')) 'no temporary data left'
    }
} finally {
    [Environment]::CurrentDirectory = $initial
    if ($sha) { $sha.Dispose() }
    foreach ($file in @($target, $backup, $other, $config, $mp)) {
        if ($file -and [IO.File]::Exists($file)) { [IO.File]::Delete($file) }
    }
    foreach ($folder in @($players, $decoy)) {
        if ($folder -and [IO.Directory]::Exists($folder)) { [IO.Directory]::Delete($folder) }
    }
    # Windows PowerShell keeps the loaded assembly open until the process exits.
    try { [IO.File]::Delete($tool); [IO.Directory]::Delete($work) }
    catch { Write-Verbose "Temporary patcher may remain at $tool" }
}
