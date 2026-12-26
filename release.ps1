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
# Built in experiments/. build.ps1 does not build these, so both modes use the committed copies.
foreach ($name in 'COD1\COD1-Ultrawide-patcher.exe','UO\UO-Ultrawide-patcher.exe','COD2\COD2-Ultrawide-patcher.exe','BO2\BO2-Ultrawide-patcher.exe','BO3\BO3-Ultrawide-patcher.exe','IW\IW-Ultrawide-patcher.exe') {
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
Play classic Call of Duty campaigns on ultrawide monitors from 21:9 to 32:9. Download one file for your game. **64-bit Windows, campaign only.**

| Game | Download | Single-player EXE | Tested in the game | Full campaign Tested | Works |
| --- | --- | --- | --- | :---: | :---: |
| Call of Duty (2003) | [COD1-Ultrawide-patcher.exe](https://github.com/michael31655/COD-Ultrawide/releases/latest/download/COD1-Ultrawide-patcher.exe) | `CoDSP.exe` | Short tests at 5120 x 1440, Steam build 60145 | :white_large_square: | :white_check_mark: |
| Call of Duty: United Offensive (2004) | [UO-Ultrawide-patcher.exe](https://github.com/michael31655/COD-Ultrawide/releases/latest/download/UO-Ultrawide-patcher.exe) | `CoDUOSP.exe` | Short tests at 5120 x 1440, Steam build 1024 | :white_large_square: | :white_check_mark: |
| Call of Duty 2 (2005) | [COD2-Ultrawide-patcher.exe](https://github.com/michael31655/COD-Ultrawide/releases/latest/download/COD2-Ultrawide-patcher.exe) | `CoD2SP_s.exe` | Short tests at 5120 x 1440, Steam build 76657 | :white_large_square: | :white_check_mark: |
| Call of Duty 4: Modern Warfare (2007) | [COD4-Ultrawide-patcher.exe](https://github.com/michael31655/COD-Ultrawide/releases/latest/download/COD4-Ultrawide-patcher.exe) | `iw3sp.exe` | Short test, Steam build 2737681 | :white_large_square: | :white_check_mark: |
| World at War (2008) | [WaW-Ultrawide-patcher.exe](https://github.com/michael31655/COD-Ultrawide/releases/latest/download/WaW-Ultrawide-patcher.exe) | `CoDWaW.exe` | Short test, Steam build 252004 | :white_large_square: | :white_check_mark: |
| Modern Warfare 2 (2009) | [MW2-Ultrawide-patcher.exe](https://github.com/michael31655/COD-Ultrawide/releases/latest/download/MW2-Ultrawide-patcher.exe) | `iw4sp.exe` | Full campaign, Steam build 25374375 | :ballot_box_with_check: | :white_check_mark: |
| Black Ops (2010) | [BO1-Ultrawide-patcher.exe](https://github.com/michael31655/COD-Ultrawide/releases/latest/download/BO1-Ultrawide-patcher.exe) | `BlackOps.exe` | Full campaign, Steam build 87954 | :ballot_box_with_check: | :white_check_mark: |
| Modern Warfare 3 (2011) | [MW3-Ultrawide-patcher.exe](https://github.com/michael31655/COD-Ultrawide/releases/latest/download/MW3-Ultrawide-patcher.exe) | `iw5sp.exe` | Full campaign, Steam build 24615914 | :ballot_box_with_check: | :white_check_mark: |
| Black Ops II (2012) | [BO2-Ultrawide-patcher.exe](https://github.com/michael31655/COD-Ultrawide/releases/latest/download/BO2-Ultrawide-patcher.exe) | `t6sp.exe` | Short tests at 5120 x 1440, Steam build 26246181 | :white_large_square: | :white_check_mark: |
| Ghosts (2013) | [Ghosts-Ultrawide-patcher.exe](https://github.com/michael31655/COD-Ultrawide/releases/latest/download/Ghosts-Ultrawide-patcher.exe) | `iw6sp64_ship.exe` | Short test, Steam build 24723416 | :white_large_square: | :white_check_mark: |
| Advanced Warfare (2014) | [AW-Ultrawide-patcher.exe](https://github.com/michael31655/COD-Ultrawide/releases/latest/download/AW-Ultrawide-patcher.exe) | `s1_sp64_ship.exe` | Short test at 5120 x 1440, Steam build 24781812 | :white_large_square: | :white_check_mark: |
| Black Ops III (2015) | [BO3-Ultrawide-patcher.exe](https://github.com/michael31655/COD-Ultrawide/releases/latest/download/BO3-Ultrawide-patcher.exe) | `BlackOps3.exe` (shared) | Menus, safehouse and part of the first mission at 5120 x 1440, Steam build 24784313. **Ban risk online** | :white_large_square: | :white_check_mark: |
| Infinite Warfare (2016) | [IW-Ultrawide-patcher.exe](https://github.com/michael31655/COD-Ultrawide/releases/latest/download/IW-Ultrawide-patcher.exe) | `iw7_ship.exe` (shared) | HUD fix, short test at 5120 x 1440, Steam build 2715288. **Ban risk online** | :white_large_square: | :white_check_mark: |

**What the marks mean:**

- **Works** :white_check_mark: The fix was confirmed in the game, in most cases in a short test. Later missions may still have problems.
- **Full campaign Tested** :ballot_box_with_check: The campaign was also played from start to finish without issues. :white_large_square: Not yet.

One player did all the testing in the games, on a 5120 x 1440 screen. Other sizes were only checked outside the games.

**Remove the mod before you play online.** This goes for multiplayer in Black Ops, Black Ops II, Advanced Warfare, Black Ops III and Infinite Warfare, and for Zombies in Black Ops II, Black Ops III and Infinite Warfare. Black Ops III and Infinite Warfare are the riskiest. Each uses one EXE for everything, so the mod would load online too and **could get you banned**.

### How to install

1. Close the game. Put the patcher beside the single-player EXE from the table and run it.
2. Select your resolution, for example **32:9** for 5120 x 1440, and click **Apply patch** or **Install mod**.
3. Start the campaign at your monitor's native resolution, with the aspect ratio on **Auto**.

To undo, close the game and click **Restore original** or **Remove mod**. If you have an older version, open the new patcher and click its install or update button.

### Good to know

- **Black Ops III:** start the game once before you install. The patcher sets **Field of View** to 120, and **Remove mod** puts your old value back. ReShade works next to it if its file is named `dxgi.dll`, not `d3d11.dll`. The scrolling text at the start of the first mission may still look stretched. The current version, without hotkeys, has not been started in the game yet. The version before it was confirmed.
- **Infinite Warfare:** the mod fixes only the HUD, because the game fills the screen by itself. The current version, without hotkeys, has not been started in the game yet. The version before it was confirmed. The full campaign has not been played with it yet.
- **Black Ops II:** cutscenes between missions are no longer cropped.
- **Modern Warfare 3:** the HUD fix is included. If you have an older patch installed, click **Apply HUD fix**.
- **First three games:** the patcher sets the resolution, so leave the Steam launch options empty.
- **Cutscenes** may still look stretched or cropped in most games.

### Before you run it

- The patchers are not signed, so Windows may warn about an unknown publisher. You can [compare the checksum](https://github.com/michael31655/COD-Ultrawide/blob/main/docs/CHECKSUMS.md) of your download.
- They contain no code that goes online, and all source code is in the repository. [What the patchers do to your PC](https://github.com/michael31655/COD-Ultrawide#what-the-patchers-do-to-your-pc) lists every change.
- The windows of the first three games and Black Ops II still say "test", and World at War says "Experimental". These are the confirmed files.

[Full instructions and help](https://github.com/michael31655/COD-Ultrawide#installation) | [Notes on each game](https://github.com/michael31655/COD-Ultrawide/tree/main/docs)

The "Source code" files below hold only the first Modern Warfare 2 version. The current source is on the [main page](https://github.com/michael31655/COD-Ultrawide).
'@
    & gh release create $Tag @assets --repo $repo --target $head --title "COD Ultrawide $Tag" --notes $notes
    if ($LASTEXITCODE -ne 0) { throw 'Check the release on GitHub before retrying.' }
} finally { Pop-Location }
