# COD Ultrawide maintainer handoff

Start with [installation and recovery](README.md). Each link below opens a campaign handoff with the file profile, evidence, test steps and remaining work. Keep shared changes here and game-specific findings in the corresponding handoff.

| Campaign | Single-player EXE | Evidence |
| --- | --- | --- |
| [Call of Duty (2003)](docs/TODO.md#first-three-games) | `CoDSP.exe` | Test build 5 confirmed in short in-game tests at 5120 x 1440. Released, full campaign not played |
| [Call of Duty: United Offensive (2004)](docs/TODO.md#first-three-games) | `CoDUOSP.exe` | Test build 5 confirmed in short in-game tests at 5120 x 1440. Released, full campaign not played |
| [Call of Duty 2 (2005)](docs/TODO.md#first-three-games) | `CoD2SP_s.exe` | Test build 3 confirmed in short in-game tests at 5120 x 1440. Released, full campaign not played |
| [Call of Duty 4 Modern Warfare (2007)](docs/COD4.md) | `iw3sp.exe` | Confirmed working in game |
| [World at War (2008)](docs/WaW.md) | `CoDWaW.exe` | Confirmed working in game. Installs a mod file |
| [Modern Warfare 2 (2009)](docs/MW2.md) | `iw4sp.exe` | Confirmed working in game. Full campaign completed without issues |
| [Black Ops (2010)](docs/BO1.md) | `BlackOps.exe` | Confirmed working in game. Installs a mod file. Full campaign completed by the player |
| [Modern Warfare 3 (2011)](docs/MW3.md) | `iw5sp.exe` | Confirmed in game at 5120 x 1440, including the HUD. Full campaign completed without issues |
| [Black Ops II (2012)](docs/BO2.md) | `t6sp.exe` | Confirmed in game at 5120 x 1440, including the HUD and cutscenes between missions. Installs a mod file. Released, campaign being played |
| [Ghosts (2013)](docs/Ghosts.md) | `iw6sp64_ship.exe` | Confirmed working in game |
| [Advanced Warfare (2014)](docs/AW.md) | `s1_sp64_ship.exe` | Confirmed in game at 5120 x 1440, including the HUD. Installs a mod file |
| [Black Ops III (2015)](docs/BO3.md) | `BlackOps3.exe` (shared) | First DLL build crashed and was dropped. Our own picture-correcting mod is in a trial stage, no download |
| [Infinite Warfare (2016)](docs/TODO.md#infinite-warfare) | `iw7_ship.exe` (shared) | DLL build awaiting the player's test |
| [Modern Warfare Remastered (2017)](docs/TODO.md#modern-warfare-remastered) | `h1_sp64_ship.exe` | DLL build awaiting the player's test |
| [Modern Warfare 2 Campaign Remastered (2020)](docs/TODO.md#modern-warfare-2-campaign-remastered) | `MW2CR.exe` | DLL build awaiting the player's test |

The [HUD scaling notes](docs/HUD-STRETCH-METHOD.md) explain the MW3 investigation. The [to-do list](docs/TODO.md) covers the 1.0 target and the open work on each game.

## Resume here (December 25, 2026)

**Where things stand late that evening:** the player is playing the Black Ops II campaign and will say when they finish it.

| Game | State | Next |
| --- | --- | --- |
| Black Ops III | Being worked on. Two earlier routes are dropped. The current one is our own picture-correcting mod. The 3D picture works at 32:9 in the main menu, safehouse and first mission. Picture test 4 ran, and the crosshair is right too. Still open: the seam at the edges of the HUD, the sides of menus and cutscenes, and the pause menu | Pick up from [docs/BO3-RESUME.md](docs/BO3-RESUME.md). The player wants this game working before going on with Black Ops II |
| Black Ops II | Being played now. Test build 4 is released. Saves, a death, the HUD, the menus and the cutscenes between missions are confirmed | Player finishes the campaign. Watch for the mission title and for cutscenes during a mission |
| Black Ops | Finished, full campaign completed | None |
| Call of Duty (2003), United Offensive | Build 5 works, released | Player tries build 6 |
| Call of Duty 2 | Build 3 works, released | Player tries build 4 |

The release page has 11 downloads, one per confirmed game. The player asked for this day's work to be pushed that evening. Later they asked for the new Black Ops II build in the release and for updated handoffs, and this version is part of that push. What is still only on the player's PC is under [Waiting to go up](#next-steps).

**Version 1.0 target:** each game runs at the right aspect ratio, its HUD works correctly and the player has finished a full playthrough. They set the first two on December 24, 2026 and added the playthrough on December 25: "finish all our games and confirm our 1.0 target of all games working and having a full playthrough". Version 1.0 is still in progress, one game at a time, even though a v1.0.0 release page already exists. The first three games, Call of Duty (2003), United Offensive and Call of Duty 2, are part of 1.0. The player decided that on December 25, 2026. **Cutscene fixes are not part of 1.0.** They are saved for a future release. See [what is left for 1.0](docs/TODO.md#version-10).

**Modern Warfare 3 is finished.** On December 24, 2026 the player reported completing the campaign from start to finish without issues, with the current 32:9 patch and HUD fix installed. See the [MW3 handoff](docs/MW3.md#full-campaign-completed-december-24-2026).

**Black Ops is finished.** On December 25, 2026 the player reported completing the whole campaign with the released mod at 32:9 and no mod problems. The HUD and the pop-up text that sat off-center before are right for them. Characters turned black in the "Victor Charlie" tunnels, which matches an old bug in the game itself. See the [Black Ops handoff](docs/BO1.md).

**Black Ops II is being played now.** Earlier on December 25, 2026 the player wanted Black Ops III confirmed first. That evening they started the Black Ops II campaign instead and asked for its problems to be fixed first. Black Ops III is still open, see [docs/BO3-RESUME.md](docs/BO3-RESUME.md).

**Three older games were added on December 25, 2026:** Call of Duty (2003), United Offensive (2004) and Call of Duty 2 (2005). The player asked for research into whether an EXE patch or a DLL suits each one, and then for test builds. The first tests found problems. Newer builds followed, and all three games now work in short tests. See the note below. [Modern Warfare Remastered](docs/TODO.md#modern-warfare-remastered) was added the same day, because it does not appear to support 32:9, and now has a DLL test build. [Modern Warfare 2 Campaign Remastered](docs/TODO.md#modern-warfare-2-campaign-remastered) was added on the player's request after they checked it in the game. It has no 32:9 option, 5120 x 1440 cannot be selected and it shows black bars.

**The notes and the source for eight test builds are on `main`.** Five add a DLL: Black Ops II, Infinite Warfare, Black Ops III, Modern Warfare Remastered and Modern Warfare 2 Campaign Remastered. Three edit the game's own DLL files: Call of Duty (2003), United Offensive and Call of Duty 2. Of the five DLL builds, Black Ops II works in game and Black Ops III crashed and was dropped. The other three have not been run. The player tried the other three games on December 25, 2026. Call of Duty (2003) and United Offensive work with test build 5, and Call of Duty 2 works with test build 3. These three installers and the Black Ops II one are release downloads since December 25, 2026, at the player's request: "we can throw installers in the release for every confirmed in game fix too." The other DLL builds are only on the player's PC and are not downloads. Ask before adding a download or marking a game confirmed.

**Confirmed in short tests: Call of Duty (2003) and United Offensive, test build 5 (released).** On December 25, 2026 the player ran both at 5120 x 1440. With build 3 they said the HUD, text and crosshair look great in Call of Duty (2003) and that United Offensive looks correct. With build 5 they confirmed that saving by hand works in both. Each game's log names test build 5, 5120 x 1440 and the 256 MB memory pool, and both runs closed normally. The runs were short, so longer sessions and both full campaigns are still to come.

**Saving at high resolutions:** after a save by hand the game takes a picture of the screen, which did not fit in its 128 MB memory pool at 5120 x 1440. That stopped United Offensive with build 3. The mod now sets the pool to 256 MB with `com_hunkmegs`. **Do not use build 4:** a wrong call in the mod crashed both games after every save by hand. Build 5 corrects it.

**Confirmed in short tests: Call of Duty 2, test build 3 (released).** On December 25, 2026 the player said that build 2 works, and then that build 3 centers the subtitles and no longer crashes when they change graphics options. That change crashed the unmodified game. With build 2 the game log shows 5120 x 1440, the compass is round in their screenshot, and four checkpoints saved without errors. The player found no way to save by hand in this game, so do not ask for it. **Subtitles:** the original game starts each line at a fixed distance from the left edge of the screen, which is the far left at 32:9. At the player's request, build 3 changes that setting so they sit near the middle, where 4:3 has them. **Known fault in build 3:** at 32:9, **Restore original** leaves the subtitles in the middle. The next build is meant to fix that.

**How the three builds work:** all three edit the game's own unpacked DLL files and a few lines of its settings, with backups and a one-click undo. They set the resolution themselves, so no Steam launch options are needed. They add no DLL and do not change the EXE. The three EXEs are packed and contain a Steam ownership check, so leave them alone and do not unpack them. The installers are in the game folders. On December 25, 2026 work started on making them better for other screen sizes. Only the builds named above are confirmed in game, so any newer one needs its own test. Source and full notes are in [COD1-test](experiments/COD1-test/README.md), [UO-test](experiments/UO-test/README.md) and [COD2-test](experiments/COD2-test/README.md). See the [to-do list](docs/TODO.md#first-three-games).

**What the first test on December 25, 2026 showed:** Call of Duty (2003) started and closed normally with build 1, but at a 4:3 size, because the Steam launch options were not set and the menu lists only 4:3 sizes. The United Offensive build was never installed. The player remembers applying the Call of Duty 2 patch, but the files show it was not active, and why is not known. So both results are from the unmodified games. United Offensive does not list 5120 x 1440 either. Call of Duty 2 has a bug that crashes it when it changes resolution. The research concluded that editing the game DLLs and settings is the right approach for now. A separate mod is the fallback. Build 2 of Call of Duty (2003) then ran at 5120 x 1440 with the right view, compass, health and ammo. Its messages and subtitles were stretched and its crosshair was very thin, which build 3 fixes.

**Ready for the player's test: Modern Warfare Remastered DLL build (source only, no download).** The installer adds `hid.dll` and has only been tested on a stand-in program and on copies. It has never run in the real game. The player's first step is the campaign without the mod at 5120 x 1440 on Auto. If that looks wrong, the next step is **Check only**, which writes a log and changes nothing. Choose 32:9 only if that log supports it. State the ban risk in any steps. Design, test plan and log guide are in [experiments/MWR-DLL-test](experiments/MWR-DLL-test/README.md).

**The World at War source and patcher are on `main`, and the v1.0.0 download was replaced with the same build on December 24, 2026.** The Steam version refuses an edited EXE with `Application load error 3:0000065432`. The tool now installs a small mod file, `faultrep.dll`, that sets the ratio as the game starts. The EXE is never edited. The player confirmed it in game on December 24, 2026. Read the [WaW handoff](docs/WaW.md) before changing anything.

**Advanced Warfare is released.** The player confirmed the picture and HUD in game at 5120 x 1440 on December 24, 2026. Its patcher adds one mod file, `hid.dll`. Read the [AW handoff](docs/AW.md) before changing anything.

**Black Ops is released as a mod file.** On December 24, 2026 the player asked for the DLL build to replace the EXE patch as the download. They had died in the place that closed an earlier HUD test, and the game kept running. The patcher adds `XINPUT1_3.dll`, which sets the ratio and moves the HUD in from the screen edges. It also puts the original `BlackOps.exe` back if an older patch is present. The mod file in the download is exactly the one tested. The player reported on December 25, 2026 that the whole HUD works well, and later that day that they finished the whole campaign with no mod problems. Read the [Black Ops handoff](docs/BO1.md) before changing anything.

**Never edit game code in `BlackOps.exe`.** A HUD test that did so closed itself with exit code `0x8000DEAD` when the player died. That code belongs to the game's copy protection. A later read-only check found that loading a save, as the game does after a death, runs a check that covers the changed code. Do not try to get around it. That test build is retired and only on the player's PC.

**Confirmed in game: Black Ops II DLL build. Test build 4 is released, build 2 was before it.** On December 25, 2026 the player reported that it works in game, that loading a save works, and that the game reloaded the checkpoint after a death without a crash. That was test build 2. The player also said the HUD and menus look good. The log shows the ratio set 0.2 seconds after the start and a 5120 x 1440 picture. The player asked for it on December 24, 2026. Source, design, log guide and tests are in [experiments/BO2-DLL-test](experiments/BO2-DLL-test/README.md). The installer adds `faultrep.dll`, the method confirmed for World at War. It changes the stored 16:9 value after Steam's startup is done and, since test build 3, the places of movies and the mission title in the game's own data. `t6sp.exe` stays original.

- **Checked:** the DLL in a stand-in 32-bit program with the game's memory layout, 49 installer checks on copies, and separate reviews of the DLL and the installer. The problems they found were fixed.
- **Problems the player found on December 25, 2026, with screenshots:** movies cut off at the top and bottom, a broken mission title at the bottom left, and a crosshair that shakes when aiming on the river barge.
- **Test build 3, tried the same evening:** the title "appears to be fixed", the movies were still cropped because the mod looked for a slightly wrong size.
- **Test build 4, confirmed by the player the same evening (released):** "cutscenes are fixed and playing in their original aspect ratio". The log agrees. It changes the game's own writable numbers, no code. The installer is `experiments/BO2-DLL-test/bin/BO2-DLL-test-installer.exe`, SHA-256 `46498A64...`. It is in the game folder and installed since December 25, 2026, about 10:15 PM Eastern. The shaking has no proven cause, and the mod is very unlikely to be involved. The player put it down to playing at about 120 frames per second and asked to leave it. See the [test notes](experiments/BO2-DLL-test/README.md).
- **Test build 2, reviewed again on December 25, 2026:** no code changes and one 4-byte write to stored data, the same kind of change that survives in the Black Ops mod. Installing, updating and undoing left a scratch copy of the game files identical.
- **Released installer:** test build 4, `games/BO2/BO2-Ultrawide-patcher.exe`, SHA-256 `46498A64...`, since the evening of December 25, 2026, at the player's request: "go ahead and push it into the release with the current build". Its file details still say "Not yet checked in game."
- **Previous installer:** test build 2, now `bin/archive/BO2-DLL-build2/BO2-Ultrawide-patcher.exe`, SHA-256 `E4FB3927...`. It replaced test build 1 in the game folder on December 25, 2026, with the player's approval. The player installed it that day, and it was the download until test build 4.
- **If something goes wrong:** read `COD-Ultrawide-BO2.log` in the game folder and the exit code in Steam's `logs/gameprocess_log.txt`. If the game refuses to start or closes itself, stop there and do not work around the protection.

**Ready for the player's test: Infinite Warfare DLL build (source only, no download).** The player asked for another game's test build on December 24, 2026. Source, design, log guide and tests are in [experiments/IW-DLL-test](experiments/IW-DLL-test/README.md). The installer adds `dsound.dll`, which uses the Advanced Warfare method. `iw7_ship.exe` stays original.

- **Checked:** the DLL in eight cases of a stand-in 64-bit program with the game's memory layout, and 36 installer checks on copies.
- **Not checked:** the real game, with or without the mod. Whether a single 16:9 value exists after unpacking is an inference.
- **Online risk:** campaign, multiplayer and Zombies share one EXE, and Activision's policy for this game bans changing game data in memory. Remove the mod before going online.
- **Installer:** `IW-DLL-test-installer.exe`, SHA-256 `5091D2F8...`, copied to the game folder but not run.
- **Test plan:** start the campaign once without the mod at 5120 x 1440 and take screenshots of the HUD, the mission map and a cutscene. Then install the mod and compare.
- **After the test:** read `COD-Ultrawide-IW.log` in the game folder and the exit code in Steam's `logs/gameprocess_log.txt`. If the game refuses to start or closes itself only with the mod, stop there and do not work around the protection.

**Black Ops III: we are making our own mod. The [Black Ops III page](docs/BO3.md) has the full findings and every build.** The plan is one mod of our own that corrects the picture as the game draws it, a Direct3D 11 layer. It has to cover the mission HUD, all the menus, the main menu, the safehouse and every other stretched scene. Saves and progress have to work normally. It is in a trial stage:

- **Picture test 1** ran in the game for a full session on December 25, 2026, 7:44 to 7:48 PM Eastern. The game accepted it and closed normally. It fixed nothing by design, but recorded how the game draws: the main menu and one level, probably the safehouse, use a 16:9 camera on the 32:9 picture, and the HUD and menus can be separated from the 3D picture.
- **Picture test 2** ran the same evening, 7:56 to 7:58 PM, and closed normally. The main menu and the safehouse filled the screen with normal shapes and no black bars. In the safehouse, objects near the left and right edges were missing, because the game leaves out what its own 16:9 view cannot see. No mission was entered.
- **Picture test 3** ran from 8:04 to 8:19 PM and closed normally. **The 3D picture works at 32:9 in the main menu, the safehouse and the first mission**, with the game's own **Field of View** setting at 120. The player saw nothing vanish at the edges and no slowdown. Frame times were not measured. Still wrong: visible lines at the sides, the world showing beside a cutscene, floating icons cut off and a narrow crosshair.
- **[Picture test 4](experiments/BO3-D3D11-test/README.md)** ran from 8:20 to 8:27 PM and closed normally. The full-width 3D picture and the crosshair work. Still open: the seam at the edges of the HUD, the sides of menus and cutscenes, and the pause menu. Its log and recordings have not been studied yet. **Pick up from [docs/BO3-RESUME.md](docs/BO3-RESUME.md).**

Only the first mission has been checked, there is no download and nothing is published. The hardest part is the mission HUD, which has to be corrected without squeezing the 3D picture behind it. When it is ready, it goes on GitHub and Nexus Mods with our shared installer, after the player says yes.

**The Steam Workshop route is dropped.** Three test mods were made with the official Mod Tools on December 25, 2026. Test 1 loaded in the campaign without a crash. Test 2 stopped with a script error when loading a mission, because our script called `PrintLn`, a developer-only function. Test 3 removed that call and was never run. The route was dropped because it would not fix everything and because such mods reportedly may block campaign progress, which is still not confirmed. With test 1 on, the mission checkpoint saved in the mod's own folder, but the player stats file stayed almost empty: 10 bytes in use, against 26 in the normal one. No mission was finished with the mod on. The player does not want to risk a full playthrough on that. The Mod Tools are now used only to learn how the game works. The test mod, its save folder and its installer are out of the game. Copies are in `experiments/BO3-mod-test/archive`.

**Ban risk:** the player accepts it for their own Black Ops III tests and will not play it online. Still state it plainly for everyone else, and never work around the game's protection. The rest of this section is about the older DLL build.

**The DLL build crashed in its first test and was dropped.** **Result, December 25, 2026:** with 32:9 installed, the first run crashed after the intro movies, before the main menu. The log shows the value at `0x02F28C90` changed 3 seconds in and the window at 5120 x 1440. About 25 seconds later the game jumped to an address outside every loaded file (exit code `0xC0000005`). The next run, without the mod, lasted two minutes, updated the campaign save and exited normally. So the mod is almost certainly the cause. The crash dump fits a reaction by the game's protection, which is likely but not proven. This build is dropped: leave the mod off, skip **Check only** and do not work around the protection.

**Without the mod at 5120 x 1440**, measured from the player's screenshots the same day: one mission scene is correct, with more view at the sides. Menus, on-screen icons, the main menu character and a hangar-like room are stretched to twice their width. The first Mod Tools test showed that the room is the safehouse, `cp_sh_mobile`, and that the first mission, `cp_mi_eth_prologue`, is correct. What makes some scenes stretch is unknown. No mission HUD was visible in the shots. The game has no aspect ratio setting. The player turned down black bars and wants a real fix.

**Background.** The DLL build added `hid.dll`, the Advanced Warfare method, and left `BlackOps3.exe` original. Its installer, SHA-256 `2FF5AA21...`, is kept in `experiments/BO3-DLL-test/archive` and must not be used. Its test steps no longer apply. Source and notes are in [experiments/BO3-DLL-test](experiments/BO3-DLL-test/README.md).

- **Online risk, for any mod:** campaign, multiplayer and Zombies share one EXE. The player's PC already had an outbound firewall block for it. Turn mods off before going online.

**Ready for the player's test: Modern Warfare 2 Campaign Remastered DLL build (source only, no download).** The installer adds `hid.dll`, leaves `MW2CR.exe` original and is in the game folder, not run. It has only been tested on a stand-in program and on copies. Start without the mod: set the high DPI override for `MW2CR.exe` and see whether 5120 x 1440 can then be selected. The mod's **Check only** option comes next, and 32:9 only if its log supports it. State the ban risk in any steps. The player wants it to cover the 32:9 resolutions people commonly have, not only their own. Its single 32:9 setting is meant for 3840 x 1080, 5120 x 1440 and 7680 x 2160, and the player can check only 5120 x 1440 in the game. Source and full notes are in [MW2CR-DLL-test](experiments/MW2CR-DLL-test/README.md). See the [to-do list](docs/TODO.md#modern-warfare-2-campaign-remastered).

### Next steps

1. Black Ops III: pick up from [docs/BO3-RESUME.md](docs/BO3-RESUME.md). Read test 4's log and recordings, then correct the seam at the edges of the HUD, the sides of menus and cutscenes, and the pause menu. See [the Black Ops III page](docs/BO3.md) and the [to-do list](docs/TODO.md#black-ops-iii-mod).
2. Black Ops II is the game the player is on now, and its fixes come first. The player confirmed the cutscenes with test build 4. It is the download now. Still to see: the mission title with build 4 and a movie inside a mission. Once they finish without issues, mark **Full campaign Tested**.
3. Have the player test Modern Warfare 2 Campaign Remastered, first with only the high DPI override and then with the DLL build. State the ban risk in the steps. See the [to-do list](docs/TODO.md#modern-warfare-2-campaign-remastered).
4. The player tries the newer installers for the first three games: build 6 of Call of Duty (2003), `COD1-Ultrawide-patcher.exe`, and of United Offensive, `UO-Ultrawide-patcher.exe`, and build 4 of Call of Duty 2, `COD2-Ultrawide-patcher.exe`. They are in the game folders beside the confirmed ones, which are still named `*-test-installer.exe`. Replace the released files only after the player has confirmed the new ones in game.
5. Have the player test the Infinite Warfare DLL build with the plan above. They have not said when.
6. The player tries Modern Warfare Remastered without a mod at 5120 x 1440 on Auto and sends screenshots of the HUD, the pause menu and a cutscene. The result decides whether its test build is needed.
7. The player plans to play Call of Duty 4, World at War and Ghosts from start to finish at some point and will check the HUD again then. Call of Duty 4 and World at War were not installed on December 25, 2026, so reinstall them first.
8. At the next World at War rebuild, remove "Experimental" from its window title and file details, and update the title check in `tests/test-backup.ps1`.
9. Ask the player whether Advanced Warfare's menus are readable in borderless mode. See the [to-do list](docs/TODO.md#advanced-warfare).
10. **Final step for 1.0:** once the target is met, ask the player, then move the `v1.0.0` tag to the current code. See [Publishing](#publishing). Leave the tag alone until then.
11. In a future release, after 1.0, stop cutscenes from stretching, with black bars at the sides if needed. See the [to-do list](docs/TODO.md#cutscenes-in-every-game).
12. When convenient, run the full suite on Windows, which needs PowerShell 7. The released World at War EXE was built and checked on Linux. The source also compiles with `build.ps1` on Windows, but that build has not been tested.

**Pushing to GitHub:** the player asked on December 25, 2026 to avoid frequent small commits. They approved two combined updates later that day, and then a third push for the new Black Ops II build and the handoffs. This version is part of the third. Collect new changes in the local folder, list them below, and wait for substantial progress and the player's yes before the next push or release page change.

**Waiting to go up** (add a line for each local change):

- **Black Ops III, left out on purpose:** `experiments/BO3-mod-test/build.ps1`, because it contains a few lines of the game's own script. Also leave out the `bin` and `archive` folders of `experiments/BO3-D3D11-test` and `experiments/BO3-mod-test`. They hold builds, recordings and a save.
- **First three games, next version:** build 6 of Call of Duty (2003), SHA-256 `1AFE9A1C...`, and United Offensive, `C1AC2BCF...`, and build 4 of Call of Duty 2, `096E48D7...`. Source and new READMEs are in `experiments/COD1-test`, `UO-test` and `COD2-test`. The game changes are the same as in the confirmed builds. New are a line for the screen's own size when it is not in the list, single sizes in the Call of Duty 2 list, no "test" in names and titles, and **Restore original** putting the Call of Duty 2 subtitles back. Do not push them before the player has confirmed them in game. The released source is in commit `e1c1b6d`. Never push `experiments-next`, a leftover copy.

The local project folder is not a Git checkout. To push, clone the repository separately, check that `main` has not moved and copy the changed files in. Git on the player's PC is signed in to GitHub. GitHub CLI and PowerShell 7 are not installed there. To change the release without them, push a one-time GitHub Actions workflow on a temporary branch, check the result and delete the branch.

## EXE patch or DLL

The player asked on December 24, 2026 which method is most stable for the released EXE patches. MW2 was left out because it is already fully played. The check was read only.

**Recommendation: keep the EXE patch for Call of Duty 4, Modern Warfare 3 and Ghosts.** A DLL makes the same change in memory each time the game starts, and it adds new ways to fail, such as timing, antivirus flags and clashes with other mods. It helps where the EXE cannot be edited, as with World at War and Advanced Warfare, or where a fix needs numbers that exist only while the game runs, as with the Black Ops HUD. The player chose the DLL for Black Ops after testing it.

| Game | Best method | Reason |
| --- | --- | --- |
| Call of Duty 4 | EXE patch | One stored number, no game code. Steam accepted the edited EXE. |
| Black Ops | Mod file | The HUD edges are calculated while the game runs, and editing the code that sets them closes the game. |
| Modern Warfare 3 | EXE patch | The fix is in game code, so a DLL would have to rewrite code while the game runs. |
| Ghosts | EXE patch | One stored number, no game code. |

**Modern Warfare 3 since then:** the player finished the full campaign with the EXE patch on December 24, 2026 without issues.

**Still open:** the other logged runs with the current patches are short: about 2 minutes for Call of Duty 4, 1 for World at War, 7 for Ghosts and 6 for Advanced Warfare. All closed normally. None has a reported death. Black Ops now has three long runs, 4 hours 34 minutes, 4 hours 6 minutes and 2 hours 8 minutes, which also closed normally.

## Working with the player

- Hand over a finished build in the game folder. The player runs it, starts the game and reports what happened. Do not ask the player to run build or test commands.
- Ask before changing how a tool is used. Games that edit their EXE keep **Apply patch**, the automatic `.bak` backup and **Restore original**. World at War on Steam, Black Ops and Advanced Warfare use **Install mod** and **Remove mod** and make no backup, as the player requested.
- Stay on the requested game and task. Get the exact error message before designing a fix.
- Build and test on Windows. Use a session that runs directly on the player's PC. An earlier cloud session had no Windows shell and no write access to GitHub.
- The tools are for single-player only.
- Push or publish only when the player asks.

### Building without Windows

Avoid this unless the player agrees. The normal build is [build.ps1](build.ps1) on Windows. The released WaW patcher was made elsewhere. To reproduce it, compile with `mcs -langversion:5 -nostdlib -noconfig` and reference `mscorlib`, `System`, `System.Core`, `System.Drawing` and `System.Windows.Forms` from the `v4.5` folder of [mono/reference-assemblies](https://github.com/mono/reference-assemblies). Never compile against the installed Mono runtime libraries. The result passes tests on Linux and then fails on Windows with "Method not found". Check that every referenced method exists in those assemblies before handing the EXE over.

## Project layout

- `games/<ID>/` holds the profile, standalone `<ID>-Ultrawide-patcher.exe` and any game-specific tests or tools. AW and BO3 have diagnostic guides. Both use [compare_view.py](shared/compare_view.py). Check the measurement code separately with `python tests/test-compare-view.py` using NumPy and Pillow.
- [Menu.cs](shared/Menu.cs) provides the Windows Forms interface for all eleven released tools. Keep each title, installation hint and warning specific to the game. Experimental status stays visible in the tool, README and release notes. The filename follows the same convention for all games.
- [SingleOffset.cs](shared/SingleOffset.cs) handles MW2, BO2 and Ghosts. [Scanner.cs](shared/Scanner.cs) handles COD4 and WaW. [RatioFile.cs](shared/RatioFile.cs) adds and removes the `faultrep.dll` used by the Steam version of WaW and the `hid.dll` used by AW. [BO1](games/BO1/BO1-Ultrawide.cs) does the same for its `XINPUT1_3.dll` and also undoes older EXE patches. [MW3](games/MW3/MW3-Ultrawide.cs) has its own aspect and HUD edits.
- [Backup.cs](shared/Backup.cs) handles recovery. Change only the sibling campaign file. Leave multiplayer, separate Zombies executables and settings alone.
- `experiments/` holds source for test builds, with their own build scripts, tests and notes. They are not part of `build.ps1`. Compiled files stay out of Git. Builds confirmed in game are kept under `games/<ID>/` with the normal download name, and `release.ps1` publishes them: COD1 `24CAB44E...`, UO `07B468F0...`, COD2 `73EE2095...` and BO2 `46498A64...`. They are the exact files the player tested, only renamed, so their windows and one error message still say "test". The next build of each should drop that.
- `tests/` contains shared suites and paths. `bin/<ID>/` contains local builds and previews. Keep older builds, retired prototypes, game files, backups and private paths out of Git.

An active patch selects its own preset. For an unpatched game, MW2 and BO1 read `players/config.cfg` and MW3 reads `players2/config.cfg`. The fallback for all games is 32:9.

## Backup compatibility

This applies to every tool that edits its EXE. World at War on Steam uses it only to undo an edit left by an older patcher. Black Ops and Advanced Warfare do not use it. The Black Ops patcher leaves an older `.bak` file in place.

Append `.bak` to the complete EXE filename. Opening the menu checks the backup without writing anything. Use the previous `.ultrawide.bak` or `.original-<build>.bak` only when the new file is absent. Verify that older backup and copy it to the new name on the next change, including restore. Never overwrite either file or bypass a corrupt new backup.

On first apply, verify the unpatched bytes, write a unique temporary file beside the game, flush it to disk and verify its hash. Rename it to the permanent backup with a non-overwriting move. Reopen the backup with a read lock that blocks writes and deletion, verify it and build the new output from those bytes. Stage the output, check that the target is unchanged and replace it. The lock lasts through the final verification. Restoration keeps the backup. For unrecognized COD4 and WaW sizes the saved hash confirms consistency with the original input only.

## Manual recovery

If the patcher will not open, close the game and show file extensions in Explorer. Move the patched EXE aside. Copy the verified backup for the same build and rename the copy to the [original filename](README.md#switch-or-undo). Keep the backup intact.

For World at War on Steam, close the game and delete `faultrep.dll` from the game folder. For Black Ops, delete `XINPUT1_3.dll`. For Advanced Warfare, delete `hid.dll`.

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

The latest release check passed 364 checks using six Steam originals and synthetic fixtures. COD4 was unavailable, so its scanner, menu and backup tests used simulated data. Repeat with a real `iw3sp.exe` when available. That count predates the new WaW method, which changes the WaW totals. It also predates Advanced Warfare, whose 24 checks pass on Windows, and the Black Ops mod file, whose 51 checks replace its earlier ones. Record the new number after the next full Windows run. File tests cannot establish launch or visual behavior.

The [backup suite](tests/test-backup.ps1) checks controls, presets, apply, reopen, switch, restore and reapply. It covers legacy backups, conflicting or corrupt files, missing backups, blocked paths and locked targets. A rejected operation must leave existing files intact and clear temporary files. Preserve the backup timestamp. Never create a new backup from patched bytes.

The WSGF reports for [Ghosts](https://www.wsgf.org/dr/call-duty-ghosts), [Call of Duty 4](https://www.wsgf.org/dr/call-duty-4-modern-warfare) and [World at War](https://www.wsgf.org/dr/call-duty-world-war) describe the 16:9 value used by these tools.

## Publishing

The game tables in the README, [release.ps1](release.ps1) and the GitHub release notes share the same labels. Use "Confirmed in game, file-tested on Steam build N" once the player confirms a game. **Works** shows whether the game is confirmed, in testing or known to be broken. A test build without a download counts as in testing. **Full campaign Tested** is checked only when the player reports finishing the whole campaign with the patch installed and no issues. The player edits the release notes directly, so read the live text before changing it.

Keep game tables in original release order, oldest first. Include the year in each row.

**One download per game.** The player set this on December 25, 2026: "we should only have 1 mod release for each game with the working up to date version there." Name each file `<ID>-Ultrawide-patcher.exe`, without "test". When a newer version is confirmed in game, replace the old file and keep a copy of it on the player's PC under `bin/archive`. Games not confirmed in game get no download.

1. For a new game update [build.ps1](build.ps1), [release.ps1](release.ps1), the test runner, tests, ignore rules, README and handoffs. Attach one current standalone EXE per supported game. No game files or local archives belong in the release.
2. Push to [michael31655/COD-Ultrawide](https://github.com/michael31655/COD-Ultrawide) from a clone, as described under [Next steps](#next-steps), and use GitHub Actions for publishing assets. Compare the current branch with the proposed commit and verify the eleven committed patchers against the tested copies.
3. For [v1.0.0](https://github.com/michael31655/COD-Ultrawide/releases/tag/v1.0.0), leave the tag alone until 1.0 is finished. GitHub makes the two "Source code" files on the release page from it, so they hold only the initial MW2 version. On December 25, 2026 the player chose to update the tag only when the 1.0 target is met. Check with them again before doing it. The downloads must stay the same when the tag moves. Link the exact source commit in the release notes. Check every public download against its SHA-256 before retiring superseded assets.
4. Only for a new authorized tag, `.\release.ps1 -Publish -Tag vX.Y.Z` uses an authenticated GitHub CLI and a clean checkout synced to main. It publishes the committed game-folder builds without recompiling.
