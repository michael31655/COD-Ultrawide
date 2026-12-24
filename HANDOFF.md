# COD Ultrawide maintainer handoff

Start with [installation and recovery](README.md). Each link below opens a campaign handoff with the file profile, evidence, test steps and remaining work. Keep shared changes here and game-specific findings in the corresponding handoff.

| Campaign | Single-player EXE | Evidence |
| --- | --- | --- |
| [Call of Duty 4 Modern Warfare (2007)](docs/COD4.md) | `iw3sp.exe` | Confirmed working in game |
| [World at War (2008)](docs/WaW.md) | `CoDWaW.exe` | Confirmed working in game. Installs a mod file |
| [Modern Warfare 2 (2009)](docs/MW2.md) | `iw4sp.exe` | Confirmed working in game. Full campaign completed without issues |
| [Black Ops (2010)](docs/BO1.md) | `BlackOps.exe` | Confirmed working in game. Separate DLL build awaiting the player's test |
| [Modern Warfare 3 (2011)](docs/MW3.md) | `iw5sp.exe` | Confirmed in game at 5120 x 1440, including the HUD |
| [Black Ops II (2012)](docs/BO2.md) | `t6sp.exe` | Experimental. DLL build awaiting the player's test |
| [Ghosts (2013)](docs/Ghosts.md) | `iw6sp64_ship.exe` | Confirmed working in game |
| [Advanced Warfare (2014)](docs/AW.md) | `s1_sp64_ship.exe` | Confirmed in game at 5120 x 1440, including the HUD. Installs a mod file |
| [Black Ops III (2015)](docs/BO3.md) | `BlackOps3.exe` (shared) | DLL build awaiting the player's test |
| [Infinite Warfare (2016)](docs/TODO.md#infinite-warfare) | `iw7_ship.exe` (shared) | DLL build awaiting the player's test |

The [HUD scaling notes](docs/HUD-STRETCH-METHOD.md) explain the MW3 investigation. The [to-do list](docs/TODO.md) covers open work on Black Ops, Black Ops II, Advanced Warfare, Infinite Warfare and Black Ops III.

## Resume here (December 24, 2026)

**The notes and the source for the four DLL test builds are on `main`.** The builds are for Black Ops, Black Ops II, Infinite Warfare and Black Ops III. The player asked for the pushes on December 24, 2026, and for the README and release notes to match. None of the four has been run in the game. Their compiled installers and mod files are only on the player's PC and are not release downloads. The retired HUD test source is also only there. Ask before adding a download or marking a game confirmed.

**The World at War source and patcher are on `main`, and the v1.0.0 download was replaced with the same build on December 24, 2026.** The Steam version refuses an edited EXE with `Application load error 3:0000065432`. The tool now installs a small mod file, `faultrep.dll`, that sets the ratio as the game starts. The EXE is never edited. The player confirmed it in game on December 24, 2026. Read the [WaW handoff](docs/WaW.md) before changing anything.

**Advanced Warfare is released.** The player confirmed the picture and HUD in game at 5120 x 1440 on December 24, 2026. Its patcher adds one mod file, `hid.dll`. Read the [AW handoff](docs/AW.md) before changing anything.

**Black Ops is confirmed.** The player reported on December 24, 2026 that it works. It runs with the edited EXE, so it does not need a mod file. The patcher was not rebuilt: the committed file and the v1.0.0 download are the build the player tested. Read the [Black Ops handoff](docs/BO1.md) for what was and was not checked.

**Retired: Black Ops HUD margin test (not on GitHub).** On December 24, 2026 the player tested a separate build that adds a margin at the screen edges. The HUD looked better, but the game closed when the player died. Do not publish this build or merge it into the regular patcher.

- **Evidence:** Steam logged the test run from 05:48:17 to 05:50:59 with exit code `0x8000DEAD`. Windows recorded no application fault and there is no dump. That code belongs to the game's copy protection, so the game closed itself on purpose.
- **Likely cause:** the HUD build changes 80 bytes, most of them in program code at VA `0x4B88DA` and `0x4B8957`. The regular patch changes one data value and no code. A later read-only check found that loading a save, as the game does after a death, runs a check that covers the changed code. The regular patch passes it. This was worked out from the file, not seen in the game.
- **Regular patch:** it ran from 05:27:00 to 05:32:14 the same morning and exited with code 0. Whether the player died in that run is unknown.
- **Also different in the crash run:** the game was switched to windowed mode about 80 seconds before it closed. That does not explain the exit code.
- **Do not** adjust the code edit to get around the protection, and do not disable the check. Any other edit to the EXE's code carries the same risk.
- **State of the player's folder, checked December 24, 2026 at 12:29 PM:** the HUD build is still applied to `BlackOps.exe` (`CEDF0E7E...`), with a verified original in `BlackOps.exe.bak`. The new installer below is there but has not been run.

**Ready for the player's test: Black Ops DLL build (source only, no download).** The player asked for it on December 24, 2026. Source, design and tests are in [experiments/BO1-DLL-test](experiments/BO1-DLL-test/README.md). The installer adds `XINPUT1_3.dll`, which sets the ratio and the HUD margin as stored numbers while the game runs. No game code is changed and `BlackOps.exe` stays original. If the EXE carries the regular or HUD test patch, the installer puts the original back first.

- **Checked:** 39 checks in a stand-in 32-bit program with the game's memory layout, 45 installer checks on copies, and separate reviews of the DLL and the installer. The problems they found were fixed.
- **Not checked:** the real game, a connected controller, the Steam overlay and ReShade.
- **Installer:** `BO1-DLL-test-installer.exe`, SHA-256 `50D5F0D2...`. The embedded DLL before the ratio is written is `31E16A32...`.
- **If the game still closes itself with `0x8000DEAD`, stop there.** Do not try to get around the protection.
- **Off-center prompts:** not fixed by this build. The [list](experiments/BO1-DLL-test/popups.md) has five in Hue City that are far to the left. Nothing in Cuba is offset to the right, so ask for a screenshot or the wording.

Test plan:

1. With the game closed, open `BO1-DLL-test-installer.exe`, keep 32:9 and click **Install mod**.
2. Start the game from Steam. If it offers safe mode after the crash, choose No. Use 5120 x 1440 full screen with aspect ratio on Auto.
3. Load the same Cuba checkpoint. Check the compass and ammo, die at least three times, then play about ten minutes. Check the "Hold SPACE to skip" text in a cutscene. Switch to windowed and back once.
4. If the game closes itself, click **Remove mod**, apply the regular patch with `BO1-Ultrawide-patcher.exe` and repeat the deaths. If that closes too, restore the original and repeat once more.
5. After each run, read `COD-Ultrawide-BO1.log` in the game folder and the exit code in Steam's `logs/gameprocess_log.txt`.

If it passes, the next step is to turn it into the regular Black Ops patcher and test a real controller. Ask the player before publishing.

**Ready for the player's test: Black Ops II DLL build (source only, no download).** The player asked for it on December 24, 2026. Source, design, log guide and tests are in [experiments/BO2-DLL-test](experiments/BO2-DLL-test/README.md). The installer adds `faultrep.dll`, the method confirmed for World at War. It changes only the stored 16:9 value after Steam's startup is done. `t6sp.exe` stays original.

- **Checked:** the DLL in a stand-in 32-bit program with the game's memory layout, 49 installer checks on copies, and separate reviews of the DLL and the installer. The problems they found were fixed.
- **Not checked:** the real game. The HUD, menus and movies may still be wrong, because the HUD is drawn by Lua scripts.
- **Installer:** `BO2-DLL-test-installer.exe`, SHA-256 `AD72376F...`, copied to the game folder but not run.
- **After the test:** read `COD-Ultrawide-BO2.log` in the game folder and the exit code in Steam's `logs/gameprocess_log.txt`. If the game refuses to start or closes itself, stop there and do not work around the protection.

**Ready for the player's test: Infinite Warfare DLL build (source only, no download).** The player asked for another game's test build on December 24, 2026. Source, design, log guide and tests are in [experiments/IW-DLL-test](experiments/IW-DLL-test/README.md). The installer adds `dsound.dll`, which uses the Advanced Warfare method. `iw7_ship.exe` stays original.

- **Checked:** the DLL in eight cases of a stand-in 64-bit program with the game's memory layout, and 36 installer checks on copies.
- **Not checked:** the real game, with or without the mod. Whether a single 16:9 value exists after unpacking is an inference.
- **Online risk:** campaign, multiplayer and Zombies share one EXE, and Activision's policy for this game bans changing game data in memory. Remove the mod before going online.
- **Installer:** `IW-DLL-test-installer.exe`, SHA-256 `5091D2F8...`, copied to the game folder but not run.
- **Test plan:** start the campaign once without the mod at 5120 x 1440 and take screenshots of the HUD, the mission map and a cutscene. Then install the mod and compare.
- **After the test:** read `COD-Ultrawide-IW.log` in the game folder and the exit code in Steam's `logs/gameprocess_log.txt`. If the game refuses to start or closes itself only with the mod, stop there and do not work around the protection.

**Ready for the player's test: Black Ops III DLL build (source only, no download).** The player asked for it on December 24, 2026. Design, ban risk, test plan and log guide are in [experiments/BO3-DLL-test](experiments/BO3-DLL-test/README.md). The installer adds `hid.dll`, which uses the Advanced Warfare method. `BlackOps3.exe` stays original.

- **Checked:** the DLL in nine cases of a stand-in 64-bit program with the game's memory layout, and 39 installer checks on copies.
- **Not checked:** the real game, with or without the mod. Whether the 16:9 value exists after unpacking, and what it controls, is an inference.
- **Online risk:** campaign, multiplayer and Zombies share one EXE. The player's PC already had an outbound firewall block for it. Remove the mod before going online.
- **Installer:** `BO3-DLL-test-installer.exe`, SHA-256 `2FF5AA21...`, copied to the game folder but not run.
- **Test order:** without the mod, then the **Check only** entry over about five starts, then 32:9.
- **After the test:** read `COD-Ultrawide-BO3.log` in the game folder and the exit code in Steam's `logs/gameprocess_log.txt`. If the game refuses to start or closes itself only with the mod, stop there and do not work around the protection.

### Next steps

1. Have the player test the Black Ops DLL build with the plan above.
2. Have the player test the Black Ops II DLL build. Its EXE has the same layout as World at War, so the older EXE patcher is likely to be refused.
3. Have the player test the Infinite Warfare DLL build with the plan above.
4. Have the player test the Black Ops III DLL build with the plan above.
5. Have the player play about 30 minutes each of Call of Duty 4, Black Ops, Modern Warfare 3 and Ghosts, with a few deaths and a level change.
6. At the next World at War or Black Ops rebuild, remove "Experimental" from that tool's window title and file details, and update the title check in `tests/test-backup.ps1`. Both current EXEs still show it. For World at War, ask the player whether the mod works with ReShade installed, which has not been reported.
7. Ask the player whether Advanced Warfare's menus are readable in borderless mode and whether its movies stretch. See the [to-do list](docs/TODO.md#advanced-warfare).
8. After every game is confirmed working, stop cutscenes from stretching, with black bars at the sides if needed. See the [to-do list](docs/TODO.md#cutscenes-in-every-game).
9. When convenient, run the full suite on Windows, which needs PowerShell 7. The released World at War EXE was built and checked on Linux. The source also compiles with `build.ps1` on Windows, but that build has not been tested.

The local project folder is not a Git checkout. To push, clone the repository separately, check that `main` has not moved and copy the changed files in. Git on the player's PC is signed in to GitHub. GitHub CLI and PowerShell 7 are not installed there. To change the release without them, push a one-time GitHub Actions workflow on a temporary branch, check the result and delete the branch.

## EXE patch or DLL

The player asked on December 24, 2026 which method is most stable for the released EXE patches. MW2 was left out because it is already fully played. The check was read only.

**Recommendation: keep the EXE patch for all four.** A DLL makes the same change in memory each time the game starts, and it adds new ways to fail, such as timing, antivirus flags and clashes with other mods. It only helps where the EXE cannot be edited, as with World at War and Advanced Warfare. The player has not replied to this yet.

| Game | Best method | Reason |
| --- | --- | --- |
| Call of Duty 4 | EXE patch | One stored number, no game code. Steam accepted the edited EXE. |
| Black Ops | EXE patch for the ratio | A DLL would write the same number. A DLL is only worth it for the HUD margin. |
| Modern Warfare 3 | EXE patch | The fix is in game code, so a DLL would have to rewrite code while the game runs. |
| Ghosts | EXE patch | One stored number, no game code. |

**Still open:** the logged runs with the current patches are short, about 2 minutes for Call of Duty 4, 5 for Black Ops, 36 seconds for Modern Warfare 3 and 7 for Ghosts. All closed normally. No deaths are on record.

## Working with the player

- Hand over a finished build in the game folder. The player runs it, starts the game and reports what happened. Do not ask the player to run build or test commands.
- Ask before changing how a tool is used. Games that edit their EXE keep **Apply patch**, the automatic `.bak` backup and **Restore original**. World at War on Steam and Advanced Warfare use **Install mod** and **Remove mod** and make no backup, as the player requested.
- Stay on the requested game and task. Get the exact error message before designing a fix.
- Build and test on Windows. Use a session that runs directly on the player's PC. An earlier cloud session had no Windows shell and no write access to GitHub.
- The tools are for single-player only.
- Push or publish only when the player asks.

### Building without Windows

Avoid this unless the player agrees. The normal build is [build.ps1](build.ps1) on Windows. The released WaW patcher was made elsewhere. To reproduce it, compile with `mcs -langversion:5 -nostdlib -noconfig` and reference `mscorlib`, `System`, `System.Core`, `System.Drawing` and `System.Windows.Forms` from the `v4.5` folder of [mono/reference-assemblies](https://github.com/mono/reference-assemblies). Never compile against the installed Mono runtime libraries. The result passes tests on Linux and then fails on Windows with "Method not found". Check that every referenced method exists in those assemblies before handing the EXE over.

## Project layout

- `games/<ID>/` holds the profile, standalone `<ID>-Ultrawide-patcher.exe` and any game-specific tests or tools. AW and BO3 have diagnostic guides. Both use [compare_view.py](shared/compare_view.py). Check the measurement code separately with `python tests/test-compare-view.py` using NumPy and Pillow.
- [Menu.cs](shared/Menu.cs) provides the Windows Forms interface for all eight released tools. Keep each title, installation hint and warning specific to the game. Experimental status stays visible in the tool, README and release notes. The filename follows the same convention for all games.
- [SingleOffset.cs](shared/SingleOffset.cs) handles MW2, BO1, BO2 and Ghosts. [Scanner.cs](shared/Scanner.cs) handles COD4 and WaW. [RatioFile.cs](shared/RatioFile.cs) adds and removes the `faultrep.dll` used by the Steam version of WaW and the `hid.dll` used by AW. [MW3](games/MW3/MW3-Ultrawide.cs) has its own aspect and HUD edits.
- [Backup.cs](shared/Backup.cs) handles recovery. Change only the sibling campaign file. Leave multiplayer, separate Zombies executables and settings alone.
- `experiments/` holds source for test builds, with their own build scripts, tests and notes. They are not part of `build.ps1` or `release.ps1`. Compiled files stay out of Git. The Black Ops installer test also needs the retired HUD test patcher, which is only on the player's PC.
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

The game tables in the README, [release.ps1](release.ps1) and the GitHub release notes share the same labels. Use "Confirmed in game, file-tested on Steam build N" once the player confirms a game. **Works** shows whether the game is confirmed, in testing or known to be broken. A test build without a download counts as in testing. **Full campaign Tested** is checked only when the player reports finishing the whole campaign with the patch installed and no issues. The player edits the release notes directly, so read the live text before changing it.

Keep game tables in original release order, oldest first. Include the year in each row.

1. For a new game update [build.ps1](build.ps1), [release.ps1](release.ps1), the test runner, tests, ignore rules, README and handoffs. Attach one current standalone EXE per supported game. No game files or local archives belong in the release.
2. Use the GitHub connector for [michael31655/COD-Ultrawide](https://github.com/michael31655/COD-Ultrawide) and GitHub Actions for publishing assets. Compare the current branch with the proposed commit and verify the eight committed EXEs against the tested copies.
3. For [v1.0.0](https://github.com/michael31655/COD-Ultrawide/releases/tag/v1.0.0), preserve the original tag. The automatic archives reflect the initial MW2 source. Link the exact source commit in the release notes. Check every public download against its SHA-256 before retiring superseded assets.
4. Only for a new authorized tag, `.\release.ps1 -Publish -Tag vX.Y.Z` uses an authenticated GitHub CLI and a clean checkout synced to main. It publishes the committed game-folder builds without recompiling.
