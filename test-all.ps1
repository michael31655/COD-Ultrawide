# Run every suite in its own PowerShell 7 process to isolate loaded assemblies.
param(
    [Parameter(Mandatory)][hashtable]$Originals,
    [switch]$UseRelease,
    [switch]$Preview
)
$ErrorActionPreference = 'Stop'
$games = @('MW2','MW3','BO1','BO2','Ghosts','COD4','WaW')
$paths = @{}
foreach ($game in $games) {
    if (!$Originals[$game] -or !(Test-Path -LiteralPath $Originals[$game] -PathType Leaf)) {
        throw "Supply the original single-player EXE or unmodified backup for $game."
    }
    $paths[$game] = (Get-Item -LiteralPath $Originals[$game]).FullName
}
function Invoke-PatcherSuite([string]$ScriptName, [string[]]$Options = @()) {
    if ($UseRelease -and $ScriptName -ne 'test-ghosts.ps1') { $Options += '-UseRelease' }
    if ($Preview -and $ScriptName -eq 'test-backup.ps1') { $Options += '-Preview' }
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
foreach ($suite in 'test-waw.ps1','test-cod4.ps1','test-ghosts.ps1') {
    $total += Invoke-PatcherSuite $suite
}
$special = @{ MW2='test.ps1'; MW3='test-mw3.ps1'; BO1='test-bo1.ps1' }
foreach ($game in $games) {
    $inputArgs = @('-OriginalFile',$paths[$game])
    $gameArgs = @('-Game',$game) + $inputArgs
    if ($special.ContainsKey($game)) {
        $total += Invoke-PatcherSuite $special[$game] $inputArgs
    } else {
        $total += Invoke-PatcherSuite 'test-steam.ps1' $gameArgs
    }
    $total += Invoke-PatcherSuite 'test-backup.ps1' $gameArgs
}
Write-Output "Passed $total checks across $($games.Count) games."
