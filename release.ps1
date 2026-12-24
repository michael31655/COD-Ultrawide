# Prepare every game for a future release. The default run is local only.
param(
    [ValidatePattern('^v[0-9]+\.[0-9]+\.[0-9]+$')][string]$Tag,
    [switch]$Publish
)
$ErrorActionPreference = 'Stop'
$repo = 'michael31655/COD-Ultrawide'
$names = @('MW2-Ultrawide.exe','MW3-Ultrawide.exe','WaW-Ultrawide-Experimental.exe','COD4-Ultrawide-Experimental.exe','BO1-Ultrawide-Experimental.exe','BO2-Ultrawide-Experimental.exe','Ghosts-Ultrawide-Experimental.exe')
$assets = @()
# Preparation builds under bin. Publishing must use the exact tested, committed
# copies in the repository root, since rebuilding changes their checksums.
$assetRoot = $PSScriptRoot
if (!$Publish) {
    & (Join-Path $PSScriptRoot 'build.ps1') | Out-Null
    $assetRoot = Join-Path $PSScriptRoot 'bin'
}
foreach ($name in $names) {
    $asset = Join-Path $assetRoot $name
    if (!(Test-Path -LiteralPath $asset -PathType Leaf) -or (Get-Item -LiteralPath $asset).Length -eq 0) {
        throw "Missing release asset $name"
    }
    $assets += $asset
    Get-FileHash -LiteralPath $asset
}
if (-not $Publish) { return }
if (!$Tag) { throw 'Specify a new version tag with -Tag.' }
Push-Location -LiteralPath $PSScriptRoot
try {
    $pending = git status --porcelain --untracked-files=normal
    if ($LASTEXITCODE -ne 0 -or $pending) { throw 'Publish from a clean Git checkout.' }
    $head = git rev-parse HEAD
    if ($LASTEXITCODE -ne 0 -or !$head) { throw 'Cannot read the local commit.' }
    $remote = gh api "repos/$repo/commits/main" --jq '.sha'
    if ($LASTEXITCODE -ne 0 -or $remote -ne $head) { throw 'Check out the current remote main commit before publishing.' }
    foreach ($asset in $assets) {
        $name = Split-Path $asset -Leaf
        $committed = git rev-parse "HEAD:$name"
        if ($LASTEXITCODE -ne 0 -or !$committed) { throw "Missing tracked asset $name" }
        $local = git hash-object --no-filters -- $name
        if ($LASTEXITCODE -ne 0 -or $local -ne $committed) { throw "Asset differs from commit $name" }
    }
    $notes = 'Download one Windows x64 EXE for your game. MW2 and MW3 target Steam single-player builds 25374375 and 24615914 respectively. Experimental builds were file-tested on Steam copies of COD4 (2737681), World at War (252004), Black Ops (87954), Black Ops II campaign (26246181) and Ghosts campaign (24723416). In-game visuals remain unverified. Apply patch saves and verifies the original beside the game EXE automatically. Close the game and choose Restore original to undo.'
    & gh release create $Tag @assets --repo $repo --target $head --title "COD Ultrawide $Tag" --notes $notes
    if ($LASTEXITCODE -ne 0) { throw 'Check the release on GitHub before retrying.' }
} finally { Pop-Location }
