param(
    [ValidatePattern('^v[0-9]+\.[0-9]+\.[0-9]+$')][string]$Tag,
    [switch]$Publish,
    [switch]$Update,
    [switch]$DryRun
)
$ErrorActionPreference = 'Stop'
$repo = 'michael31655/COD-Ultrawide'
$games = @('COD4','WaW','MW2','BO1','MW3','Ghosts','AW')
$assets = @()
$assetRoot = Join-Path $PSScriptRoot 'games'
if ($Update) { $Publish = $true }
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
foreach ($name in 'COD1/COD1-Ultrawide-patcher.exe','UO/UO-Ultrawide-patcher.exe','COD2/COD2-Ultrawide-patcher.exe','BO2/BO2-Ultrawide-patcher.exe','BO3/BO3-Ultrawide-patcher.exe','IW/IW-Ultrawide-patcher.exe') {
    $asset = Join-Path $PSScriptRoot "games/$name"
    if (!(Test-Path -LiteralPath $asset -PathType Leaf)) { throw "Missing release asset $name" }
    $assets += $asset
    Get-FileHash -LiteralPath $asset
}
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
    $listed = @{}
    Select-String -Path 'docs/CHECKSUMS.md' -Pattern '`(\w+-Ultrawide-patcher\.exe)` \| `(\w{64})`' | ForEach-Object { $listed[$_.Matches[0].Groups[1].Value] = $_.Matches[0].Groups[2].Value }
    if ($listed.Count -ne $assets.Count) { throw 'docs/CHECKSUMS.md does not list every patcher.' }
    foreach ($asset in $assets) {
        if ((Get-FileHash -LiteralPath $asset).Hash -ne $listed[(Split-Path $asset -Leaf)]) { throw "docs/CHECKSUMS.md is wrong for $asset" }
    }
    $old = gh api "repos/$repo/releases/latest" | ConvertFrom-Json
    if ($LASTEXITCODE -ne 0) { throw 'Cannot read the latest release.' }
    if ($Update) { if ($Tag -ne $old.tag_name) { throw "Only the newest release, $($old.tag_name), can be updated." } }
    elseif ([version]$Tag.TrimStart('v') -le [version]$old.tag_name.TrimStart('v')) { throw "$Tag is not higher than $($old.tag_name)." }
    $notes = @'
Play classic Call of Duty campaigns on ultrawide monitors from 21:9 to 32:9. **64-bit Windows, campaign only.** Tested in the games by one person at 5120 x 1440 only.

**[Choose your game and download](https://github.com/michael31655/COD-Ultrawide#choose-your-game)**, or take its file from the bottom of this page.

> [!WARNING]
> **Remove the mod before you play online.** This goes for multiplayer in Call of Duty 4, Black Ops, Black Ops II, **Ghosts**, Advanced Warfare, Black Ops III and Infinite Warfare, and for Zombies in Black Ops II, Black Ops III and Infinite Warfare. With the last two it **could get you banned**, because everything uses the same EXE. The installers do not warn you about this.

### What's new in 0.5.2

**Seen working in the game:**

- **FOV slider** from 65 to 105 in Call of Duty (2003), United Offensive, Call of Duty 2, Call of Duty 4 and World at War. It starts at the game's own value and changes nothing until you move it.
- **Call of Duty 4:** missions load again without the "Ran out of memory" crash. The smoke in the main menu covers the whole screen.
- **Black Ops:** the "Press Any Key" screen is 16:9 with black sides.
- **Black Ops II:** black sides on the start screen.
- **Ghosts:** movies are 16:9 with black sides, and the water effect covers the whole screen. The patcher now also adds `hid.dll`, and sets what ReShade needs. That setting was tried by hand for the whole campaign, not yet through the patcher.
- **Advanced Warfare:** cutscenes are 16:9 and centered.

**Included, but only tested outside the games. Nobody has seen these in a game yet, so they may not work:**

- **FOV slider** in Modern Warfare 2, Modern Warfare 3, Black Ops, Ghosts and Advanced Warfare. In Advanced Warfare the mod's log shows that the game took the new value, but nobody has checked the picture. These five installers were replaced after this release first went up, to add the slider.
- **Modern Warfare 3:** the HUD fix is part of the patch, without its own button.
- **Black Ops II:** black sides beside all movies, HUD of modern-day missions out to the edges, credits in 16:9.
- **Ghosts:** main menu picture, space helmet, and the ending on the beach.
- **Advanced Warfare:** menu backgrounds, pop-up messages, turret HUD, upgrade screen, homing launcher, green healing edge, the size in Fullscreen, and an optional button against stutter on high vram GPUs.

**Black Ops II, Ghosts and Advanced Warfare:** Advanced Warfare crashed once while quitting, because of the mod. All three have a fix for that. With it, each of them was started and closed once without a crash. Longer play was not tested.

**New installer window in every game.**

- **Used in real game folders:** Call of Duty (2003), United Offensive, Call of Duty 2, Call of Duty 4, World at War, Modern Warfare 2, Black Ops II, Ghosts and Advanced Warfare.
- **Only tested on copies of the games:** Modern Warfare 3, Black Ops, Black Ops III and Infinite Warfare.
- All of them except World at War and Black Ops II were changed once more after that, for the resolution list and the slider. Those exact files were only tested on copies.

### Install

1. Close the game. Put the patcher beside the game's EXE and run it.
2. Select your resolution and click **Apply patch** or **Install mod**.
3. Start the campaign at your monitor's native resolution, with the aspect ratio on **Auto**.

**Update:** open the new patcher and click **Update patch** or **Update mod** if it is offered. **Undo:** click **Restore original** or **Remove mod**. [Full instructions](https://github.com/michael31655/COD-Ultrawide#installation)

**Black Ops III:** start the game once before you install.

### Known issues

- **All games:** cutscenes that nobody has checked may look stretched or cropped, and some campaigns have not been played to the end with the mod yet.
- **FOV slider:** not confirmed in five games, see above. Aiming, scopes, vehicles and cutscenes were not checked in any game. In Modern Warfare 2 and 3 a new value should count from the next mission. The last scene of United Offensive sets FOV back to 80.
- **Call of Duty (2003) and United Offensive:** a few rare messages may be stretched.
- **Call of Duty 4:** crashed during missions in earlier tests, and only short tests were made since. Pressing F12, the Steam screenshot key, in a mission can still crash it.
- **Black Ops:** a couple of movies have very bright white sides.
- **Black Ops II:** modern-day missions have a slightly tinted 16:9 box in the middle, some movies have white sides, and the credits are stretched, unless the new fixes work.
- **Ghosts:** the main menu picture and the edges of the space helmet are stretched, and the ending shows a 16:9 box, unless the new fixes work.
- **Advanced Warfare:** menu backgrounds, pop-up messages and the turret HUD are stretched. The upgrade screen is out of place and the mouse does not match it. The homing launcher and the healing effect show a 16:9 box, and Fullscreen can look stretched. All of this unless the new fixes work. Borderless menus can be zoomed in too far, and there is some stutter.
- **Black Ops III:** objective icons may jump around, and fire, smoke and dust may move when you turn. Fixes for both are included since 0.5.1 but not confirmed. Some lights and details only appear up close.

The patchers are not signed, so Windows may show a warning. You can [compare the checksum](https://github.com/michael31655/COD-Ultrawide/blob/main/docs/CHECKSUMS.md) of your download, and see [what they change on your PC](https://github.com/michael31655/COD-Ultrawide#what-the-patchers-do-to-your-pc). Every change can be undone.
'@
    if (!$notes.Contains("What's new in $($Tag.TrimStart('v'))`n") -and !$notes.Contains("What's new in $($Tag.TrimStart('v'))`r`n")) { throw "The notes have no What's new for $Tag." }
    if ($Update) {
        $changed = @($assets | Where-Object {
            $leaf = Split-Path $_ -Leaf; $digest = 'sha256:' + (Get-FileHash -LiteralPath $_).Hash.ToLowerInvariant()
            !($old.assets | Where-Object { $_.name -eq $leaf -and $_.digest -eq $digest }) })
        "Update of $Tag, changed files: $(($changed | ForEach-Object { Split-Path $_ -Leaf }) -join ', ')"
        if ($DryRun) { return }
        if ($changed) {
            & gh release upload $Tag @changed --repo $repo --clobber
            if ($LASTEXITCODE -ne 0) { throw 'Check the files of the release on GitHub.' }
        }
        & gh release edit $Tag --repo $repo --notes $notes
        if ($LASTEXITCODE -ne 0) { throw 'The files are updated, the text is not.' }
        return
    }
    if ($DryRun) { "Ready to publish $Tag with $($assets.Count) patchers."; return }
    & gh release create $Tag @assets --repo $repo --target $head --title "COD Ultrawide $Tag" --notes $notes --latest
    if ($LASTEXITCODE -ne 0) { throw 'Check the release on GitHub before retrying.' }
} finally { Pop-Location }
