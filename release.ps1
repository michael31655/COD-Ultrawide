# Prepare every game for a future release. The default run is local only.
param(
    [ValidatePattern('^v[0-9]+\.[0-9]+\.[0-9]+$')][string]$Tag,
    [switch]$Publish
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
    $asset = Join-Path $assetRoot "$id\$name"
    if (!(Test-Path -LiteralPath $asset -PathType Leaf) -or (Get-Item -LiteralPath $asset).Length -eq 0) {
        throw "Missing release asset $name"
    }
    $assets += $asset
    Get-FileHash -LiteralPath $asset
}
# Built in experiments/ and confirmed in game. build.ps1 does not build these, so both modes use the committed copies.
foreach ($name in 'COD1\COD1-Ultrawide-patcher.exe','UO\UO-Ultrawide-patcher.exe','COD2\COD2-Ultrawide-patcher.exe','BO2\BO2-Ultrawide-patcher.exe','BO3\BO3-Ultrawide-patcher.exe') {
    $asset = Join-Path $PSScriptRoot "games\$name"
    if (!(Test-Path -LiteralPath $asset -PathType Leaf)) { throw "Missing release asset $name" }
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
        $name = [IO.Path]::GetRelativePath($PSScriptRoot,$asset).Replace('\','/')
        $committed = git rev-parse "HEAD:$name"
        if ($LASTEXITCODE -ne 0 -or !$committed) { throw "Missing tracked asset $name" }
        $local = git hash-object --no-filters -- $name
        if ($LASTEXITCODE -ne 0 -or $local -ne $committed) { throw "Asset differs from commit $name" }
    }
    $notes = @'
Download one Windows x64 patcher for your game. **Campaign only.** Place it beside the listed single-player EXE. Leave multiplayer and separate Zombies executables untouched.

| Game | Single-player EXE | Status | Full campaign Tested | Works |
| --- | --- | --- | :---: | :---: |
| Call of Duty (2003), campaign | `CoDSP.exe` | Confirmed in game in short tests at 5120 x 1440 only, test build 5 for Steam build 60145. Edits two of the game's own DLL files and its settings. Download `COD1-Ultrawide-patcher.exe`. | :white_large_square: | :white_check_mark: |
| Call of Duty: United Offensive (2004), campaign | `CoDUOSP.exe` | Confirmed in game in short tests at 5120 x 1440 only, test build 5 for Steam build 1024. Edits two of the game's own DLL files and its settings. Download `UO-Ultrawide-patcher.exe`. | :white_large_square: | :white_check_mark: |
| Call of Duty 2 (2005), campaign | `CoD2SP_s.exe` | Confirmed in game in short tests at 5120 x 1440 only, test build 3 for Steam build 76657. Edits one of the game's own DLL files and its settings. Download `COD2-Ultrawide-patcher.exe`. | :white_large_square: | :white_check_mark: |
| Call of Duty 4: Modern Warfare (2007), campaign | `iw3sp.exe` | Confirmed in game, file-tested on Steam build 2737681 | :white_large_square: | :white_check_mark: |
| World at War (2008), campaign | `CoDWaW.exe` | Confirmed in game, file-tested on Steam build 252004 | :white_large_square: | :white_check_mark: |
| Modern Warfare 2 (2009), campaign | `iw4sp.exe` | Confirmed in game, file-tested on Steam build 25374375 | :ballot_box_with_check: | :white_check_mark: |
| Black Ops (2010), campaign | `BlackOps.exe` | Confirmed in game, file-tested on Steam build 87954 | :ballot_box_with_check: | :white_check_mark: |
| Modern Warfare 3 (2011), campaign | `iw5sp.exe` | Confirmed in game, file-tested on Steam build 24615914 | :ballot_box_with_check: | :white_check_mark: |
| Black Ops II (2012), campaign | `t6sp.exe` | Confirmed in game at 5120 x 1440 only, DLL test build 4 for Steam build 26246181. Adds one mod file. Download `BO2-Ultrawide-patcher.exe`. | :white_large_square: | :white_check_mark: |
| Ghosts (2013), campaign | `iw6sp64_ship.exe` | Confirmed in game, file-tested on Steam build 24723416 | :white_large_square: | :white_check_mark: |
| Advanced Warfare (2014), campaign | `s1_sp64_ship.exe` | Confirmed in game, file-tested on Steam build 24781812 | :white_large_square: | :white_check_mark: |
| Black Ops III (2015), campaign | `BlackOps3.exe` (shared) | Confirmed in game at 5120 x 1440 only, in the menus, the safehouse and part of the first mission, on Steam build 24784313. Adds one mod file. **Ban risk online**, see below. Download `BO3-Ultrawide-patcher.exe`. | :white_large_square: | :white_check_mark: |
| Infinite Warfare (2016), campaign | `iw7_ship.exe` (shared) | **In testing**, DLL test build for Steam build 2715288. Not yet run in game, no download. [Test build source](https://github.com/michael31655/COD-Ultrawide/tree/main/experiments/IW-DLL-test). | :white_large_square: | :yellow_circle: |
| Call of Duty: Modern Warfare Remastered (2017), campaign | `h1_sp64_ship.exe` | **In testing**, DLL test build for Steam build 4038607. Not yet run in game, no download. [Test build source](https://github.com/michael31655/COD-Ultrawide/tree/main/experiments/MWR-DLL-test). | :white_large_square: | :yellow_circle: |
| Call of Duty: Modern Warfare 2 Campaign Remastered (2020), campaign | `MW2CR.exe` | **In testing**, DLL test build for Battle.net version 1.1.3.1279292, aimed at 32:9 screens in general. Not yet run in game, no download. [Test build source](https://github.com/michael31655/COD-Ultrawide/tree/main/experiments/MW2CR-DLL-test). | :white_large_square: | :yellow_circle: |

**Works:** :white_check_mark: confirmed in game, :yellow_circle: still in testing, :x: known to be broken. **Full campaign Tested:** :ballot_box_with_check: played from start to finish with the patch installed and no issues, :white_large_square: not yet.

**In testing:** Infinite Warfare, Modern Warfare Remastered and Modern Warfare 2 Campaign Remastered have test builds that add one mod file and leave the game EXE original. None has been run in game yet, so only the [source](https://github.com/michael31655/COD-Ultrawide/tree/main/experiments) is available, not a download. The one for Modern Warfare 2 Campaign Remastered has a single 32:9 setting meant for 3840 x 1080, 5120 x 1440 and 7680 x 2160.

**Black Ops III** was added on December 25, 2026. `BO3-Ultrawide-patcher.exe` adds one file, `d3d11.dll`, and never edits the game EXE. The mod corrects the picture while the game draws it: the 3D view fills the screen without stretching, the HUD and menus keep their shape, and 16:9 scenes and videos stay 16:9 with black sides. A player confirmed it at **5120 x 1440 only**, in the menus, the safehouse and part of the first mission. Nobody has played the full campaign with it yet, and other screen sizes have not been tried in the game.

- **Field of View is set to 120 for you.** **Install mod** changes that one line in the game's settings file, and **Remove mod** puts your old value back. With the mod, 120 looks like about 74. At lower settings, objects can be missing near the sides. If you have never started the game, start it once before you install.
- **Not confirmed yet:** the scene with scrolling text on black at the start of the first mission was stretched in an earlier build. This version has a fix that nobody has seen working in the game yet.
- **Known quirks:** in menus the pointer stays in the middle 16:9 part of the screen, where all the buttons are. The background can flicker for a single frame when a menu opens.
- **ReShade** works next to the mod if its file is named `dxgi.dll`. As `d3d11.dll` it takes the name this mod needs, and the patcher then stops without changing anything.
- **Keys:** F9 turns the fix off and on. F10 saves one frame to the game folder for a bug report.

**Remove the mod before playing multiplayer or Zombies.** They use the same EXE, so the mod would load there too and could get you banned.

**Black Ops II** now installs a mod file. `BO2-Ultrawide-patcher.exe` adds one file, `faultrep.dll`, and leaves the game EXE original. A player confirmed it in a short campaign test at **5120 x 1440 only**, including the HUD, the menus, loading a save and dying, on December 25, 2026. It was updated later that day: cutscenes between missions are no longer cropped at the top and bottom. They now play whole in the center, with black sides, which the player confirmed. The mission title at the bottom left is also corrected. Cutscenes that play during a mission have a similar fix that has not been seen in game yet. If you have the version from earlier that day, open the new one and click **Update mod**. If you used the older patcher that edited the EXE, **Install mod** puts the original EXE back first. **Remove the mod before playing multiplayer or Zombies.**

**First three games:** Call of Duty (2003), United Offensive and Call of Duty 2 have patchers that back up and then edit the game's own DLL files and settings. Their windows, and the Black Ops II one, still say "test build". The EXE and the multiplayer files stay original. A player confirmed all three in short tests at **5120 x 1440 only**, on December 25, 2026. The other sizes were checked only outside the games, and no full campaign has been played yet. In Call of Duty 2 at 32:9, **Restore original** puts everything back except the subtitles, which stay centered. The [fix by hand](https://github.com/michael31655/COD-Ultrawide/blob/main/experiments/COD2-test/README.md) is one line in a settings file.

**Ban risk:** Black Ops III and Infinite Warfare each use one EXE for the campaign, multiplayer and Zombies, so a mod file would also load online and could get you banned. Modern Warfare Remastered has a separate multiplayer EXE, but it uses the same folder and would load the mod file too. Activision's policy for that game does not exempt the campaign. Neither does the policy that covers Modern Warfare 2 Campaign Remastered, where a ban can also apply to other Call of Duty games.

New backups use the original EXE name plus .bak. Keep any older backup beside the game. The patcher verifies it and copies it to the new name on your next change.

World at War no longer edits the Steam EXE, which stopped the game from starting. If you used the older patcher, click **Install mod** in the new one to fix it. **Remove mod** undoes it. Black Ops and Advanced Warfare also use **Install mod**. Keep the aspect ratio on **Auto** and remove the mod before playing multiplayer. The Black Ops mod also moves the HUD in slightly from the screen edges. If you used its older patcher, click **Install mod** in the new one, which puts your original EXE back first. MW3 includes the HUD fix. For an existing aspect-only patch, select the active preset and click **Apply HUD fix**. **Apply patch** saves and verifies the original beside the single-player EXE automatically. Close the game and choose **Restore original** to undo.
'@
    & gh release create $Tag @assets --repo $repo --target $head --title "COD Ultrawide $Tag" --notes $notes
    if ($LASTEXITCODE -ne 0) { throw 'Check the release on GitHub before retrying.' }
} finally { Pop-Location }
