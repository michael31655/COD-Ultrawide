# Prepares and publishes a release. The default run is local only.
# Every publish makes a new release with all patchers and never changes an old one.
# Before each release, update "What's new" and "Known issues" in the notes below.
# The table of games is only in README.md. New check marks in it are listed under "What's new".
param(
    [ValidatePattern('^v[0-9]+\.[0-9]+\.[0-9]+$')][string]$Tag,
    [switch]$Publish,
    [switch]$DryRun # with -Publish: every check, but no release
)
$ErrorActionPreference = 'Stop'
$repo = 'michael31655/COD-Ultrawide'
$games = @('COD4','WaW','MW2','BO1','MW3','Ghosts','AW')
$assets = @()
# Preparation builds under bin. Publishing must use the exact tested, committed
# copies under games, since rebuilding changes their checksums.
$assetRoot = Join-Path $PSScriptRoot 'games'
if (!$Publish) {
    & (Join-Path $PSScriptRoot 'build.ps1') | Out-Null
    $assetRoot = Join-Path $PSScriptRoot 'bin'
}
foreach ($id in $games) {
    $name = "$id-Ultrawide-patcher.exe"
    $asset = Join-Path $assetRoot "$id/$name"
    if (!(Test-Path -LiteralPath $asset -PathType Leaf) -or (Get-Item -LiteralPath $asset).Length -eq 0) {
        throw "Missing release asset $name"
    }
    $assets += $asset
    Get-FileHash -LiteralPath $asset
}
# Built with the script in their own games/<ID> folder, not by build.ps1, so both modes use the committed copies.
foreach ($name in 'COD1/COD1-Ultrawide-patcher.exe','UO/UO-Ultrawide-patcher.exe','COD2/COD2-Ultrawide-patcher.exe','BO2/BO2-Ultrawide-patcher.exe','BO3/BO3-Ultrawide-patcher.exe','IW/IW-Ultrawide-patcher.exe') {
    $asset = Join-Path $PSScriptRoot "games/$name"
    if (!(Test-Path -LiteralPath $asset -PathType Leaf)) { throw "Missing release asset $name" }
    $assets += $asset
    Get-FileHash -LiteralPath $asset
}
# Every release has the patcher of every game, also those that did not change.
foreach ($folder in Get-ChildItem -LiteralPath (Join-Path $PSScriptRoot 'games') -Directory) {
    if (!($assets | Where-Object { (Split-Path $_ -Leaf) -eq "$($folder.Name)-Ultrawide-patcher.exe" })) { throw "The release has no patcher for $($folder.Name)." }
}
if ($assets.Count -lt 13) { throw "Only $($assets.Count) patchers. A release has all of them." }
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
        $name = [IO.Path]::GetRelativePath($PSScriptRoot,$asset).Replace('\','/')
        $committed = git rev-parse "HEAD:$name"
        if ($LASTEXITCODE -ne 0 -or !$committed) { throw "Missing tracked asset $name" }
        $local = git hash-object --no-filters -- $name
        if ($LASTEXITCODE -ne 0 -or $local -ne $committed) { throw "Asset differs from commit $name" }
    }
    # The checksum page has to list exactly these files.
    $listed = @{}
    Select-String -Path 'docs/CHECKSUMS.md' -Pattern '`(\w+-Ultrawide-patcher\.exe)` \| `(\w{64})`' | ForEach-Object { $listed[$_.Matches[0].Groups[1].Value] = $_.Matches[0].Groups[2].Value }
    if ($listed.Count -ne $assets.Count) { throw 'docs/CHECKSUMS.md does not list every patcher.' }
    foreach ($asset in $assets) {
        if ((Get-FileHash -LiteralPath $asset).Hash -ne $listed[(Split-Path $asset -Leaf)]) { throw "docs/CHECKSUMS.md is wrong for $asset" }
    }
    # Always a new and higher number.
    $old = gh api "repos/$repo/releases/latest" | ConvertFrom-Json
    if ($LASTEXITCODE -ne 0) { throw 'Cannot read the latest release.' }
    if ([version]$Tag.TrimStart('v') -le [version]$old.tag_name.TrimStart('v')) { throw "$Tag is not higher than $($old.tag_name)." }
    # The exact text of the release page.
    $notes = @'
Play classic Call of Duty campaigns on ultrawide monitors from 21:9 to 32:9. **64-bit Windows, campaign only.**

**[Choose your game and download](https://github.com/michael31655/COD-Ultrawide#choose-your-game)**, or take its file from the bottom of this page.

### What's new in 0.5.1

- **Call of Duty (2003) and United Offensive:** intro movies show again. Main menu and loading screens are no longer stretched.
- **Call of Duty 2:** intro movies are no longer stretched. **Restore original** also puts the subtitles back.
- **All three:** more wide screen sizes in the list.
- **Call of Duty 4, World at War, Modern Warfare 2 and Modern Warfare 3:** movies in 16:9 with black sides.
- **Modern Warfare 3:** main menu no longer looks stretched or pixelated.
- **Black Ops:** "Press Any Key" screen in 16:9 with black sides. *Not yet tested in the game.*
- **Black Ops III:**
  - The mouse moves over the whole screen in menus.
  - The scrolling text scene keeps its shape.
  - The spare ammo count is back in its box.
  - Steadier icons in the safehouse. *Not yet tested in the game.*
  - Fire, smoke and dust stay in place when you turn. *Not yet tested in the game.*

**Call of Duty 4** now also adds `ddraw.dll`. Click **Restore original** before you play multiplayer.

Something wrong with a new fix? The previous versions are in [0.5.0](https://github.com/michael31655/COD-Ultrawide/releases/tag/v0.5.0).

### Install

1. Close the game. Put the patcher beside the game's EXE and run it.
2. Select your resolution and click **Apply patch** or **Install mod**.
3. Start the campaign at your monitor's native resolution, with the aspect ratio on **Auto**.

**Update:** open the new patcher and click its install or update button. **Undo:** click **Restore original** or **Remove mod**. [Full instructions](https://github.com/michael31655/COD-Ultrawide#installation)

**Black Ops III:** start the game once before you install.

**Remove the mod before you play online.** With Black Ops III and Infinite Warfare it **could get you banned**, because multiplayer and Zombies use the same EXE.

### Known issues

- **All games:** cutscenes may look stretched or cropped, and most campaigns have not been played to the end with the mod yet. Only tested in the games at 5120 x 1440.
- **Call of Duty (2003) and United Offensive:** a few rare messages may be stretched.
- **Black Ops:** a couple of cutscenes have very bright white sides.
- **Black Ops II:** cutscenes during a mission have a fix that is not confirmed yet.
- **Advanced Warfare:** in borderless mode the menus may be zoomed in too far to read.
- **Call of Duty 4:** the F12 screenshot key can stop the game with an error on very wide screens.
- **Black Ops III:** objective icons may still jump around. Some lights and details only appear up close.

The patchers are not signed, so Windows may show a warning. You can [compare the checksum](https://github.com/michael31655/COD-Ultrawide/blob/main/docs/CHECKSUMS.md) of your download, and see [what they change on your PC](https://github.com/michael31655/COD-Ultrawide#what-the-patchers-do-to-your-pc). Every change can be undone.
'@
    if (!$notes.Contains("What's new in $($Tag.TrimStart('v'))`n") -and !$notes.Contains("What's new in $($Tag.TrimStart('v'))`r`n")) { throw "The notes have no What's new for $Tag." }
    if ($DryRun) { "Ready to publish $Tag with $($assets.Count) patchers."; return }
    & gh release create $Tag @assets --repo $repo --target $head --title "COD Ultrawide $Tag" --notes $notes --latest
    if ($LASTEXITCODE -ne 0) { throw 'Check the release on GitHub before retrying.' }
} finally { Pop-Location }
