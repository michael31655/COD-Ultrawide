# To do

Work agreed with the player, last checked on December 25, 2026.

**Next:** the player finished the Black Ops campaign with the released mod on December 25, 2026. Call of Duty (2003), United Offensive and Call of Duty 2 passed short in-game tests the same day. The player is playing the [Black Ops II](#black-ops-ii) campaign now, and its cutscenes are fixed since that evening. The player also asked to look at [Modern Warfare 2 Campaign Remastered](#modern-warfare-2-campaign-remastered) after Black Ops. They finished the Modern Warfare 3 campaign without issues on December 24, 2026. [Black Ops III](#black-ops-iii-mod) is still open. For the other released games, see the [next steps in the maintainer handoff](../HANDOFF.md#next-steps).

| Game | Decision | Next step |
| --- | --- | --- |
| [Call of Duty (2003)](#first-three-games) | Test build 5 confirmed in short tests, released | Full playthrough at some point |
| [Call of Duty: United Offensive (2004)](#first-three-games) | Test build 5 confirmed in short tests, released | Full playthrough at some point |
| [Call of Duty 2 (2005)](#first-three-games) | Test build 3 confirmed in short tests, released | Full playthrough at some point |
| [Black Ops (2010)](#black-ops) | Released with the mod file. Full campaign completed | None |
| [Modern Warfare 3 (2011)](#modern-warfare-3) | Released. Full campaign completed | None |
| [Black Ops II (2012)](#black-ops-ii) | DLL version confirmed in game, released. Cutscenes fixed | Full playthrough, under way |
| [Advanced Warfare (2014)](#advanced-warfare) | Released | Check borderless menus |
| [Black Ops III (2015)](#black-ops-iii) | First DLL version and Workshop mod dropped. Our own [picture-correcting mod](#black-ops-iii-mod) is in a trial stage | Pick up from [BO3-RESUME.md](BO3-RESUME.md) |
| [Infinite Warfare (2016)](#infinite-warfare) | DLL version in testing | Player tests the game without the mod, then with it |
| [Modern Warfare Remastered (2017)](#modern-warfare-remastered) | Test build ready, not yet run in game | Player tries the game without the mod |
| [Modern Warfare (2019)](#modern-warfare-2019) | Left out for now | None |
| [Modern Warfare 2 Campaign Remastered (2020)](#modern-warfare-2-campaign-remastered) | Test build ready, not yet run in game | Player tries the high DPI override, then the test build |
| [Cutscenes in every game](#cutscenes-in-every-game) | Future release, not 1.0 | Wait until 1.0 is finished |

## Version 1.0

**Target:** each game runs at the right aspect ratio, its HUD works correctly and the player has finished a full playthrough. They set the first two on December 24, 2026. On December 25 they described 1.0 as the point where we "finish all our games and confirm our 1.0 target of all games working and having a full playthrough". The work goes one game at a time, and 1.0 is still in progress even though a v1.0.0 release page already exists.

**The first three games are in 1.0:** the player decided on December 25, 2026 that Call of Duty (2003), United Offensive and Call of Duty 2 are part of it. All three have passed short [in-game tests](#first-three-games) at 5120 x 1440 and are on the release page.

**Not in 1.0:** [cutscene fixes](#cutscenes-in-every-game). A stretched or cropped cutscene does not hold up 1.0. Note it for the later release and move on.

- [ ] Confirm the ratio and HUD in the games not yet confirmed: Black Ops III and Infinite Warfare. Black Ops II was confirmed on December 25, 2026.
- [x] Confirm how the Black Ops HUD looks with the mod file. The player reported on December 25, 2026 that the whole HUD works well so far. They finished the campaign later that day with no mod problems.
- [ ] Check the HUD again in Call of Duty 4, World at War and Ghosts. The player does not recall any HUD issues in them and will check during full playthroughs at some point.
- [ ] Full playthrough of every game. Done: Modern Warfare 2, Black Ops and Modern Warfare 3. See [what is left](#full-playthroughs-still-to-come).
- [ ] **Final step:** when all of that is done, ask the player, then move the `v1.0.0` tag to the current code. The "Source code" files on the release page come from that tag and hold only the first Modern Warfare 2 version. The player decided on December 25, 2026 to wait until 1.0 is finished. Do not change the tag before then.

## First three games

The player asked on December 25, 2026 to add Call of Duty (2003), United Offensive (2004) and Call of Duty 2 (2005). They are installed on the player's PC. **Call of Duty (2003) and United Offensive work with test build 5 in short in-game tests, and Call of Duty 2 works with test build 3. The installers the player tested are on the release page.** All three are part of [version 1.0](#version-10).

| Game | Single-player EXE | Steam app / build | DLL files the test build edits | Download |
| --- | --- | --- | --- | --- |
| Call of Duty (2003) | `CoDSP.exe` | 2620 / 60145 | `cgamex86.dll`, `uix86.dll` | `COD1-Ultrawide-patcher.exe`, `24CAB44E...` |
| United Offensive (2004) | `CoDUOSP.exe`, in the same folder as Call of Duty | 2640 / 1024 | `uo_cgamex86.dll`, `uo_uix86.dll` | `UO-Ultrawide-patcher.exe`, `07B468F0...` |
| Call of Duty 2 (2005) | `CoD2SP_s.exe` | 2630 / 76657 | `gfx_d3d_x86_s.dll` | `COD2-Ultrawide-patcher.exe`, `73EE2095...` |

**First test, December 25, 2026:**

| Game | What the player reported | What the files and logs showed |
| --- | --- | --- |
| Call of Duty (2003) | They could not select their native resolution, 5120 x 1440 | Build 1 was installed and the game started normally, but without the Steam launch options it needed. The menu lists only 4:3 sizes |
| United Offensive | The same problems as Call of Duty (2003) | Build 1 was never installed. The unmodified game does not list 5120 x 1440 |
| Call of Duty 2 | The game crashes when they apply 5120 x 1440 | The player remembers applying build 1, but the files show it was not active. Why is not known. The unmodified game crashes when it changes resolution |

**Later tests of Call of Duty (2003) and United Offensive, December 25, 2026:**

| Build | Result at 5120 x 1440 |
| --- | --- |
| Test build 2, Call of Duty (2003) only | The 3D picture, compass, health and ammo were right. Messages and subtitles were stretched, and the crosshair was very thin |
| Test build 3 | Call of Duty (2003): the player said the HUD, text and crosshair look great. United Offensive: the player said it looks correct, but a save by hand stopped the game with a memory error |
| Test build 4 | **Do not use.** Both games crashed after every save by hand, because of a wrong call in the mod |
| Test build 5 | The player said the crash on saving is fixed in both games. Both logs show build 5 at 5120 x 1440, and both runs closed normally after less than a minute. The United Offensive save was in Bastogne, where build 3 had failed. The Call of Duty (2003) save was in the training mission, which is small enough to fit the old memory limit |

**Later tests of Call of Duty 2, December 25, 2026:** the player said that test build 2 works. They then confirmed that test build 3 centers the subtitles and that changing graphics options no longer crashes the game. With build 2 the game log shows 5120 x 1440, the compass is round in the player's screenshot, four checkpoints saved without errors, and all runs of both builds closed normally. The player found no way to save by hand in this game, so do not ask for it.

**About the current test builds:**

- **Method:** each installer edits the game's own unpacked DLL files and a few lines of its settings, and saves backups first. It adds no DLL and does not change the EXE. The three EXEs are packed and contain a Steam ownership check, so the project leaves them alone.
- **Resolution:** the builds set 5120 x 1440 themselves. No Steam launch options are needed. Clear any left from build 1.
- **Call of Duty (2003) and United Offensive:** the edit corrects the view, HUD and menus, and adds the installed size to the Video Mode list. If Windows display scaling is above 100%, the installer also turns it off for that EXE. Since build 3 it also draws messages and subtitles in their normal shape and makes the crosshair as large as it was at 1024 x 768. A few rare messages, menu backgrounds and loading screens may stay stretched. Intro movies may stay black.
- **Saving at high resolutions, first two games:** after a save by hand or a quicksave the game takes a picture of the screen. At 5120 x 1440 that picture does not fit beside some missions in the original 128 MB memory pool. Build 5 raises the pool to 256 MB, which by the mission sizes should be enough for every mission, even at 7680 x 2160.
- **Call of Duty 2:** the edit changes the 16:9 ratio and the model detail distance. It also moves the address where the DLL loads, which stops the crash when the graphics options change. **Subtitles:** the original game starts each line at a fixed distance from the left edge of the screen, which is the far left at 32:9. At the player's request, build 3 changes that setting so they sit near the middle, where 4:3 has them. **Known fault in build 3:** at 32:9, **Restore original** leaves the subtitles in the middle. The next build is meant to fix that.
- **Source and full notes:** [Call of Duty (2003)](../experiments/COD1-test/README.md), [United Offensive](../experiments/UO-test/README.md) and [Call of Duty 2](../experiments/COD2-test/README.md).

- [x] Build a first test version of each for the player. All three edit the game's own DLL files.
- [x] Player tries each game. All three had problems with 5120 x 1440.
- [x] Find out why 5120 x 1440 cannot be selected in the first two games, and why Call of Duty 2 crashes.
- [x] Research whether editing the game DLLs is the right approach. Yes for now, together with the settings. A separate mod is the fallback, for example if the player wants movies fixed too. Do not work around the games' protection.
- [x] Make new test builds for the player.
- [x] Player tests Call of Duty (2003) and United Offensive. Build 5 of each passed short tests on December 25, 2026, including saving by hand.
- [x] Player tests Call of Duty 2. Build 2 passed a short test on December 25, 2026, and build 3 passed later that day.
- [x] Player decides where the Call of Duty 2 subtitles go. They sit near the middle since build 3, confirmed by the player.
- [x] In Call of Duty 2, change a graphics option and apply it. This crashed the unmodified game. The player reported no crash with build 3.
- [ ] Player plays Call of Duty (2003), United Offensive and Call of Duty 2 from start to finish at some point, then mark **Full campaign Tested** for each.
- [x] Make **Restore original** put the Call of Duty 2 subtitles back. Build 3 leaves them in the middle at 32:9. Build 4 corrects it, not yet tried in the game.
- [x] Improve the three installers for other screen sizes. Build 6 of Call of Duty (2003) and United Offensive and build 4 of Call of Duty 2 are in the game folders, named `<ID>-Ultrawide-patcher.exe`.
- [ ] Player tries those newer installers in the games. They have not been used yet. A new build needs its own in-game test before it replaces the released one.
- [x] Ask the player whether these three games should get downloads. On December 25, 2026 they asked for installers in the release for every fix confirmed in game.
- [x] Publish the source. The player asked for it on December 25, 2026.
- [x] Decide with the player whether these games are part of 1.0. All three are.

## Modern Warfare 3

- [x] Player finishes the campaign with the current patcher installed. They reported on December 24, 2026 that it went from start to finish without issues.
- [x] Mark **Full campaign Tested** in the README and release tables.

## Full playthroughs still to come

Every game needs a full playthrough for [version 1.0](#version-10). Most logged runs so far are short. Mark **Full campaign Tested** for each one they finish without issues.

- [ ] Call of Duty 4. It is not installed on the player's PC, so it has to be reinstalled first.
- [ ] World at War. It was not installed on December 25, 2026, so reinstall it and click **Install mod** again.
- [ ] Ghosts.
- [ ] Call of Duty (2003), United Offensive and Call of Duty 2.
- [ ] Black Ops II. The player has started it.
- [ ] Advanced Warfare.
- [ ] The games still in testing, once their builds work in game.

Call of Duty 4 and Ghosts keep the EXE patch. See [EXE patch or DLL](../HANDOFF.md#exe-patch-or-dll).

## Black Ops

The mod file version replaced the EXE patch as the download on December 24, 2026, at the player's request. See the [Black Ops handoff](BO1.md).

- [x] Test the HUD margin as an EXE edit. The HUD looked better, but the game closed itself when the player died. That build is retired.
- [x] Build a version that changes stored numbers only.
- [x] Player tests a death with it. The game kept running in the same place, and the log shows the ratio and HUD margin were applied.
- [x] Publish it in place of the EXE patch.
- [x] Player finishes the campaign with the mod installed. They reported it finished on December 25, 2026.
- [x] Player says whether anything else looked wrong. They said the black characters below were all, so **Full campaign Tested** is ticked in the README and release tables.
- [x] Black characters in the "Victor Charlie" tunnels. This matches an old bug in the game itself that players reported without this mod, so there is nothing to fix here.
- [ ] Optional: check a switch between fullscreen and windowed. The player has not reported on it.
- [x] Ask how the HUD looks. The player said on December 25, 2026 that the whole HUD works well so far.
- [x] Off-center pop-up text. The player reported on December 25, 2026 that it is fixed with the released mod.

## Black Ops II

- [x] Build a DLL version that leaves `t6sp.exe` original. See [experiments/BO2-DLL-test](../experiments/BO2-DLL-test/README.md).
- [x] Player tests `BO2-DLL-test-installer.exe`. On December 25, 2026 the player reported that it works in game, that loading a save works, and that the game reloaded the checkpoint after a death without a crash. The player also said the HUD and menus look good.
- [x] Release the installer, at the player's request.
- [x] Research the problems the player found on December 25, 2026: movies cut off at the top and bottom, a broken mission title at the bottom left, and a crosshair that shakes when aiming on the river barge.
- [x] Build fixes for the movies and the mission title, test builds 3 and 4. The title appears fixed with build 3. See the [test notes](../experiments/BO2-DLL-test/README.md).
- [x] Player tests a cutscene with build 4: fixed, in its original shape.
- [x] Replace the released build 2 with build 4. The player asked for it on December 25, 2026.
- [ ] Player looks at the mission title with build 4 and a movie inside a mission. Then read the log.
- [x] Crosshair shaking on the barge: closed at the player's request on December 25, 2026. They play at about 120 frames per second and put it down to that. The cause was not tested.
- [ ] Player finishes the campaign, then mark **Full campaign Tested**.

## Advanced Warfare

**Requirement:** the player wants borderless windowed at 5120 x 1440, not exclusive fullscreen.

- [x] Check the config file. `players2/config.cfg` saves `r_mode "5120x1440"`, but the game was running in a window of 2515 x 1415, which is 16:9. `vid_width` and `vid_height` hold the real window size. Do not read `r_mode` as the size in use while windowed.
- [x] Build a mod file and an installer like World at War's. See [how the mod works](AW.md#how-the-mod-works).
- [x] Test it in the game. The player confirmed on December 24, 2026 that 5120 x 1440 is recognized and that the picture and HUD look right, with the aspect ratio on Auto. The [log](AW.md#what-the-first-run-showed) agrees.
- [ ] Ask whether the menus are readable in borderless mode. Without the mod they zoomed in too far to read.
- [ ] For the future cutscene release, not 1.0: check whether prerecorded movies stretch. Get a screenshot if they do.
- [ ] Finish the campaign with the mod installed, then mark **Full campaign** in the README and release tables.
- [ ] At the next mod file rebuild, remove "test build 1" from its log text. The build script now also keeps the local folder path out of the file. A new mod file needs a new test in the game.

**Method:** a mod file, not an EXE edit, because `s1_sp64_ship.exe` is encrypted on disk.

## Infinite Warfare

- [x] Install the game. Steam app 292730, build 2715288, finished on December 24, 2026.
- [x] Check the EXE, read only. `iw7_ship.exe` is the only game EXE in the folder. It is 48,612,264 bytes, SHA-256 `A883EE28EE9F552C63D8ED1E352F60501B2E256D8857CA178C6DD3AAE622723B`. Its code and `.rdata` look encrypted on disk and it has no plain 16:9 value, so an EXE edit is not practical.
- [ ] Get screenshots at 5120 x 1440 of the HUD, the mission selection map and a cutscene.
- [x] Build a DLL test version. The player asked for another test build on December 24, 2026, so this went ahead before the screenshots. See [experiments/IW-DLL-test](../experiments/IW-DLL-test/README.md).
- [ ] Have the player test it, first without the mod and then with it.
- [ ] Decide with the player whether it stays in scope. [Activision's policy for this game](https://support.activision.com/call-of-duty--infinite-warfare/articles/call-of-duty-infinite-warfare-security-enforcement-policy) bans changing game data in memory and does not say whether the campaign is exempt. Campaign, multiplayer and Zombies share one EXE.

**Reports conflict.** A [2016 player at 3440 x 1440](https://steamcommunity.com/app/292730/discussions/0/276237094313014839/) described a stretched HUD and cutscenes. [WSGF](https://www.wsgf.org/dr/call-duty-infinite-warfare) rates the HUD as fine but says some mission map information cannot be read. [PCGamingWiki](https://www.pcgamingwiki.com/wiki/Call_of_Duty:_Infinite_Warfare) lists Arxan anti-tamper protection, so a DLL is the likely method.

## Black Ops III

The open work is under [Black Ops III mod](#black-ops-iii-mod).

- [x] Build a DLL test version. The player approved it on December 24, 2026, before the screenshots. See [experiments/BO3-DLL-test](../experiments/BO3-DLL-test/README.md).
- [x] First test on December 25, 2026: the game crashed before the main menu with 32:9 installed, and ran normally without the mod.
- [x] Measure the unmodded game at 5120 x 1440 on December 25, 2026: one mission scene is correct; menus, icons, the main menu character and a hangar-like room are stretched to exactly twice their width. A later test showed that the room is the safehouse, `cp_sh_mobile`.
- [x] Drop the DLL build. The crash looks like the game's protection reacting. Do not work around it.
- [x] The player turned down playing it stretched or with black bars and wants a real fix. See [our own mod](#black-ops-iii-mod).

**Method of the dropped DLL build:** a DLL, not an EXE edit. The code and most of `.rdata` in `BlackOps3.exe` are encrypted on disk. Another DLL mod setup [started only about half the time](https://github.com/Callum-Bell/BO3-Mod-Check-Patch/issues/4) after an October 2026 game update, so test launches repeatedly.

**Ban risk:** the campaign, multiplayer and Zombies share one EXE, so a DLL would also load online. The player plans to block the game's internet access and play only the campaign. That protects only their own setup. Any public Black Ops III download needs a clear ban warning for everyone else.

## Modern Warfare Remastered

The player asked on December 25, 2026 to add this remaster of Call of Duty 4 if it does not support 32:9. It came out in November 2016 alongside Infinite Warfare, and on its own in 2017. **A DLL test build is ready. It has only been tested on a stand-in program and on copies, never in the real game, and there is no download.** See the [test build notes](../experiments/MWR-DLL-test/README.md).

- **32:9 support:** probably missing. In a [November 2022 Steam discussion](https://steamcommunity.com/app/393080/discussions/0/5239403117933363918/) a player said 21:9 is the widest setting. That is one report, and nobody has checked it in the game for this project.
- **21:9 support:** [PCGamingWiki](https://www.pcgamingwiki.com/wiki/Call_of_Duty:_Modern_Warfare_Remastered) lists ultrawide as working, with side bars on prerecorded cutscenes.
- **Method:** the installer adds `hid.dll` beside `h1_sp64_ship.exe` (Steam app 393080, build 4038607) and leaves the EXE original. It changes one stored 21:9 value that is probably the limit. That is inferred from the file, not proven.
- **Multiplayer:** a separate EXE in the same folder, so it would load the mod file too. Remove the mod before playing it.
- **Policy risk:** [Activision's policy for this game](https://support.activision.com/call-of-duty--modern-warfare-remastered/articles/call-of-duty-modern-warfare-remastered-security-enforcement-policy) bars software that changes game data on disk or in memory. A first offense brings a permanent online suspension and a stats reset. It does not say whether the campaign is exempt. Similar wording is why Modern Warfare (2019) was left out.

- [x] Find out whether an EXE patch or a DLL is the better method. A DLL for now, because only the running game can show whether the value is the right one.
- [x] Build a test version for the player, for the campaign only.
- [ ] Player starts the campaign **without the mod** at 5120 x 1440 on Auto, and takes screenshots of the HUD, the pause menu and a cutscene. If it already looks right, no mod is needed.
- [ ] Decide with the player whether the policy risk is acceptable before installing the mod.
- [ ] If it looks wrong, player installs **Check only** and sends the log. Try 32:9 only if the log supports it.

## Modern Warfare (2019)

Left out for now. [Activision's policy](https://support.activision.com/modern-warfare/articles/call-of-duty-modern-warfare-security-and-enforcement-policy) prohibits software that modifies game data on disk or in memory, and it gives no campaign exemption. Bans can apply across Call of Duty titles.

The reported edge distortion at 32:9 is probably normal wide field-of-view stretching. Lowering the FOV slider reduces it. This has not been checked in game.

## Modern Warfare 2 Campaign Remastered

The player asked on December 25, 2026 to add this 2020 remaster after checking it in the game. **It does not support 32:9. A DLL test build is ready. It has only been tested on a stand-in program and on copies, never in the real game, and there is no download.**

- **What the player saw:** no 32:9 choice in the aspect ratio setting, 5120 x 1440 cannot be selected, and the game shows black bars.
- **Method:** the installer adds `hid.dll` beside `MW2CR.exe` (Battle.net version 1.1.3.1279292) and leaves the EXE original. It changes one stored 21:9 value that is probably the limit. That is inferred from the file, not proven.
- **Another possible cause:** Windows display scaling. The player's display is at 125%, and this EXE does not declare that it handles scaling. Check this first, because it needs no mod.
- **Screen sizes:** the player asked for the 32:9 resolutions people commonly have, not only their own. The mod stores a ratio, so its 32:9 setting is meant for 3840 x 1080, 5120 x 1440 and 7680 x 2160. All three passed on a stand-in program only. The player can check only 5120 x 1440 in the game.
- **Source and full notes:** [MW2CR-DLL-test](../experiments/MW2CR-DLL-test/README.md). There is no download.
- **Always online:** [PCGamingWiki](https://www.pcgamingwiki.com/wiki/Call_of_Duty:_Modern_Warfare_2_Campaign_Remastered) says the game needs Battle.net and an internet connection.
- **Policy risk:** [Activision's policy](https://support.activision.com/codpolicy) covers Call of Duty games released after Modern Warfare (2019), so it covers this one. It bans unauthorized software that changes game data, and no campaign exemption was found. A permanent ban can also apply to other Call of Duty games.

- [x] Player checks the game without a mod. It does not support 32:9.
- [x] Build a test version for the player.
- [ ] Player sets the high DPI override for `MW2CR.exe` to **Application** and starts the game without the mod. If 5120 x 1440 can then be selected and the bars are gone, no mod is needed.
- [ ] Decide with the player whether the policy risk is acceptable before they use the mod.
- [ ] If the bars remain, player installs **Check only** and sends the log. Try 32:9 only if the log supports it.
- [x] Ask the player whether to publish the source. Yes, without a download.
- [ ] Before calling 3840 x 1080 or 7680 x 2160 confirmed, get a report from someone with that screen.

## Cutscenes in every game

**Saved for a future release. Do not start this until 1.0 is finished.** The player asked for it on December 24, 2026 and later that day moved it out of 1.0. See the [1.0 target](#version-10).

**Goal:** cutscenes keep their original shape instead of stretching, even if that leaves black bars at the sides. Gameplay keeps the correct aspect ratio and resolution. A 16:9 movie on a 5120 x 1440 screen would show at 2560 x 1440 with a 1280-pixel bar on each side.

- [ ] Finish 1.0 first.
- [ ] For each game, check which cutscenes stretch. Prerecorded movies and scenes the game renders live may need different handling.
- [x] Research how each game sizes its movies. Done on December 24, 2026 from game files and public sources. Nothing has been built or tested in a game.
- [ ] Black Ops: turn the white bars black. Some of its cutscenes already play at their native shape with the mod, but a couple so far have extremely bright white bars instead of black ones. The player reported this on December 25, 2026. The player does not remember which missions, so find those first. See the [Black Ops notes](BO1.md#cutscenes-notes-for-a-future-release).
- [ ] Discuss the method with the player before writing code. Do not convert the movie files in bulk.

## Black Ops III mod

**The plan since the evening of December 25, 2026:** one mod of our own that corrects the picture as the game draws it, a Direct3D 11 layer. It has to cover the mission HUD, all the menus, the main menu, the safehouse and every other stretched scene. Saves and progress have to work normally. The player wants it done now, before going on with Black Ops II, so it no longer waits for 1.0. It is in a trial stage. The 3D picture works at 32:9 in the main menu, safehouse and first mission. The crosshair is right too. Still open: the seam at the edges of the HUD, the sides of menus and cutscenes, and the pause menu. **Pick up from [BO3-RESUME.md](BO3-RESUME.md).** The [Black Ops III page](BO3.md) has the full findings and every build.

**Where it goes when it is ready:** GitHub and Nexus Mods, both with our shared installer. **Publish nothing until the player says so.** State the ban risk plainly for other players.

- [x] Take the Workshop test mod, its save folder and its installer out of the game. Copies are in `experiments/BO3-mod-test/archive`.
- [x] Build and run the first trial, picture test 1. On December 25, 2026 the game accepted it for a full session and closed normally. It was a check, not the fix.
- [x] Build and run picture test 2. On December 25, 2026 the main menu and safehouse had normal shapes and no black bars. In the safehouse, objects were missing at the sides, because the game leaves out what its own 16:9 view cannot see.
- [x] Build and run picture test 3, which needs the game's Field of View setting at 120. On December 25, 2026 the 3D picture worked in the main menu, safehouse and first mission. The player saw nothing vanish at the edges and no slowdown.
- [x] Build [picture test 4](../experiments/BO3-D3D11-test/README.md) for the side lines, the world showing beside cutscenes, floating icons and objective markers, and the crosshair.
- [x] Run picture test 4. On December 25, 2026 the full-width 3D picture and the crosshair worked.
- [ ] Read test 4's log and recordings, then correct the seam at the edges of the HUD, the sides of menus and cutscenes, and the pause menu. If the game's protection reacts, stop and do not work around it.
- [ ] Correct the menus and the main menu.
- [x] Correct the 3D picture in the safehouse without spoiling the first mission.
- [ ] Check the 3D picture in the other missions and safehouses, when aiming, and in scenes with a view of their own, which can still lose objects at the sides.
- [ ] Put floating icons and objective markers on their targets. The seam still cut off icons in picture test 4.
- [ ] Correct the rest of the mission HUD without squeezing the 3D picture behind it.
- [ ] Show video cutscenes at their normal shape. Picture test 4 has a rule for them, but it is a guess, because none has been recorded.
- [ ] Check that saves and progress work normally, then a full playthrough.
- [ ] Get the player's yes, then publish on GitHub and Nexus Mods.

**Dropped: a Steam Workshop mod made with the official Mod Tools.** It would not fix everything. Such mods also reportedly may block campaign progress, and the player does not want to risk a full playthrough on that. The Mod Tools are now used only to learn how the game works. Do not offer this route again. What it showed:

- A [test mod](../experiments/BO3-mod-test/README.md) loaded in the campaign from a plain folder on December 25, 2026, with its own save. It fixed nothing.
- Test 2 stopped with a script error when loading a mission, because our script called `PrintLn`, a developer-only function. Test 3 was never run.
- Whether campaign progress is blocked is still not confirmed. With test 1 on, the mission checkpoint saved in the mod's own folder, but the player stats file stayed almost empty: 10 bytes in use, against 26 in the normal one. No mission was finished with the mod on.
- The stretched room is the safehouse, `cp_sh_mobile`. The first mission, `cp_mi_eth_prologue`, is correct. The test read the same picture shape and field of view in both, so what makes the safehouse stretch is still unknown.
- The HUD and menus are Lua files, which the official linker refuses. Changing them would have needed L3akMod, an unofficial add-on. The player never had to decide on it.

## Rules for all of these

- Do not strip or defeat a game's protection.
- Do not name a mod file `dxgi.dll`. Other mods on the player's PC use that name. On December 24, 2026 it was in the Black Ops, Modern Warfare 2 and Infinite Warfare folders.
