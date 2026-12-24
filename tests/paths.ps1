function Get-PatcherPath([string]$Id, [switch]$UseRelease) {
    $project = Split-Path $PSScriptRoot -Parent
    $dir = 'games'
    if (!$UseRelease) {
        & (Join-Path $project 'build.ps1') -Game $Id | Out-Null
        $dir = 'bin'
    }
    $path = Join-Path $project "$dir\$Id\$Id-Ultrawide-patcher.exe"
    if (!(Test-Path -LiteralPath $path -PathType Leaf)) { throw "Missing patcher $path" }
    return $path
}
