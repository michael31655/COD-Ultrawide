# To do

Work agreed with the player, last checked on December 25, 2026.

**Next:** the player is playing Black Ops now, with the released mod. They finished the Modern Warfare 3 campaign without issues on December 24, 2026. The Black Ops II and Black Ops III tests are no longer on hold and can go ahead when the player wants to play them. For the other released games, see the [next steps in the maintainer handoff](../HANDOFF.md#next-steps).

| Game | Decision | Next step |
| --- | --- | --- |
| [Call of Duty (2003)](#first-three-games) | Test build 2 ready, not yet run in game | Player tests build 2 |
| [Call of Duty: United Offensive (2004)](#first-three-games) | Test build 2 ready, not yet run in game | Player tests build 2 |
| [Call of Duty 2 (2005)](#first-three-games) | Test build 2 ready, not yet run in game | Player tests build 2 |
| [Black Ops (2010)](#black-ops) | Released with the mod file | **Now:** full playthrough |
| [Modern Warfare 3 (2011)](#modern-warfare-3) | Released. Full campaign completed | None |
| [Black Ops II (2012)](#black-ops-ii) | Experimental. DLL version in testing | Player tests the DLL build |
| [Advanced Warfare (2014)](#advanced-warfare) | Released | Check borderless menus |
| [Black Ops III (2015)](#black-ops-iii) | DLL version in testing, campaign only | Player tests the game without the mod, then with it |
| [Infinite Warfare (2016)](#infinite-warfare) | DLL version in testing | Player tests the game without the mod, then with it |
| [Modern Warfare Remastered (2017)](#modern-warfare-remastered) | Test build ready, not yet run in game | Player tries the game without the mod |
| [Modern Warfare (2019)](#modern-warfare-2019) | Left out for now | None |
| [Modern Warfare 2 Campaign Remastered (2020)](#modern-warfare-2-campaign-remastered) | Test build ready, not yet run in game | Player tries the high DPI override, then the test build |
| [Cutscenes in every game](#cutscenes-in-every-game) | Future release, not 1.0 | Wait until 1.0 is finished |
| [Black Ops III Workshop mod](#black-ops-iii-workshop-mod) | Idea to revisit after 1.0 | Wait until 1.0 is finished |

## Version 1.0

**Target:** each game runs at the right aspect ratio and its HUD works correctly. The player set this on December 24, 2026. The work goes one game at a time, and 1.0 is still in progress even though a v1.0.0 release page already exists.

**The first three games are in 1.0:** the player decided on December 25, 2026 that Call of Duty (2003), United Offensive and Call of Duty 2 are part of it. They still need their [in-game tests](#first-three-games), so nothing about their status or downloads has changed.

**Not in 1.0:** [cutscene fixes](#cutscenes-in-every-game). A stretched or cropped cutscene does not hold up 1.0. Note it for the later release and move on.

- [ ] Confirm the ratio and HUD in the games not yet confirmed: Call of Duty (2003), United Offensive, Call of Duty 2, Black Ops II, Black Ops III and Infinite Warfare.
- [x] Confirm how the Black Ops HUD looks with the mod file. The player reported on December 25, 2026 that the whole HUD works well so far. The playthrough is still in progress.
- [ ] Check the HUD again in Call of Duty 4, World at War and Ghosts. The player does not recall any HUD issues in them and will check during full playthroughs at some point.

## First three games

The player asked on December 25, 2026 to add Call of Duty (2003), United Offensive (2004) and Call of Duty 2 (2005). They are installed on the player's PC. **The first tests found problems, and each game now has test build 2 in its folder. Build 2 has not been run in a game, and there is no download.** All three are part of [version 1.0](#version-10).

| Game | Single-player EXE | Steam app / build | DLL files the test build edits | Installer |
| --- | --- | --- | --- | --- |
| Call of Duty (2003) | `CoDSP.exe` | 2620 / 60145 | `cgamex86.dll`, `uix86.dll` | `COD1-test-installer.exe`, `5780DC82...` |
| United Offensive (2004) | `CoDUOSP.exe`, in the same folder as Call of Duty | 2640 / 1024 | `uo_cgamex86.dll`, `uo_uix86.dll` | `UO-test-installer.exe`, `792499CD...` |
| Call of Duty 2 (2005) | `CoD2SP_s.exe` | 2630 / 76657 | `gfx_d3d_x86_s.dll` | `COD2-test-installer.exe`, `3D5FA1E1...` |

**First test, December 25, 2026:**

| Game | What the player reported | What the files and logs showed |
| --- | --- | --- |
| Call of Duty (2003) | They could not select their native resolution, 5120 x 1440 | Build 1 was installed and the game started normally, but without the Steam launch options it needed. The menu lists only 4:3 sizes |
| United Offensive | The same problems as Call of Duty (2003) | Build 1 was never installed. The unmodified game does not list 5120 x 1440 |
| Call of Duty 2 | The game crashes when they apply 5120 x 1440 | Build 1 was never installed. The unmodified game crashes when it changes resolution |

**About test build 2:**

- **Method:** each installer edits the game's own unpacked DLL files and a few lines of its settings, and saves backups first. It adds no DLL and does not change the EXE. The three EXEs are packed and contain a Steam ownership check, so the project leaves them alone.
- **Resolution:** the builds set 5120 x 1440 themselves. No Steam launch options are needed. Clear any left from build 1.
- **Call of Duty (2003) and United Offensive:** the edit corrects the view, HUD and menus, and adds the installed size to the Video Mode list. If Windows display scaling is above 100%, the installer also turns it off for that EXE. Subtitles and game messages may stay stretched, because the EXE draws them. Intro movies may stay black.
- **Call of Duty 2:** the edit changes the 16:9 ratio and the model detail distance. It also moves the address where the DLL loads, which should stop the crash. That the edit corrects the HUD is inferred, not proven.
- **Source and full notes:** [Call of Duty (2003)](../experiments/COD1-test/README.md), [United Offensive](../experiments/UO-test/README.md) and [Call of Duty 2](../experiments/COD2-test/README.md).

- [x] Build a first test version of each for the player. All three edit the game's own DLL files.
- [x] Player tries each game. All three had problems with 5120 x 1440.
- [x] Find out why 5120 x 1440 cannot be selected in the first two games, and why Call of Duty 2 crashes.
- [x] Research whether editing the game DLLs is the right approach. Yes for now, together with the settings. A separate mod is the fallback, for example if the player wants subtitles and movies fixed too. Do not work around the games' protection.
- [x] Make new test builds for the player.
- [ ] Player tests build 2 of each game: the menu fits the screen, the compass is round and nothing looks stretched. In Call of Duty 2, change a video setting last, after saving.
- [x] Publish the source. The player asked for it on December 25, 2026. The installers are not downloads.
- [ ] Decide with the player whether these games are part of 1.0.

## Modern Warfare 3

- [x] Player finishes the campaign with the current patcher installed. They reported on December 24, 2026 that it went from start to finish without issues.
- [x] Mark **Full campaign Tested** in the README and release tables.

## Full playthroughs still to come

The player plans to play these from start to finish at some point. The logged runs so far are short, 7 minutes at most. Mark **Full campaign Tested** for each one they finish without issues.

- [ ] Call of Duty 4. It is not installed on the player's PC, so it has to be reinstalled first.
- [ ] World at War. It was not installed on December 25, 2026, so reinstall it and click **Install mod** again.
- [ ] Ghosts.

Call of Duty 4 and Ghosts keep the EXE patch. See [EXE patch or DLL](../HANDOFF.md#exe-patch-or-dll).

## Black Ops

The mod file version replaced the EXE patch as the download on December 24, 2026, at the player's request. See the [Black Ops handoff](BO1.md).

- [x] Test the HUD margin as an EXE edit. The HUD looked better, but the game closed itself when the player died. That build is retired.
- [x] Build a version that changes stored numbers only.
- [x] Player tests a death with it. The game kept running in the same place, and the log shows the ratio and HUD margin were applied.
- [x] Publish it in place of the EXE patch.
- [ ] Player finishes the campaign with the mod installed, then mark **Full campaign Tested** in the README and release tables. The playthrough is in progress.
- [ ] Along the way, note deaths, level changes and a switch between fullscreen and windowed.
- [x] Ask how the HUD looks. The player said on December 25, 2026 that the whole HUD works well so far.
- [x] Off-center pop-up text. The player reported on December 25, 2026 that it is fixed with the released mod.

## Black Ops II

- [x] Build a DLL version that leaves `t6sp.exe` original. See [experiments/BO2-DLL-test](../experiments/BO2-DLL-test/README.md).
- [ ] Player tests `BO2-DLL-test-installer.exe`. Check that the game starts and stays open, then the picture, HUD, menus and a cutscene.
- [ ] If the HUD is wrong, use the log from that run to look for a fix that only changes stored numbers.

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

- [ ] Get screenshots at 5120 x 1440 of a mission with the HUD, a hub area, the pause menu and a cutscene. [PCGamingWiki](https://www.pcgamingwiki.com/wiki/Black_Ops_3) reports that the HUD, menus and hub areas stretch but missions look fine.
- [ ] Decide whether the fault can be fixed by changing a value. A HUD fix may need changes to protected code, which this project does not attempt.
- [x] Build a DLL test version. The player approved it on December 24, 2026, before the screenshots. See [experiments/BO3-DLL-test](../experiments/BO3-DLL-test/README.md).
- [ ] Have the player test it: without the mod, then **Check only**, then 32:9.

**Method:** a DLL, not an EXE edit. The code and most of `.rdata` in `BlackOps3.exe` are encrypted on disk. Another DLL mod setup [started only about half the time](https://github.com/Callum-Bell/BO3-Mod-Check-Patch/issues/4) after an October 2026 game update, so test launches repeatedly.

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

## Black Ops III Workshop mod

**An idea to revisit after 1.0. Do not start it before then.** The player asked about a Steam Workshop version on December 25, 2026 and chose to note it for later.

- **Uploading the current DLL would not avoid the ban risk.** [Activision's Black Ops III policy](https://support.activision.com/call-of-duty--black-ops-iii/articles/call-of-duty-black-ops-iii-security-enforcement-policy) covers software that changes game data on disk or in memory. No exception for the Workshop was found.
- **A mod made with the official Mod Tools** should be much safer, but it would be a new mod from scratch. Whether such mods load in the campaign is not confirmed. Nothing found shows that they can change the aspect ratio, so a HUD fix looks more likely than a picture fix.

- [ ] Finish 1.0 first.
- [ ] See how the campaign looks without any mod.
- [ ] Check whether a Workshop HUD mod works in the campaign.

## Rules for all of these

- Do not strip or defeat a game's protection.
- Do not name a mod file `dxgi.dll`. Other mods on the player's PC use that name. On December 24, 2026 it was in the Black Ops, Modern Warfare 2 and Infinite Warfare folders.
