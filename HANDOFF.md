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
| [Call of Duty (2003)](docs/COD1-UO-COD2.md) | Released, build 8. Confirmed in short tests | Not yet | Build 8 confirmed: intro movies, main menu, loading screens |
| [United Offensive (2004)](docs/COD1-UO-COD2.md) | Released, build 8. Confirmed in short tests | Not yet | Build 8 confirmed: intro movies, main menu, loading screens |
| [Call of Duty 2 (2005)](docs/COD1-UO-COD2.md) | Released, build 5. Confirmed in short tests | Not yet | Build 5 confirmed: intro movies |
| [Call of Duty 4 (2007)](docs/COD4.md) | Released, confirmed | Not yet | Movie fix confirmed on December 26, 2026: intros and the cutscenes the player saw. See [movie builds](docs/CUTSCENES.md#movie-builds-of-december-26-2026-afternoon) |
| [World at War (2008)](docs/WaW.md) | Released, confirmed | Not yet | Movie fix confirmed on December 26, 2026: intros and the cutscenes the player saw. See [movie builds](docs/CUTSCENES.md#movie-builds-of-december-26-2026-afternoon) |
| [Modern Warfare 2 (2009)](docs/MW2.md) | Released, confirmed | **Done** | Movie fix confirmed on December 26, 2026: intros and the cutscenes the player saw. See [movie builds](docs/CUTSCENES.md#movie-builds-of-december-26-2026-afternoon) |
| [Black Ops (2010)](docs/BO1.md) | Released, confirmed | **Done** | Player looks at the fixed "Press Any Key" screen, see [movie builds](docs/CUTSCENES.md#movie-builds-of-december-26-2026-afternoon) |
| [Modern Warfare 3 (2011)](docs/MW3.md) | Released, confirmed | **Done** | Movie fix confirmed on December 26, 2026: intros and the cutscenes the player saw. See [movie builds](docs/CUTSCENES.md#movie-builds-of-december-26-2026-afternoon) |
| [Black Ops II (2012)](docs/BO2.md) | Released, build 4. Confirmed, with the cutscenes between missions | **Being played** | Player finishes the campaign |
| [Ghosts (2013)](docs/Ghosts.md) | Released, confirmed | Not yet | Full playthrough |
| [Advanced Warfare (2014)](docs/AW.md) | Released, confirmed | Not yet | Ask about borderless menus |
| [Black Ops III (2015)](docs/BO3.md) | Released, version 1.4, made from the code of private test 4 without its recorder. The menu pointer is confirmed. **The fixes for the safehouse icons and for fire, smoke and dust have not been seen in the game** | Paused until Monday, December 28, 2026 | [Start here](docs/BO3.md#next-session-start-here). |
| [Infinite Warfare (2016)](docs/IW.md) | Released, version 1.1. The player confirmed that it starts and looks normal. The game does the 32:9 picture itself | Not yet | Player plays the campaign and says when they finish |

**Version 1.0** means that every game meets the four goals of the [polish pass](docs/POLISH-PASS.md) and the player has finished a full playthrough of it. The goals cover the world, the HUD, cutscenes and menus. Cutscenes count since December 26, 2026. It is still in progress. The current release is 0.5.1. See the [1.0 tasks](docs/TODO.md#version-10).

### Files and methods

| Game | Single-player EXE | What the patcher does | Released file, SHA-256 | Log in the game folder |
| --- | --- | --- | --- | --- |
| Call of Duty | `CoDSP.exe` | Edits `cgamex86.dll`, `uix86.dll` and settings | `24C1F93B...` | `COD-Ultrawide-COD1.log` |
| United Offensive | `CoDUOSP.exe` | Edits `uo_cgamex86.dll`, `uo_uix86.dll` and settings | `716735AA...` | `COD-Ultrawide-UO.log` |
| Call of Duty 2 | `CoD2SP_s.exe` | Edits `gfx_d3d_x86_s.dll` and settings | `6972EAB5...` | `main\console.log` |
| Call of Duty 4 | `iw3sp.exe` | Edits the EXE and adds `ddraw.dll` | `086B3198...` | `COD-Ultrawide-COD4.log` |
| World at War | `CoDWaW.exe` | Adds `faultrep.dll` | `97056460...` | `COD-Ultrawide-WaW.log` |
| Modern Warfare 2 | `iw4sp.exe` | Edits the EXE | `72E8BEA4...` | None |
| Black Ops | `BlackOps.exe` | Adds `XINPUT1_3.dll` | `0997C1F1...` | `COD-Ultrawide-BO1.log` |
| Modern Warfare 3 | `iw5sp.exe` | Edits the EXE | `F0100541...` | None |
| Black Ops II | `t6sp.exe` | Adds `faultrep.dll` | `46498A64...` | `COD-Ultrawide-BO2.log` |
| Ghosts | `iw6sp64_ship.exe` | Edits the EXE | `4EC10A76...` | None |
| Advanced Warfare | `s1_sp64_ship.exe` | Adds `hid.dll` | `7E5E3B38...` | `COD-Ultrawide-AW.log` |
| Black Ops III | `BlackOps3.exe` (shared) | Adds `d3d11.dll` | `48EB7B95...` | `COD-Ultrawide-BO3-layer.log` |
| Infinite Warfare | `iw7_ship.exe` (shared) | Adds `dsound.dll`. **Never use test build 1**, it broke the main menu | `6CD844C8...` | `COD-Ultrawide-IW.log` |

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
- **Released builds never have hotkeys.** The player decided this on December 26, 2026, after hitting F9 by accident. The fix is simply always on. Keys for finding bugs belong only in private builds.
- **No code comments,** a rule of the player since December 29, 2026. What matters goes in this handoff or on the game's page.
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

- `games/<ID>/` holds the source of every released patcher, the released `<ID>-Ultrawide-patcher.exe` and any game-specific tests or tools. `build.ps1` in the project root builds seven of them. **COD1, UO, COD2, BO2, BO3 and IW have their own build script, tests and `NOTES.md` in their folder.** [compare_view.py](shared/compare_view.py) compares screenshots, see the [Black Ops III page](docs/BO3.md#comparing-screenshots). Check the measurement code separately with `python tests/test-compare-view.py` using NumPy and Pillow.
- [Menu.cs](shared/Menu.cs) provides the Windows Forms interface for all thirteen released tools. Keep each title, installation hint and warning specific to the game. Experimental status stays visible in the tool, README and release notes. The filename follows the same convention for all games.
- [SingleOffset.cs](shared/SingleOffset.cs) handles MW2 and Ghosts, and the retired BO2 EXE patcher. [Scanner.cs](shared/Scanner.cs) handles COD4 and WaW. [RatioFile.cs](shared/RatioFile.cs) adds and removes the `faultrep.dll` used by the Steam version of WaW and the `hid.dll` used by AW. [BO1](games/BO1/BO1-Ultrawide.cs) does the same for its `XINPUT1_3.dll` and also undoes older EXE patches. [MW3](games/MW3/MW3-Ultrawide.cs) has its own aspect and HUD edits.
- [Backup.cs](shared/Backup.cs) handles recovery. Change only the sibling campaign file. Leave multiplayer, separate Zombies executables and settings alone.
- `experiments/` holds only what is not released: dropped builds, the two remasters, test tools and the retired Black Ops II EXE patcher. When an experiment becomes a release, move its source to `games/<ID>/`.
- A build goes to a `bin` folder first. Once it is confirmed in game, its exact file is copied to `games/<ID>/` under the normal download name, and `release.ps1` publishes that copy. The window of BO2 still says "test", because that file was not rebuilt. Its next build should drop that.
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

The last full run passed 364 checks with six Steam originals and made-up files. It is older than the mod files for World at War, Black Ops and Advanced Warfare, so record the new number after the next full Windows run. `iw3sp.exe` was not available then, so Call of Duty 4 was tested with made-up files only. Black Ops alone has 51 checks and Advanced Warfare 24. The six patchers with their own build script also have their own tests, described in their `NOTES.md`. File tests cannot show whether a game starts or looks right.

The [backup suite](tests/test-backup.ps1) checks controls, presets, apply, reopen, switch, restore and reapply. It covers legacy backups, conflicting or corrupt files, missing backups, blocked paths and locked targets. A rejected operation must leave existing files intact and clear temporary files. Preserve the backup timestamp. Never create a new backup from patched bytes.

The WSGF reports for [Ghosts](https://www.wsgf.org/dr/call-duty-ghosts), [Call of Duty 4](https://www.wsgf.org/dr/call-duty-4-modern-warfare) and [World at War](https://www.wsgf.org/dr/call-duty-world-war) describe the 16:9 value used by these tools.

## Building without Windows

Avoid this unless the player agrees. The normal build is [build.ps1](build.ps1) on Windows. The released WaW patcher was made elsewhere. To reproduce it, compile with `mcs -langversion:5 -nostdlib -noconfig` and reference `mscorlib`, `System`, `System.Core`, `System.Drawing` and `System.Windows.Forms` from the `v4.5` folder of [mono/reference-assemblies](https://github.com/mono/reference-assemblies). Never compile against the installed Mono runtime libraries. The result passes tests on Linux and then fails on Windows with "Method not found". Check that every referenced method exists in those assemblies before handing the EXE over.

## Publishing

**The current release:** [v0.5.1](https://github.com/michael31655/COD-Ultrawide/releases/tag/v0.5.1), with 13 downloads. The player confirmed the new movie fixes of Modern Warfare 2, Modern Warfare 3, Call of Duty 4 and World at War after the release. The "Press Any Key" fix of Black Ops has **not been seen in the game yet**. The player asked for them in this release. The same goes for the icon and sprite fixes of Black Ops III. The previous versions of these six are in [v0.5.0](https://github.com/michael31655/COD-Ultrawide/releases/tag/v0.5.0).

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
- **Source of the released files:** first three games, Modern Warfare 2, Modern Warfare 3, Call of Duty 4, World at War, Black Ops and Black Ops III the commit "Version 0.5.1", Black Ops II `58366d6`, Infinite Warfare the commit "Remove hotkeys and update the documentation" of December 26, 2026, right after `805ca7d`, Ghosts and Advanced Warfare `a1c9e15`.

**How to push.** The project folder on the player's PC is not a Git checkout.

1. Clone [michael31655/COD-Ultrawide](https://github.com/michael31655/COD-Ultrawide) somewhere else, check that `main` has not moved and copy the changed files in.
2. Check the commit for private paths, account numbers, game files and compiled files. Only the released patchers and the mod files that `build.ps1` embeds belong in Git.
3. Compare each committed patcher with the tested file by SHA-256.
4. Push. Git on the player's PC is signed in to GitHub.

**How to publish.** GitHub CLI and PowerShell 7 are not installed on the player's PC, so GitHub does it:

1. Push the changes to `main`, with the new notes in `release.ps1`.
2. **Never make a helper branch.** The repository has only `main`, at the player's request. Releases up to 0.5.1 used a temporary one. For the next release, put a workflow on `main` that is started by hand or by a pushed tag and runs `./release.ps1 -Publish -Tag v0.5.2` in `pwsh`, first with `-DryRun`. It needs `contents: write` and `GH_TOKEN`. This way has not been tried yet.
3. Compare every public download with its SHA-256, through the `releases/latest/download` links. The public API can show old text for about a minute.

`release.ps1` publishes the committed patchers without rebuilding them. It stops if the number is not new, or the notes or checksums do not fit.

**For a new game,** update [build.ps1](build.ps1) if it is built there, [release.ps1](release.ps1), the tests, `.gitignore`, the README, this page and the to-do list.

### Only on the player's PC

Add a line for each local change that is not on GitHub.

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
- **`CHANGED`** holds a checksum of the numbers written. Loading a level again brings the old numbers back, so an address alone does not show that the work is done.
- **No C runtime in the Rust mod files:** large arrays must be `static`, as `PAGE` and `MODULES` are, not on the stack.
- **`shared/Backup.cs`:** `Backup` and `LegacyBackup` must stay properties. As static fields they could be set before `Target`, which is in another file.
- **Order in `Change`** for Call of Duty 4 and Ghosts: remove the movie file first and add it last, so that it is never there without the ratio.
