# COD Ultrawide maintainer handoff

Start with [installation and recovery](README.md). Each link below opens a campaign handoff with the file profile, evidence, test steps and remaining work. Keep shared changes here and game-specific findings in the corresponding handoff.

| Campaign | Single-player EXE | Evidence |
| --- | --- | --- |
| [Call of Duty 4 Modern Warfare (2007)](docs/COD4.md) | `iw3sp.exe` | Confirmed working in game |
| [World at War (2008)](docs/WaW.md) | `CoDWaW.exe` | Confirmed working in game. Installs a mod file |
| [Modern Warfare 2 (2009)](docs/MW2.md) | `iw4sp.exe` | Confirmed working in game. Full campaign completed without issues |
| [Black Ops (2010)](docs/BO1.md) | `BlackOps.exe` | Confirmed working in game |
| [Modern Warfare 3 (2011)](docs/MW3.md) | `iw5sp.exe` | Confirmed in game at 5120 x 1440, including the HUD |
| [Black Ops II (2012)](docs/BO2.md) | `t6sp.exe` | Experimental |
| [Ghosts (2013)](docs/Ghosts.md) | `iw6sp64_ship.exe` | Confirmed working in game |
| [Advanced Warfare (2014)](docs/AW.md) | `s1_sp64_ship.exe` | Confirmed in game at 5120 x 1440, including the HUD. Installs a mod file |
| [Black Ops III (2015)](docs/BO3.md) | `BlackOps3.exe` (shared) | Experimental, screenshot comparison only |
| [Infinite Warfare (2016)](docs/TODO.md#infinite-warfare) | `iw7_ship.exe` | Planned, EXE checked only |

The [HUD scaling notes](docs/HUD-STRETCH-METHOD.md) explain the MW3 investigation. The [to-do list](docs/TODO.md) covers planned work on Advanced Warfare, Infinite Warfare and Black Ops III.

## Resume here (December 24, 2026)

**The World at War source and patcher are on `main`, and the v1.0.0 download was replaced with the same build on December 24, 2026.** The Steam version refuses an edited EXE with `Application load error 3:0000065432`. The tool now installs a small mod file, `faultrep.dll`, that sets the ratio as the game starts. The EXE is never edited. The player confirmed it in game on December 24, 2026. Read the [WaW handoff](docs/WaW.md) before changing anything.

**Advanced Warfare is released.** The player confirmed the picture and HUD in game at 5120 x 1440 on December 24, 2026. Its patcher adds one mod file, `hid.dll`. Read the [AW handoff](docs/AW.md) before changing anything.

**Black Ops is confirmed.** The player reported on December 24, 2026 that it works. It runs with the edited EXE, so it does not need a mod file. The patcher was not rebuilt: the committed file and the v1.0.0 download are the build the player tested. Read the [Black Ops handoff](docs/BO1.md) for what was and was not checked.

### Next steps

1. At the next World at War or Black Ops rebuild, remove "Experimental" from that tool's window title and file details, and update the title check in `tests/test-backup.ps1`. Both current EXEs still show it. For World at War, ask the player whether the mod works with ReShade installed, which has not been reported.
2. Test Black Ops II in game. Its EXE has the same layout as World at War and may refuse its edit the same way.
3. Ask the player whether Advanced Warfare's menus are readable in borderless mode and whether its movies stretch. See the [to-do list](docs/TODO.md#advanced-warfare).
4. After every game is confirmed working, stop cutscenes from stretching, with black bars at the sides if needed. See the [to-do list](docs/TODO.md#cutscenes-in-every-game).
5. When convenient, run the full suite on Windows, which needs PowerShell 7. The current EXE was built and checked on Linux. The source also compiles with `build.ps1` on Windows, but that build has not been tested.

The local project folder is not a Git checkout. To push, clone the repository separately, check that `main` has not moved and copy the changed files in. Git on the player's PC is signed in to GitHub. GitHub CLI and PowerShell 7 are not installed there. To change the release without them, push a one-time GitHub Actions workflow on a temporary branch, check the result and delete the branch.

## Working with the player

- Hand over a finished build in the game folder. The player runs it, starts the game and reports what happened. Do not ask the player to run build or test commands.
- Ask before changing how a tool is used. Games that edit their EXE keep **Apply patch**, the automatic `.bak` backup and **Restore original**. World at War on Steam and Advanced Warfare use **Install mod** and **Remove mod** and make no backup, as the player requested.
- Stay on the requested game and task. Get the exact error message before designing a fix.
- Build and test on Windows. Use a session that runs directly on the player's PC. The cloud session that did this work had no Windows shell and no write access to GitHub.
- The tools are for single-player only.
- Push or publish only when the player asks.

### Building without Windows

Avoid this unless the player agrees. The normal build is [build.ps1](build.ps1) on Windows. The current WaW test build was made elsewhere. To reproduce it, compile with `mcs -langversion:5 -nostdlib -noconfig` and reference `mscorlib`, `System`, `System.Core`, `System.Drawing` and `System.Windows.Forms` from the `v4.5` folder of [mono/reference-assemblies](https://github.com/mono/reference-assemblies). Never compile against the installed Mono runtime libraries. The result passes tests on Linux and then fails on Windows with "Method not found". Check that every referenced method exists in those assemblies before handing the EXE over.

## Project layout

- `games/<ID>/` holds the profile, standalone `<ID>-Ultrawide-patcher.exe` and any game-specific tests or tools. AW and BO3 have diagnostic guides. Both use [compare_view.py](shared/compare_view.py). Check the measurement code separately with `python tests/test-compare-view.py` using NumPy and Pillow.
- [Menu.cs](shared/Menu.cs) provides the Windows Forms interface for all eight released tools. Keep each title, installation hint and warning specific to the game. Experimental status stays visible in the tool, README and release notes. The filename follows the same convention for all games.
- [SingleOffset.cs](shared/SingleOffset.cs) handles MW2, BO1, BO2 and Ghosts. [Scanner.cs](shared/Scanner.cs) handles COD4 and WaW. [RatioFile.cs](shared/RatioFile.cs) adds and removes the `faultrep.dll` used by the Steam version of WaW and the `hid.dll` used by AW. [MW3](games/MW3/MW3-Ultrawide.cs) has its own aspect and HUD edits.
- [Backup.cs](shared/Backup.cs) handles recovery. Change only the sibling campaign file. Leave multiplayer, separate Zombies executables and settings alone.
- `tests/` contains shared suites and paths. `bin/<ID>/` contains local builds and previews. Keep older builds, retired prototypes, game files, backups and private paths out of Git.

An active patch selects its own preset. For an unpatched game, MW2 and BO1 read `players/config.cfg` and MW3 reads `players2/config.cfg`. The fallback for all games is 32:9.

## Backup compatibility

This applies to every tool that edits its EXE. World at War on Steam uses it only to undo an edit left by an older patcher. Advanced Warfare does not use it.

Append `.bak` to the complete EXE filename. Opening the menu checks the backup without writing anything. Use the previous `.ultrawide.bak` or `.original-<build>.bak` only when the new file is absent. Verify that older backup and copy it to the new name on the next change, including restore. Never overwrite either file or bypass a corrupt new backup.

On first apply, verify the unpatched bytes, write a unique temporary file beside the game, flush it to disk and verify its hash. Rename it to the permanent backup with a non-overwriting move. Reopen the backup with a read lock that blocks writes and deletion, verify it and build the new output from those bytes. Stage the output, check that the target is unchanged and replace it. The lock lasts through the final verification. Restoration keeps the backup. For unrecognized COD4 and WaW sizes the saved hash confirms consistency with the original input only.

## Manual recovery

If the patcher will not open, close the game and show file extensions in Explorer. Move the patched EXE aside. Copy the verified backup for the same build and rename the copy to the [original filename](README.md#switch-or-undo). Keep the backup intact.

For World at War on Steam, close the game and delete `faultrep.dll` from the game folder. For Advanced Warfare, delete `hid.dll`.

## Verification

Use PowerShell 7 on Windows x64 with the .NET Framework 4.x compiler. Build one profile with `.\build.ps1 -Game MW3` or run [release.ps1](release.ps1) without switches to build all eight under `bin` and print hashes. Use the commands below to test disposable copies. Copy the exact tested EXEs to their matching game folders and rerun with `-UseRelease`. A rebuild can change the PE timestamp and module ID.

Substitute paths to your original EXEs or verified backups. Each suite runs in a separate process and works on temporary copies. Use `-UseRelease` to test the game-folder downloads. The Ghosts simulation always builds a separate test tool.

```powershell
$originals = @{
    COD4 = 'C:\path\to\iw3sp.exe'
    WaW = 'C:\path\to\CoDWaW.exe'
    MW2 = 'C:\path\to\iw4sp.exe'
    BO1 = 'C:\path\to\BlackOps.exe'
    MW3 = 'C:\path\to\iw5sp.exe'
    BO2 = 'C:\path\to\t6sp.exe'
    Ghosts = 'C:\path\to\iw6sp64_ship.exe'
    AW = 'C:\path\to\s1_sp64_ship.exe'
}
.\test-all.ps1 -Originals $originals -Preview
.\test-all.ps1 -Originals $originals -Preview -UseRelease
```

`-Preview` saves menu images in `bin/<ID>/` without launching a game. Add `-AllowMissing` for partial checks. This skips missing originals and uses simulated files for any missing COD4 or World at War menu tests.

The latest release check passed 364 checks using six Steam originals and synthetic fixtures. COD4 was unavailable, so its scanner, menu and backup tests used simulated data. Repeat with a real `iw3sp.exe` when available. That count predates the new WaW method, which changes the WaW totals. It also predates Advanced Warfare, whose 24 checks pass on Windows. Record the new number after the next full Windows run. File tests cannot establish launch or visual behavior.

The [backup suite](tests/test-backup.ps1) checks controls, presets, apply, reopen, switch, restore and reapply. It covers legacy backups, conflicting or corrupt files, missing backups, blocked paths and locked targets. A rejected operation must leave existing files intact and clear temporary files. Preserve the backup timestamp. Never create a new backup from patched bytes.

The WSGF reports for [Ghosts](https://www.wsgf.org/dr/call-duty-ghosts), [Call of Duty 4](https://www.wsgf.org/dr/call-duty-4-modern-warfare) and [World at War](https://www.wsgf.org/dr/call-duty-world-war) describe the 16:9 value used by these tools.

## Publishing

The game tables in the README, [release.ps1](release.ps1) and the GitHub release notes share the same labels. Use "Confirmed in game, file-tested on Steam build N" once the player confirms a game. **Works** shows whether the patcher offered there is confirmed, in testing or known to be broken. **Full campaign** is checked only when the player reports finishing the whole campaign with the patch installed and no issues. The player edits the release notes directly, so read the live text before changing it.

Keep game tables in original release order, oldest first. Include the year in each row.

1. For a new game update [build.ps1](build.ps1), [release.ps1](release.ps1), the test runner, tests, ignore rules, README and handoffs. Attach one current standalone EXE per supported game. No game files or local archives belong in the release.
2. Use the GitHub connector for [michael31655/COD-Ultrawide](https://github.com/michael31655/COD-Ultrawide) and GitHub Actions for publishing assets. Compare the current branch with the proposed commit and verify the eight committed EXEs against the tested copies.
3. For [v1.0.0](https://github.com/michael31655/COD-Ultrawide/releases/tag/v1.0.0), preserve the original tag. The automatic archives reflect the initial MW2 source. Link the exact source commit in the release notes. Check every public download against its SHA-256 before retiring superseded assets.
4. Only for a new authorized tag, `.\release.ps1 -Publish -Tag vX.Y.Z` uses an authenticated GitHub CLI and a clean checkout synced to main. It publishes the committed game-folder builds without recompiling.
