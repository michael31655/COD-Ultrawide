# COD Ultrawide maintainer handoff

This page is for whoever continues the work, with no memory of earlier sessions. It holds the state of every game, the rules, and how to build, test and publish. "The player" is the owner of this project, who runs every in-game test.

**In progress since December 28, 2026:** the player's long [bug report](docs/TODO.md#now), one game at a time. Read `private-notes/2026-12-27-bug-report.md` again before each game. It is on the player's PC only.

**To pick up work:**

1. Read [where every game stands](#where-every-game-stands) and open that game's page. Each one starts with its current state.
2. Read the [to-do list](docs/TODO.md). It is the only task list.
3. Read [working with the player](#working-with-the-player) and the [limits](#limits) before you change or suggest anything.
4. After a test, read the [logs](#after-a-test) before you ask questions.
5. When you finish, update the game's page, the to-do list, the [polish pass](docs/POLISH-PASS.md) and the table below. Say what is confirmed in game, what is only checked outside it and what is a guess.

## Where every game stands

Last checked on December 29, 2026, about 3:50 PM Eastern, with release 0.5.2. The player looks at what is not confirmed with a [checklist](docs/TODO.md#combined-test) when they have time. They skip Black Ops III for now. Every game's page has a "Known issues" section. **Ten public installers have the FOV slider. In Modern Warfare 2, Modern Warfare 3, Black Ops, Ghosts and Advanced Warfare nobody has confirmed it yet.** See the [FOV page](docs/FOV.md).

| Game | State | Full campaign | Next |
| --- | --- | --- | --- |
| [Call of Duty (2003)](docs/COD1-UO-COD2.md) | Released, build 8 with the FOV slider. Confirmed in short tests | Not yet | Play the campaign |
| [United Offensive (2004)](docs/COD1-UO-COD2.md) | Released, build 8 with the FOV slider. Confirmed in short tests | Not yet | Play the campaign. FOV after the closing scene of the last mission, where the game sets 80 |
| [Call of Duty 2 (2005)](docs/COD1-UO-COD2.md) | Released, build 5 with the FOV slider. Confirmed in short tests | Not yet | Play the campaign |
| [Call of Duty 4 (2007)](docs/COD4.md) | Released, 1.4 with the FOV slider. Missions load, the menu smoke and FOV are confirmed. F12 in a mission is open | Not yet | F12, see [COD4-2](docs/COD4.md#known-issues) |
| [World at War (2008)](docs/WaW.md) | Released, 1.3 with the FOV slider. Confirmed with this exact file | Not yet | Play the campaign |
| [Modern Warfare 2 (2009)](docs/MW2.md) | Released, 1.2, confirmed except for the FOV slider | **Done** | FOV slider |
| [Black Ops (2010)](docs/BO1.md) | Released, 2.4 with the FOV slider, not confirmed. "Press Any Key" screen confirmed | **Done** | FOV slider. Bright white sides on a couple of movies |
| [Modern Warfare 3 (2011)](docs/MW3.md) | Released, 1.3 with the FOV slider, not confirmed. The HUD fix without its own button was tested outside the game only | **Done** | One start with 1.3, FOV slider |
| [Black Ops II (2012)](docs/BO2.md) | Released, 1.2 (build 6). Start screen confirmed with build 5. Build 6 adds the [quit fix](#notes-on-the-shared-code), which worked once | **Done**, bugs left | BO2-2 to BO2-4, see [known issues](docs/BO2.md#known-issues) |
| [Ghosts (2013)](docs/Ghosts.md) | Released, 1.5 with the FOV slider, not confirmed. Movies and water confirmed with 1.3. 1.4 adds the [quit fix](#notes-on-the-shared-code), which worked once | **Done**, bugs left | Menu picture, helmet, beach, FOV. A save at the ending is kept, see [save points](docs/TODO.md#save-points) |
| [Advanced Warfare (2014)](docs/AW.md) | Released, 1.5 with the FOV slider, not confirmed. Centered cutscenes confirmed with 1.3, which **crashed once while quitting**. 1.4 adds the [quit fix](#notes-on-the-shared-code), which worked once | **Being played** | AW-2 to AW-8 and FOV, see [what it does](docs/AW.md#what-patcher-13-does) |
| [Black Ops III (2015)](docs/BO3.md) | Released, version 1.4, made from the code of private test 4 without its recorder. The menu pointer is confirmed. **The fixes for the safehouse icons and for fire, smoke and dust have not been seen in the game** | Paused until Monday, December 28, 2026 | [Start here](docs/BO3.md#next-session-start-here). |
| [Infinite Warfare (2016)](docs/IW.md) | Released, version 1.1. The player confirmed that it starts and looks normal. The game does the 32:9 picture itself | Not yet | Player plays the campaign and says when they finish |

**Version 1.0** means that every game meets the four goals of the [polish pass](docs/POLISH-PASS.md) and the player has finished a full playthrough of it. The goals cover the world, the HUD, cutscenes and menus. Cutscenes count since December 26, 2026. It is still in progress. The current release is 0.5.2. See the [1.0 tasks](docs/TODO.md#version-10).

### Files and methods

| Game | Single-player EXE | What the patcher does | Released file, SHA-256 | Log in the game folder |
| --- | --- | --- | --- | --- |
| Call of Duty | `CoDSP.exe` | Edits `cgamex86.dll`, `uix86.dll` and settings | `6AC9EA63...` | `COD-Ultrawide-COD1.log` |
| United Offensive | `CoDUOSP.exe` | Edits `uo_cgamex86.dll`, `uo_uix86.dll` and settings | `1957B654...` | `COD-Ultrawide-UO.log` |
| Call of Duty 2 | `CoD2SP_s.exe` | Edits `gfx_d3d_x86_s.dll` and settings | `F20FFF68...` | `main\console.log` |
| Call of Duty 4 | `iw3sp.exe` | Edits the EXE and adds `ddraw.dll` | `A6142497...` | `COD-Ultrawide-COD4.log` |
| World at War | `CoDWaW.exe` | Adds `faultrep.dll` | `0D55BFE5...` | `COD-Ultrawide-WaW.log` |
| Modern Warfare 2 | `iw4sp.exe` | Edits the EXE | `36E9099B...` | None |
| Black Ops | `BlackOps.exe` | Adds `XINPUT1_3.dll` | `A1AF3B77...` | `COD-Ultrawide-BO1.log` |
| Modern Warfare 3 | `iw5sp.exe` | Edits the EXE | `BE796FCE...` | None |
| Black Ops II | `t6sp.exe` | Adds `faultrep.dll` | `55076082...` | `COD-Ultrawide-BO2.log` |
| Ghosts | `iw6sp64_ship.exe` | Edits the EXE and adds `hid.dll` | `7C1D5F87...` | `COD-Ultrawide-Ghosts.log` |
| Advanced Warfare | `s1_sp64_ship.exe` | Adds `hid.dll` | `06D99B89...` | `COD-Ultrawide-AW.log` |
| Black Ops III | `BlackOps3.exe` (shared) | Adds `d3d11.dll` | `94FD4A76...` | `COD-Ultrawide-BO3-layer.log` |
| Infinite Warfare | `iw7_ship.exe` (shared) | Adds `dsound.dll`. **Never use test build 1**, it broke the main menu | `3DD10B09...` | `COD-Ultrawide-IW.log` |

"Shared" means that the campaign, multiplayer and Zombies use the same EXE, so a mod file also loads online.

Other pages: the [polish pass](docs/POLISH-PASS.md) with the goals for 1.0, the [checksums](docs/CHECKSUMS.md) of all downloads, [cutscenes in every game](docs/CUTSCENES.md), [HUD scaling](docs/HUD-STRETCH-METHOD.md) and the [Black Ops prompts](docs/BO1-popups.md).

## Working with the player

- Hand over a finished build in the game folder. The player runs it, starts the game and reports what happened. Do not ask the player to run build or test commands.
- Never change files in a game folder while that game runs, and do not start or close it. Leave ReShade files alone.
- Stay on the requested game and task. Get the exact error message before designing a fix.
- Ask before changing how a tool is used. Games that edit their EXE keep **Apply patch**, the automatic `.bak` backup and **Restore original**. Games that add a mod file use **Install mod** and **Remove mod** and make no backup, as the player requested.
- Only the player's own report makes something "confirmed in game". Mark **Full campaign Tested** only when they say they finished without issues.
- Push, publish or change the release page only when the player asks. See [Publishing](#publishing).
- Build and test on Windows, in a session that runs directly on the player's PC. An earlier cloud session had no Windows shell and no write access to GitHub.

**Already decided. Do not raise these again unless the player does:**

| Game | Decision |
| --- | --- |
| All games | The player tests only on their own 5120 x 1440 screen. Do not ask them to try other ratios or resolutions. Those stay marked as untested in the README until a user confirms one in a GitHub issue. |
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
- **No code comments,** a rule of the player since December 29, 2026. What matters goes in this handoff or on the game's page.
- **Released builds never have hotkeys.** The player decided this on December 26, 2026, after hitting F9 by accident. The fix is simply always on. Keys for finding bugs belong only in private builds.
- **The installer window has no multiplayer or ban warning,** decided by the player on December 29, 2026. The README and the release page are the place for it, where people see it before they download.
- State the ban risk plainly there for every game whose mod could load online: Call of Duty 4, Black Ops, Black Ops II, Ghosts, Advanced Warfare, Black Ops III and Infinite Warfare.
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

- `games/<ID>/` holds the source of every released patcher, the released `<ID>-Ultrawide-patcher.exe` and any game-specific tests or tools. `build.ps1` in the project root builds all thirteen. COD1, UO, COD2, BO2, BO3 and IW also have tests and `NOTES.md` in their folder. [compare_view.py](shared/compare_view.py) compares screenshots, see the [Black Ops III page](docs/BO3.md#comparing-screenshots). Check the measurement code separately with `python tests/test-compare-view.py` using NumPy and Pillow.
- [Menu.cs](shared/Menu.cs) provides the Windows Forms interface for all thirteen released tools. The texts of a game are in `games/<ID>/Title.cs`. **The player approved this design on December 29, 2026, so change its look only when they ask.** Everything about the window and the FOV slider is on the [FOV page](docs/FOV.md). The filename follows the same convention for all games.
- [SingleOffset.cs](shared/SingleOffset.cs) handles MW2 and Ghosts, and the retired BO2 EXE patcher. [Scanner.cs](shared/Scanner.cs) handles COD4 and WaW. [RatioFile.cs](shared/RatioFile.cs) adds and removes the `faultrep.dll` used by the Steam version of WaW and the `hid.dll` used by AW. [BO1](games/BO1/BO1-Ultrawide.cs) does the same for its `XINPUT1_3.dll` and also undoes older EXE patches. [MW3](games/MW3/MW3-Ultrawide.cs) has its own aspect and HUD edits.
- [scene.rs](shared/scene.rs) is shared by Ghosts and Advanced Warfare. It finds pictures and effects of a level in the game's memory and makes those wider that were made for 16:9. Build all thirteen installers after a change in `shared`.
- `save-points/` is a private test tool, see [save points](docs/TODO.md#save-points).
- [Backup.cs](shared/Backup.cs) handles recovery. Change only the sibling campaign file. Leave multiplayer, separate Zombies executables and settings alone.
- `experiments/` holds only what is not released: dropped builds, the two remasters, test tools and the retired Black Ops II EXE patcher. When an experiment becomes a release, move its source to `games/<ID>/`.
- A build goes to a `bin` folder first. Once it is confirmed in game, its exact file is copied to `games/<ID>/` under the normal download name, and `release.ps1` publishes that copy.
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

Use PowerShell 7 on Windows x64 with the .NET Framework 4.x compiler. Build one profile with `.\build.ps1 -Game MW3` or run [release.ps1](release.ps1) without switches to build the patchers under `bin` and print hashes. Use the commands below to test disposable copies. Copy the exact tested EXEs to their matching game folders and rerun with `-UseRelease`. A rebuild can change the PE timestamp and module ID.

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

The last full run passed 364 checks with six Steam originals and made-up files. It is older than the mod files for World at War, Black Ops and Advanced Warfare, so record the new number after the next full Windows run. `iw3sp.exe` was not available then, so Call of Duty 4 was tested with made-up files only. Black Ops alone has 51 checks and Advanced Warfare 24. The six patchers with their own build script also have their own tests, described in their `NOTES.md`. File tests cannot show whether a game starts or looks right.

The [backup suite](tests/test-backup.ps1) checks controls, presets, apply, reopen, switch, restore and reapply. It covers legacy backups, conflicting or corrupt files, missing backups, blocked paths and locked targets. A rejected operation must leave existing files intact and clear temporary files. Preserve the backup timestamp. Never create a new backup from patched bytes.

The WSGF reports for [Ghosts](https://www.wsgf.org/dr/call-duty-ghosts), [Call of Duty 4](https://www.wsgf.org/dr/call-duty-4-modern-warfare) and [World at War](https://www.wsgf.org/dr/call-duty-world-war) describe the 16:9 value used by these tools.

## Building without Windows

Avoid this unless the player agrees. The normal build is [build.ps1](build.ps1) on Windows. The released WaW patcher was made elsewhere. To reproduce it, compile with `mcs -langversion:5 -nostdlib -noconfig` and reference `mscorlib`, `System`, `System.Core`, `System.Drawing` and `System.Windows.Forms` from the `v4.5` folder of [mono/reference-assemblies](https://github.com/mono/reference-assemblies). Never compile against the installed Mono runtime libraries. The result passes tests on Linux and then fails on Windows with "Method not found". Check that every referenced method exists in those assemblies before handing the EXE over.

## Publishing

**The current release:** [v0.5.2](https://github.com/michael31655/COD-Ultrawide/releases/tag/v0.5.2), with 13 downloads. The player asked for it on December 29, 2026, with every game in it. The README and the release page say for each game what was seen in the game and what was only tested outside it. World at War is the exact file the player ran. The other installers were rebuilt after their last look.

- **All 13 installers go into every release**, also those that did not change. `release.ps1` stops if one is missing.
- **Collect changes** in the local folder and list them under [Only on the player's PC](#only-on-the-players-pc). Documentation goes up together with a release.
- **One download per game.** The player set this on December 25, 2026: "we should only have 1 mod release for each game with the working up to date version there." Name each file `<ID>-Ultrawide-patcher.exe`, without "test". Keep a copy of a replaced file on the player's PC under `bin/archive`. Games not confirmed in game get no download.
- **Table:** the game table is only in the README, at the player's request. Release pages link to it and name new check marks under **What's new**. It is in original release order with the year in each row. Since December 29, 2026 it is written for honesty, at the player's request: **Tested in the game** says how far the public build was tried, **Full campaign Tested** means played from start to finish and allows for bugs that do not stop progress, and **Cutscenes** says in words how the ones seen so far look. The old **Works** and **Cutscenes fixed** ticks are gone. The table and the README's known issues describe the download, not an unreleased build.
- **Older installers for a repair:** the replaced files of 0.5.0 are in `bin/archive/release-0.5.0`. `bin/archive/BO3-Ultrawide-patcher-1.1.exe` (`9B5F0608...`) and `IW-Ultrawide-patcher-1.0.exe` (`A29DBBA5...`), on the player's PC. Both have hotkeys. The older patchers and test installers taken out of the game folders on December 26, 2026 are in `bin/archive/from-game-folders-2026-12-26`. Files from 0.5.0 on are on their own release page.
- **Checksums must match the published files.** Whenever a download changes, update its line in [docs/CHECKSUMS.md](docs/CHECKSUMS.md) and the short hash in the [table above](#files-and-methods) in the same push. `release.ps1` refuses to publish if they differ. To check it yourself, run this in the project folder. It has to print nothing:

  ```powershell
  Select-String '`(\w+)-Ultrawide-patcher.exe` \| `(\w{64})`' docs\CHECKSUMS.md | % { $m = $_.Matches[0].Groups; $f = "games\$($m[1])\$($m[1])-Ultrawide-patcher.exe"; if ((Get-FileHash $f).Hash -ne $m[2].Value) { "$f does not match" } }
  ```

  Afterwards compare the table with the values GitHub shows next to each file on the release page.
- **Keep both texts short.** The player asked for that on December 26, 2026: only what someone needs to choose, install, undo and stay safe, and the README table stays. Test history, technical detail and the plan for 1.0 belong in `docs/`.
- **Release notes:** the text in [release.ps1](release.ps1) is the exact text of the newest release page. For each release, rewrite **What's new** and go through **Known issues**. The README names the most important ones, so keep them in step. If the player edited the newest page, take their wording over.
- **Source of the released files:** the commit that the tag `v0.5.2` points to. Modern Warfare 2, Modern Warfare 3, Black Ops, Ghosts and Advanced Warfare were replaced later the same day to add the FOV slider, at the player's request. Their source is the commit "Add the FOV slider to five more games", and the tag was not moved.

**How to push.** The project folder on the player's PC is not a Git checkout.

1. Clone [michael31655/COD-Ultrawide](https://github.com/michael31655/COD-Ultrawide) somewhere else, check that `main` has not moved and copy the changed files in.
2. Check the commit for private paths, account numbers, game files and compiled files. Only the released patchers and the mod files that `build.ps1` embeds belong in Git.
3. Compare each committed patcher with the tested file by SHA-256.
4. Push. Git on the player's PC is signed in to GitHub.

**How to publish.** GitHub CLI and PowerShell 7 are not installed on the player's PC, so GitHub does it:

1. Push the changes to `main`, with the new notes in `release.ps1`.
2. **Never make a helper branch.** The repository has only `main`, at the player's request. The workflow [release.yml](.github/workflows/release.yml) does a dry run whenever `release.ps1` changes on `main`, and publishes when a tag such as `v0.5.2` is pushed. Push the tag only after the dry run has passed, and only on the newest commit of `main`. Only when the player asks for a change to a published release: `release.ps1 -Update -Tag <newest>` replaces the changed files and the text, started by a workflow that is removed afterwards. **Read the player\'s newest messages right before every push or release.**
3. Compare every public download with its SHA-256, through the `releases/latest/download` links. The public API can show old text for about a minute.

`release.ps1` publishes the committed patchers without rebuilding them. It stops if the number is not new, or the notes or checksums do not fit.

**For a new game,** update [build.ps1](build.ps1) if it is built there, [release.ps1](release.ps1), the tests, `.gitignore`, the README, this page and the to-do list.

### Only on the player's PC

Add a line for each local change that is not on GitHub.

- **`save-points`** with its test `tests/test-save-points.ps1`, a private test tool.
- **The corrected 0.5.1 notes** in `private-notes/release-notes-corrected.md`. The published 0.5.1 page still has the old text.
- **The recorders of Black Ops III:** `clips.h`, `deep.h`, `test/clips.c`, `test/clips.sh`, `test/read_clip.py`, `test/read_deep.py`, `test/replay.c`, `test/replay.py` and `test/story.py` in `games/BO3`, with every private test build. They are never published. `layer.c` names two of them, only for the private build.
- **F12 in Call of Duty 4 and World at War:** `experiments/f12-screenshot-fix`, not seen in the game. See the [to-do list](docs/TODO.md#version-10).

**Never push:** `bin` and `archive` folders, which hold builds, logs, recordings and a save; `experiments/BO3-mod-test/build.ps1`, which contains a few lines of the game's own script; `experiments/BO1-HUD-test`, the retired test that closes the game; `experiments/WWII-DLL-test`, for a game that needs no work; and `experiments-next`, a leftover copy.

## Notes on the shared code

- **Proxy DLLs:** load the Windows copy on first use, never in `DllEntry`. Loading a DLL there can hang on Windows' loader lock.
- **Mod file tag:** the installers find `COD-ULTRAWIDE-<game>` in the DLL and write the ratio right after it. The tag is 20 bytes long. Only a file with this tag may be replaced or removed.
- **`File.Replace`** can fail after Windows has already taken the old file away. The temporary file is then the only complete copy, so do not delete it. See `Publish` in `IW-Ultrawide.cs`.
- **`shared/Movies.cs`:** each edit must keep its instruction length, and all edits go in or none.
- **`shared/movies.h`, Call of Duty 4 and World at War:**
  - `MOVIE_GAP` is 11 for Call of Duty 4 and 12 for World at War, because their Bink versions differ in the movie structure.
  - Call `watch_movies` only after Steam has decrypted the game's code. `BinkOpen` must be hooked last, because it starts the rest.
  - `Buffers` lists the planes as Y, cR, cB, A. Black is 0 in Y and 128 in cR and cB. The side width in cR and cB must be a multiple of 16.
  - The game may move its buffers between frames, so `place` runs before every frame.
  - With flag `0x04000000` the first argument of `BinkOpen` is the movie's data, not a name. Do not print it.
  - Only 16:9 movies at least 640 wide get black sides. The screens inside missions are 180 wide or less.
- **`tests/movies.c`:** build with `-DMOVIE_GAP=12` for World at War. Run `t.exe "#binkw32.dll|movie|ratio x 1000|frames|output"`. The `#` is needed. See `experiments/movie-fix-tests/tb.sh`.
- **Stand-in programs (`make-standin.py`)** must never run the game's startup or Steam code. The Black Ops II one blanks the `.bind` section for that reason.
- **`Sizes.cs`** is the same file in COD1, UO and COD2. Change all three together.
- **Tag length:** the ratio follows the tag after 20 bytes in most mod files, but after 28 in Ghosts. The Call of Duty 4 file has a tag and no ratio.
- **`shared/movies.rs`:**
  - With flag `0x00800000` the first argument of `BinkOpen` is an open file handle, not a name.
  - `story_in_memory`: a movie in memory has no name, so its sound tracks identify it. Movies between missions have 22 or more, one set for each language, and the logos have 4. No menu background or screen in the world has either number. The count is at `+40` of the file header, and bit `0x100000` at `+36` marks a movie with transparency.
  - `on_close` clears the entry before it calls the library, because another thread can get the same address for its next movie. The buffer list and our own buffers must stay until the library has closed.
- **`shared/scene.rs`, records in the game's memory, the same in Ghosts and Advanced Warfare:**
  - Effect, 64 bytes: name `+0`, flags `+8`, size `+12`, three part counts `+20`, parts `+56`.
  - Part, `0x138` bytes in Ghosts and `0x140` in Advanced Warfare: flags `+0` (`0x10000000` means its own width and height), place `+60`, number of samples less one `+184`, samples `+200`.
  - Sample, 80 bytes in Ghosts and 112 in Advanced Warfare: the first half is the least value, the second the random spread. Width and height are in both halves, at `+28` or `+36`, and both must grow.
  - Picture, 104 bytes: view `+8`, sometimes the same view again `+16`, size in bytes `+40`, width `+44`, height `+46`, name `+96`.
- **`CHANGED`** holds a checksum of the numbers written. Loading a level again brings the old numbers back, so an address alone does not show that the work is done.
- **`widen_picture`** must run on the game's drawing thread, inside `Present`. The old view is released 30 frames later, because the game may still be using it. Compressed pictures are copied in blocks of 4 x 4 dots, so `side` must be a multiple of 4.
- **`watch_screen`** gives only the game's own swap chain a private function table. The original table is shared with ReShade and the Steam overlay, so never write to it. The entry before the first one belongs to the table and must be copied too.
- **Never search for the screen a second time.** Fixed on December 29, 2026, in `shared/scene.rs` (Ghosts, Advanced Warfare) and `games/BO2/mod/screen.h`. When a game quits it clears its pointer to the screen. The mod took that for a new screen, searched all of the game's data and called `QueryInterface` on graphics objects that were being deleted. Advanced Warfare ended that way at 2:48 PM with `0xC0000005` in `d3d11.dll`, on our own thread, proven with the crash dump. Now only the place where the first screen was found is read again, and an empty place means wait. `tests/scene64.c` and `tests/aw64.c` have a check, "the game quits: nothing else is touched", which fails with the old files.
- **`is_screen`** checks that the whole function table lies in `dxgi.dll` or `d3d11.dll` before it calls anything. Calling a guessed address would crash the game.
- **No C runtime in the Rust mod files:** large arrays must be `static`, as `PAGE` and `MODULES` are, not on the stack.
- **`shared/Backup.cs`:** `Backup` and `LegacyBackup` must stay properties. As static fields they could be set before `Target`, which is in another file.
- **Order in `Change`** for Call of Duty 4 and Ghosts: remove the movie file first and add it last, so that it is never there without the ratio.
- **`shared/hunk.h` is not used any more.** It never applied, and it held 64 MB instead of 10 in games that may use only 2 GB. Out of Call of Duty 4 since 1.3 and out of World at War since 1.3.
- **F12 in Call of Duty 4 and World at War** needs width x height x 3 bytes, plus 16, of the 10 MB work memory. `watch_hunk` and `watch_alloc` must be called in `DllMain`, because the game reserves that memory early.
- **Stand-in programs of `tests/*64.sh`** keep a neutral name, because overlays take the real EXE name for the game and pop up. The scripts change the expected name only in their copy of the mod file. `aw.bin` comes from `private-notes/tools/awbin.py`.
