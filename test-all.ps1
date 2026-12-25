# Run every suite in its own PowerShell 7 process to isolate loaded assemblies.
param(
    [Parameter(Mandatory)][hashtable]$Originals,
    [switch]$UseRelease,
    [switch]$Preview,
    [switch]$AllowMissing
)
$ErrorActionPreference = 'Stop'
# BO2 is not listed: its download is built and tested in experiments/BO2-DLL-test.
$games = @('MW2','MW3','BO1','Ghosts','COD4','WaW','AW')
$paths = @{}
foreach ($game in $games) {
    if (!$Originals[$game] -or !(Test-Path -LiteralPath $Originals[$game] -PathType Leaf)) {
        if ($AllowMissing) { Write-Warning "Skipping real-file checks for $game"; continue }
        throw "Supply the original single-player EXE or unmodified backup for $game."
    }
    $paths[$game] = (Get-Item -LiteralPath $Originals[$game]).FullName
}
function Invoke-PatcherSuite([string]$ScriptName, [string[]]$Options = @()) {
    if ($UseRelease -and $ScriptName -notlike '*test-ghosts.ps1') { $Options += '-UseRelease' }
    if ($Preview -and $ScriptName -like '*test-backup.ps1') { $Options += '-Preview' }
    $result = & (Join-Path $PSHOME 'pwsh.exe') -NoProfile -File (Join-Path $PSScriptRoot $ScriptName) @Options
    $count = @($result | Where-Object { $_ -match '^PASS ' }).Count
    if ($LASTEXITCODE -ne 0 -or !$count) {
        $result | Write-Host
        throw "Failed $ScriptName $($Options -join ' ')"
    }
    Write-Host "$ScriptName $($Options -join ' ') passed $count checks"
    return $count
}
$total = 0
foreach ($scanner in 'WaW','COD4') {
    $options = @()
    if ($scanner -eq 'COD4') { $options += '-COD4' }
    if (!$paths.ContainsKey($scanner)) {
        $options += '-Menu'
        if ($Preview) { $options += '-Preview' }
        Write-Host "Using simulated $scanner files for menu and backup checks."
    }
    $total += Invoke-PatcherSuite 'tests/test-scanner.ps1' $options
}
$total += Invoke-PatcherSuite 'games/Ghosts/test-ghosts.ps1'
foreach ($game in $games) {
    if (!$paths.ContainsKey($game)) { continue }
    $inputArgs = @('-OriginalFile',$paths[$game])
    $gameArgs = @('-Game',$game) + $inputArgs
    switch ($game) {
        MW2 { $total += Invoke-PatcherSuite 'tests/test-single.ps1' $inputArgs }
        # BO1 and AW install a mod file and make no backup, so each has its own complete suite.
        BO1 { $total += Invoke-PatcherSuite 'tests/test-bo1.ps1' $inputArgs }
        MW3 { $total += Invoke-PatcherSuite 'games/MW3/test-mw3.ps1' $inputArgs }
        AW { $total += Invoke-PatcherSuite 'tests/test-aw.ps1' ($inputArgs + @('-StandIn',(Join-Path $env:WINDIR 'System32\PING.EXE'))) }
        default { $total += Invoke-PatcherSuite 'tests/test-steam.ps1' $gameArgs }
    }
    if ($game -notin 'AW','BO1') { $total += Invoke-PatcherSuite 'tests/test-backup.ps1' $gameArgs }
}
Write-Output "Passed $total checks. Steam files tested for $($paths.Count) of $($games.Count) games."
