# COD Ultrawide maintainer handoff

This page is for whoever continues the work, with no memory of earlier sessions. It holds the state of every game, the rules, and how to build, test and publish. "The player" is the owner of this project, who runs every in-game test.

**To pick up work:**

1. Read [where every game stands](#where-every-game-stands) and open that game's page. Each one starts with its current state.
2. Read the [to-do list](docs/TODO.md). It is the only task list.
3. Read [working with the player](#working-with-the-player) and the [limits](#limits) before you change or suggest anything.
4. After a test, read the [logs](#after-a-test) before you ask questions.
5. When you finish, update the game's page, the to-do list, the [polish pass](docs/POLISH-PASS.md) and the table below. Say what is confirmed in game, what is only checked outside it and what is a guess.

## Where every game stands

Last checked on December 26, 2026, about 1 AM Eastern. **The player is playing the Black Ops II campaign now.** Black Ops III comes after it, and they will take notes as they play.

| Game | State | Full campaign | Next |
| --- | --- | --- | --- |
| [Call of Duty (2003)](docs/COD1-UO-COD2.md) | Released, build 5. Confirmed in short tests | Not yet | Player tries build 6 |
| [United Offensive (2004)](docs/COD1-UO-COD2.md) | Released, build 5. Confirmed in short tests | Not yet | Player tries build 6 |
| [Call of Duty 2 (2005)](docs/COD1-UO-COD2.md) | Released, build 3. Confirmed in short tests | Not yet | Player tries build 4 |
| [Call of Duty 4 (2007)](docs/COD4.md) | Released, confirmed | Not yet | Reinstall the game first |
| [World at War (2008)](docs/WaW.md) | Released, confirmed | Not yet | Reinstall the game first |
| [Modern Warfare 2 (2009)](docs/MW2.md) | Released, confirmed | **Done** | None |
| [Black Ops (2010)](docs/BO1.md) | Released, confirmed | **Done** | None |
| [Modern Warfare 3 (2011)](docs/MW3.md) | Released, confirmed | **Done** | None |
| [Black Ops II (2012)](docs/BO2.md) | Released, build 4. Confirmed, with the cutscenes between missions | **Being played** | Player finishes the campaign |
| [Ghosts (2013)](docs/Ghosts.md) | Released, confirmed | Not yet | Full playthrough |
| [Advanced Warfare (2014)](docs/AW.md) | Released, confirmed | Not yet | Ask about borderless menus |
| [Black Ops III (2015)](docs/BO3.md) | Released, version 1.2. Confirmed in the menus, the safehouse and part of the first mission. **Known bug, in every version so far: icons in the safehouse jump.** Version 1.3 fixes it outside the game and waits for the player | After Black Ops II | Player tries 1.3 in the safehouse. Then replace the download, after their yes |
| [Infinite Warfare (2016)](docs/IW.md) | Released, version 1.1. The player confirmed that it starts and looks normal. The game does the 32:9 picture itself | Not yet | Player plays the campaign and says when they finish |

**Version 1.0** means that every game meets the four goals of the [polish pass](docs/POLISH-PASS.md) and the player has finished a full playthrough of it. The goals cover the world, the HUD, cutscenes and menus. Cutscenes count since December 26, 2026. It is still in progress. The current release is 0.5.0. See the [1.0 tasks](docs/TODO.md#version-10).

### Files and methods

| Game | Single-player EXE | What the patcher does | Released file, SHA-256 | Log in the game folder |
| --- | --- | --- | --- | --- |
| Call of Duty | `CoDSP.exe` | Edits `cgamex86.dll`, `uix86.dll` and settings | `24CAB44E...` | `COD-Ultrawide-COD1.log` |
| United Offensive | `CoDUOSP.exe` | Edits `uo_cgamex86.dll`, `uo_uix86.dll` and settings | `07B468F0...` | `COD-Ultrawide-UO.log` |
| Call of Duty 2 | `CoD2SP_s.exe` | Edits `gfx_d3d_x86_s.dll` and settings | `73EE2095...` | `main\console.log` |
| Call of Duty 4 | `iw3sp.exe` | Edits the EXE | `AF366206...` | None |
| World at War | `CoDWaW.exe` | Adds `faultrep.dll` | `9ADABF02...` | None |
| Modern Warfare 2 | `iw4sp.exe` | Edits the EXE | `414F4199...` | None |
| Black Ops | `BlackOps.exe` | Adds `XINPUT1_3.dll` | `FE5778FF...` | `COD-Ultrawide-BO1.log` |
| Modern Warfare 3 | `iw5sp.exe` | Edits the EXE | `8CD3EB38...` | None |
| Black Ops II | `t6sp.exe` | Adds `faultrep.dll` | `46498A64...` | `COD-Ultrawide-BO2.log` |
| Ghosts | `iw6sp64_ship.exe` | Edits the EXE | `4EC10A76...` | None |
| Advanced Warfare | `s1_sp64_ship.exe` | Adds `hid.dll` | `7E5E3B38...` | `COD-Ultrawide-AW.log` |
| Black Ops III | `BlackOps3.exe` (shared) | Adds `d3d11.dll` | `9E071B8C...` | `COD-Ultrawide-BO3-layer.log` |
| Infinite Warfare | `iw7_ship.exe` (shared) | Adds `dsound.dll`. **Never use test build 1**, it broke the main menu | `6CD844C8...` | `COD-Ultrawide-IW.log` |

"Shared" means that the campaign, multiplayer and Zombies use the same EXE, so a mod file also loads online.

Other pages: the [polish pass](docs/POLISH-PASS.md) with the goals for 1.0, the [update policy](docs/UPDATE-POLICY.md), the [checksums](docs/CHECKSUMS.md) of all downloads, [cutscenes in every game](docs/CUTSCENES.md), [HUD scaling](docs/HUD-STRETCH-METHOD.md) and the [Black Ops prompts](docs/BO1-popups.md).

## Working with the player

- Hand over a finished build in the game folder. The player runs it, starts the game and reports what happened. Do not ask the player to run build or test commands.
- Never change files in a game folder while that game runs, and do not start or close it. Leave ReShade files alone.
- Stay on the requested game and task. Get the exact error message before designing a fix.
- Ask before changing how a tool is used. Games that edit their EXE keep **Apply patch**, the automatic `.bak` backup and **Restore original**. Games that add a mod file use **Install mod** and **Remove mod** and make no backup, as the player requested.
- Only the player's own report makes something "confirmed in game". Mark **Full campaign Tested** only when they say they finished without issues.
- Push, publish or change the release page only when the player asks. They prefer few, larger updates. See [Publishing](#publishing).
- Build and test on Windows, in a session that runs directly on the player's PC. An earlier cloud session had no Windows shell and no write access to GitHub.

**Already decided. Do not raise these again unless the player does:**

| Game | Decision |
| --- | --- |
| Call of Duty 2 | The player found no way to save by hand, so do not ask for it. |
| Black Ops | No borderless mode. The black characters in "Victor Charlie" are an old bug of the game itself and stay as they are. |
| Black Ops II | The crosshair shaking on the river barge is dropped. The player puts it down to playing at about 120 frames per second. The cause is not proven. |
| Black Ops III | No stretched play and no black bars around the whole game. The stored-value DLL and the Steam Workshop mod are both dropped. |
| Modern Warfare 2 Campaign Remastered (2020) | Out of the project for now, because it runs at 32:9 by itself. Keep it out of the README and the release page. All findings, and how to pick it back up, are in [docs/MW2CR.md](docs/MW2CR.md). The original Modern Warfare 2 keeps its patcher. |
| Modern Warfare Remastered (2017) | Out of the project for now, because it runs at 32:9 by itself. Keep it out of the README and the release page. All findings, and how to pick it back up, are in [docs/MWR.md](docs/MWR.md). |
| Modern Warfare (2019) | Left out, see the [to-do list](docs/TODO.md#modern-warfare-2019). |

## Limits

- The tools are for single-player only.
- Do not strip, defeat, hide from or work around a game's protection. If a game refuses to start or closes itself only with a mod, stop and say so.
- **Never edit game code in `BlackOps.exe`.** A HUD test that did so closed itself with exit code `0x8000DEAD` when the player died. That code belongs to the game's copy protection. Loading a save, as the game does after a death, runs a check that covers the changed code. See the [Black Ops handoff](docs/BO1.md).
- Do not unpack the EXEs of the first three games. They contain a Steam ownership check.
- Do not name a mod file `dxgi.dll`. Other mods on the player's PC, such as ReShade, use that name.
- **Released builds never have hotkeys.** The player decided this on December 26, 2026, after hitting F9 by accident. The fix is simply always on. Keys for finding bugs belong only in private builds.
- State the ban risk plainly for every game whose mod could load online: Black Ops, Black Ops II, Advanced Warfare, Black Ops III and Infinite Warfare.
- Keep game files, scripts from the games and official mod tool files out of the repository.

## After a test

1. Read the game's own mod log from the [table above](#files-and-methods). Most are overwritten at each start, so copy it first if it matters.
2. Read the exit code in Steam's `logs/gameprocess_log.txt`. `0` is a normal exit, `0xC0000005` a crash. `0x8000DEAD` was the copy protection in Black Ops.
3. Look at the player's Steam screenshots, in `userdata\<account number>\760\remote\<app number>\screenshots` in the Steam folder.
4. Write the result, the build and the date on the game's page.

## EXE patch or DLL

**Recommendation: keep the EXE patch for Call of Duty 4, Modern Warfare 3 and Ghosts.** A DLL makes the same change in memory each time the game starts, and it adds new ways to fail, such as timing, antivirus flags and clashes with other mods. It helps where the EXE cannot be edited, as with World at War, Black Ops II and Advanced Warfare, or where a fix needs numbers that exist only while the game runs, as with the Black Ops HUD. The player chose the DLL for Black Ops after testing it. This was checked on December 24, 2026.

| Game | Best method | Reason |
| --- | --- | --- |
| Call of Duty 4 | EXE patch | One stored number, no game code. Steam accepted the edited EXE. |
| World at War, Black Ops II | Mod file | The code is encrypted on disk. Steam refused an edited World at War EXE, and Black Ops II has the same layout. |
| Black Ops | Mod file | The HUD edges are calculated while the game runs, and editing the code that sets them closes the game. |
| Modern Warfare 3 | EXE patch | The fix is in game code, so a DLL would have to rewrite code while the game runs. |
| Ghosts | EXE patch | One stored number, no game code. |
| Advanced Warfare | Mod file | The EXE is encrypted on disk. |
| Black Ops III | Mod file that corrects the drawing | One stored number crashed the game, and it would not have been enough for the HUD and menus. |
| Infinite Warfare | Mod file | The EXE is encrypted on disk, and the wrong HUD numbers exist only while the game runs. |

## Project layout

- `games/<ID>/` holds the profile, standalone `<ID>-Ultrawide-patcher.exe` and any game-specific tests or tools. AW and BO3 have guides for comparing screenshots with [compare_view.py](shared/compare_view.py). Check the measurement code separately with `python tests/test-compare-view.py` using NumPy and Pillow.
- [Menu.cs](shared/Menu.cs) provides the Windows Forms interface for all thirteen released tools. Keep each title, installation hint and warning specific to the game. Experimental status stays visible in the tool, README and release notes. The filename follows the same convention for all games.
- [SingleOffset.cs](shared/SingleOffset.cs) handles MW2 and Ghosts, and the retired BO2 EXE patcher. [Scanner.cs](shared/Scanner.cs) handles COD4 and WaW. [RatioFile.cs](shared/RatioFile.cs) adds and removes the `faultrep.dll` used by the Steam version of WaW and the `hid.dll` used by AW. [BO1](games/BO1/BO1-Ultrawide.cs) does the same for its `XINPUT1_3.dll` and also undoes older EXE patches. [MW3](games/MW3/MW3-Ultrawide.cs) has its own aspect and HUD edits.
- [Backup.cs](shared/Backup.cs) handles recovery. Change only the sibling campaign file. Leave multiplayer, separate Zombies executables and settings alone.
- `experiments/` holds the source of builds that `build.ps1` does not make, each with its own build script, tests and notes. **The released patchers of COD1, UO, COD2, BO2, BO3 and IW come from here.** Once a build is confirmed in game, its exact file is copied to `games/<ID>/` under the normal download name, and `release.ps1` publishes that copy. The windows of COD1, UO, COD2 and BO2 still say "test", because those files were not rebuilt. The next build of each should drop that.
- `docs/` holds one page per game or group of games and the to-do list.
- `tests/` contains shared suites and paths. `bin/<ID>/` contains local builds and previews. Keep older builds, retired prototypes, game files, backups and private paths out of Git.

An active patch selects its own preset. For an unpatched game, MW2 and BO1 read `players/config.cfg` and MW3 reads `players2/config.cfg`. The fallback for all games is 32:9.

## Backup compatibility

This applies to every tool that edits its EXE. World at War on Steam uses it only to undo an edit left by an older patcher. Black Ops, Black Ops II, Advanced Warfare, Black Ops III and Infinite Warfare do not use it. The Black Ops patcher leaves an older `.bak` file in place. The first three games back up their DLL files in the same way.

Append `.bak` to the complete EXE filename. Opening the menu checks the backup without writing anything. Use the previous `.ultrawide.bak` or `.original-<build>.bak` only when the new file is absent. Verify that older backup and copy it to the new name on the next change, including restore. Never overwrite either file or bypass a corrupt new backup.

On first apply, verify the unpatched bytes, write a unique temporary file beside the game, flush it to disk and verify its hash. Rename it to the permanent backup with a non-overwriting move. Reopen the backup with a read lock that blocks writes and deletion, verify it and build the new output from those bytes. Stage the output, check that the target is unchanged and replace it. The lock lasts through the final verification. Restoration keeps the backup. For unrecognized COD4 and WaW sizes the saved hash confirms consistency with the original input only.

## Manual recovery

If the patcher will not open, close the game and show file extensions in Explorer. Move the patched EXE aside. Copy the verified backup for the same build and take `.bak` off the name of the copy. The [backup names](README.md#switch-or-undo) are in the README. Keep the backup intact.

For a mod file, close the game and delete it from the game folder:

| Game | File to delete |
| --- | --- |
| World at War on Steam, Black Ops II | `faultrep.dll` |
| Black Ops | `XINPUT1_3.dll` |
| Advanced Warfare | `hid.dll` |
| Black Ops III | `d3d11.dll`, only if it is ours and not ReShade's. Then set Field of View back in the game. The old value is in `COD-Ultrawide-BO3-FOV.txt`. |
| Infinite Warfare | `dsound.dll` |

For the first three games, rename the `.bak` file of each edited DLL back to its original name. Their settings files also have a copy ending in `.before-ultrawide`.

## Verification

Use PowerShell 7 on Windows x64 with the .NET Framework 4.x compiler. Build one profile with `.\build.ps1 -Game MW3` or run [release.ps1](release.ps1) without switches to build the seven patchers made by `build.ps1` under `bin` and print hashes. Use the commands below to test disposable copies. Copy the exact tested EXEs to their matching game folders and rerun with `-UseRelease`. A rebuild can change the PE timestamp and module ID.

Substitute paths to your original EXEs or verified backups. Each suite runs in a separate process and works on temporary copies. Use `-UseRelease` to test the game-folder downloads. The Ghosts simulation always builds a separate test tool.

```powershell
$originals = @{
    COD4 = 'C:\path\to\iw3sp.exe'
    WaW = 'C:\path\to\CoDWaW.exe'
    MW2 = 'C:\path\to\iw4sp.exe'
    BO1 = 'C:\path\to\BlackOps.exe'
    MW3 = 'C:\path\to\iw5sp.exe'
    Ghosts = 'C:\path\to\iw6sp64_ship.exe'
    AW = 'C:\path\to\s1_sp64_ship.exe'
}
.\test-all.ps1 -Originals $originals -Preview
.\test-all.ps1 -Originals $originals -Preview -UseRelease
```

`-Preview` saves menu images in `bin/<ID>/` without launching a game. Add `-AllowMissing` for partial checks. This skips missing originals and uses simulated files for any missing COD4 or World at War menu tests.

The last full run passed 364 checks with six Steam originals and made-up files. It is older than the mod files for World at War, Black Ops and Advanced Warfare, so record the new number after the next full Windows run. `iw3sp.exe` was not available, so Call of Duty 4 was tested with made-up files only. Black Ops alone has 51 checks and Advanced Warfare 24. The builds in `experiments/` have their own tests, described in their notes. File tests cannot show whether a game starts or looks right.

The [backup suite](tests/test-backup.ps1) checks controls, presets, apply, reopen, switch, restore and reapply. It covers legacy backups, conflicting or corrupt files, missing backups, blocked paths and locked targets. A rejected operation must leave existing files intact and clear temporary files. Preserve the backup timestamp. Never create a new backup from patched bytes.

The WSGF reports for [Ghosts](https://www.wsgf.org/dr/call-duty-ghosts), [Call of Duty 4](https://www.wsgf.org/dr/call-duty-4-modern-warfare) and [World at War](https://www.wsgf.org/dr/call-duty-world-war) describe the 16:9 value used by these tools.

## Building without Windows

Avoid this unless the player agrees. The normal build is [build.ps1](build.ps1) on Windows. The released WaW patcher was made elsewhere. To reproduce it, compile with `mcs -langversion:5 -nostdlib -noconfig` and reference `mscorlib`, `System`, `System.Core`, `System.Drawing` and `System.Windows.Forms` from the `v4.5` folder of [mono/reference-assemblies](https://github.com/mono/reference-assemblies). Never compile against the installed Mono runtime libraries. The result passes tests on Linux and then fails on Windows with "Method not found". Check that every referenced method exists in those assemblies before handing the EXE over.

## Publishing

**The rules are in the [update policy](docs/UPDATE-POLICY.md):** at most one new release a night, only with what the player has confirmed in the game, and old releases are never changed. This part is about how to do it.

**The current release:** [v0.5.0](https://github.com/michael31655/COD-Ultrawide/releases/tag/v0.5.0), with 13 downloads, one per game confirmed in game. It was called v1.0.0 until December 26, 2026. The old tag `v1.0.0` pointed to commit `ed3e53f9e6114567fa1d8ba558069b26ad5a8b88`, the first Modern Warfare 2 version. It was removed so that the name is free for the real 1.0.

- **When to publish:** collect during the day in the local folder, and list it under [Only on the player's PC](#only-on-the-players-pc). Publish when the player says they are done for the night. Documentation goes up with the same push.
- **One download per game.** The player set this on December 25, 2026: "we should only have 1 mod release for each game with the working up to date version there." Name each file `<ID>-Ultrawide-patcher.exe`, without "test". Keep a copy of a replaced file on the player's PC under `bin/archive`. Games not confirmed in game get no download.
- **Tables:** the README and the release notes have the same game table, in original release order with the year in each row. **Works** shows confirmed, in testing or known to be broken. A test build without a download counts as in testing. The marks for in testing and broken are not in the legend while no game has them. Add them back if one does. **Full campaign Tested** and **Cutscenes fixed** follow the player's report. The player asked for the second one on December 26, 2026, with no game marked until they finish Black Ops II.
- **Older installers for a repair:** `bin/archive/BO3-Ultrawide-patcher-1.1.exe` (`9B5F0608...`) and `IW-Ultrawide-patcher-1.0.exe` (`A29DBBA5...`), on the player's PC. Both have hotkeys. Files from 0.5.0 on are on their own release page.
- **Checksums must match the published files.** Whenever a download changes, update its line in [docs/CHECKSUMS.md](docs/CHECKSUMS.md) and the short hash in the [table above](#files-and-methods) in the same push. `release.ps1` refuses to publish if they differ. To check it yourself, run this in the project folder. It has to print nothing:

  ```powershell
  Select-String '`(\w+)-Ultrawide-patcher.exe` \| `(\w{64})`' docs\CHECKSUMS.md | % { $m = $_.Matches[0].Groups; $f = "games\$($m[1])\$($m[1])-Ultrawide-patcher.exe"; if ((Get-FileHash $f).Hash -ne $m[2].Value) { "$f does not match" } }
  ```

  Afterwards compare the table with the values GitHub shows next to each file on the release page.
- **Keep both texts short.** The player asked for that on December 26, 2026: only what someone needs to choose, install, undo and stay safe, and the tables stay. Test history, technical detail and the plan for 1.0 belong in `docs/`.
- **Release notes:** the text in [release.ps1](release.ps1) is the exact text of the newest release page. For each release, rewrite **What's new** and go through **Known issues**. The README names the most important ones, so keep them in step. If the player edited the newest page, take their wording over.
- **Source of the released files:** first three games `48d79e1`, Black Ops II `58366d6`, Black Ops III and Infinite Warfare the commit "Remove hotkeys and update the documentation" of December 26, 2026, right after `805ca7d`, the other seven `a1c9e15`.

**How to push.** The project folder on the player's PC is not a Git checkout.

1. Clone [michael31655/COD-Ultrawide](https://github.com/michael31655/COD-Ultrawide) somewhere else, check that `main` has not moved and copy the changed files in.
2. Check the commit for private paths, account numbers, game files and compiled files. Only the released patchers and the mod files that `build.ps1` embeds belong in Git.
3. Compare each committed patcher with the tested file by SHA-256.
4. Push. Git on the player's PC is signed in to GitHub.

**How to publish.** GitHub CLI and PowerShell 7 are not installed on the player's PC, so GitHub does it:

1. Push the changes to `main`, with the new notes in `release.ps1`.
2. On a temporary branch `publish-temp`, push a workflow that checks out `main` and runs `./release.ps1 -Publish -Tag v0.5.1` in `pwsh`, with the next number. It needs `contents: write` and `GH_TOKEN`. Add `-DryRun` first to run every check without publishing.
3. Delete the branch. Compare every public download with its SHA-256, through the `releases/latest/download` links. The public API can show old text for about a minute.

`release.ps1` publishes the committed patchers without rebuilding them. It stops if the number is not new, the notes or checksums do not fit, or the last release is less than 12 hours old. `-Repair` skips only that last check.

**For a new game,** update [build.ps1](build.ps1) if it is built there, [release.ps1](release.ps1), the tests, `.gitignore`, the README, this page and the to-do list.

### Only on the player's PC

Add a line for each local change that is not on GitHub.

- **Black Ops III 1.3:** the fix for the jumping icons, installer SHA-256 `3CD40C51...`. Its source is the local `experiments/BO3-D3D11-test`: `layer.c`, `hud.h`, `BO3-D3D11-test.cs`, `README.md`, `test/standin.c`, `test/run.sh` and `test/icons.c`. Do not push them before the player has confirmed it.
- **First three games, next version:** build 6 of Call of Duty (2003), SHA-256 `1AFE9A1C...`, and United Offensive, `C1AC2BCF...`, and build 4 of Call of Duty 2, `096E48D7...`. Source and new notes are in the local `experiments/COD1-test`, `UO-test` and `COD2-test`. **Do not push them before the player has confirmed them in game.** The released source is in commit `e1c1b6d`. See [what is new in them](docs/COD1-UO-COD2.md#next-version).

**Never push:** `bin` and `archive` folders, which hold builds, logs, recordings and a save; `experiments/BO3-mod-test/build.ps1`, which contains a few lines of the game's own script; `experiments/BO1-HUD-test`, the retired test that closes the game; `experiments/WWII-DLL-test`, for a game that needs no work; and `experiments-next`, a leftover copy.
