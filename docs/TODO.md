# To do

Planned work agreed with the player on December 24, 2026. Advanced Warfare is released and confirmed in game, with a few checks left. The other games have no code yet. For released games, see the [next steps in the maintainer handoff](../HANDOFF.md#next-steps).

| Game | Decision | Next step |
| --- | --- | --- |
| [Advanced Warfare (2014)](#advanced-warfare) | Released | Check borderless menus and movies |
| [Infinite Warfare (2016)](#infinite-warfare) | Investigate further | Get 32:9 screenshots |
| [Black Ops III (2015)](#black-ops-iii) | On the list, campaign only | Find out what is wrong at 32:9 |
| [Modern Warfare (2019)](#modern-warfare-2019) | Left out for now | None |
| [Cutscenes in every game](#cutscenes-in-every-game) | Later | Wait until every game is confirmed working |

## Advanced Warfare

**Requirement:** the player wants borderless windowed at 5120 x 1440, not exclusive fullscreen.

- [x] Check the config file. `players2/config.cfg` saves `r_mode "5120x1440"`, but the game was running in a window of 2515 x 1415, which is 16:9. `vid_width` and `vid_height` hold the real window size. Do not read `r_mode` as the size in use while windowed.
- [x] Build a mod file and an installer like World at War's. See [how the mod works](AW.md#how-the-mod-works).
- [x] Test it in the game. The player confirmed on December 24, 2026 that 5120 x 1440 is recognized and that the picture and HUD look right, with the aspect ratio on Auto. The [log](AW.md#what-the-first-run-showed) agrees.
- [ ] Ask whether the menus are readable in borderless mode. Without the mod they zoomed in too far to read.
- [ ] Check whether prerecorded movies stretch. Get a screenshot if they do.
- [ ] Finish the campaign with the mod installed, then mark **Full campaign** in the README and release tables.
- [ ] At the next mod file rebuild, remove "test build 1" from its log text. The build script now also keeps the local folder path out of the file. A new mod file needs a new test in the game.

**Method:** a mod file, not an EXE edit, because `s1_sp64_ship.exe` is encrypted on disk.

## Infinite Warfare

- [x] Install the game. Steam app 292730, build 2715288, finished on December 24, 2026.
- [x] Check the EXE, read only. `iw7_ship.exe` is the only game EXE in the folder. It is 48,612,264 bytes, SHA-256 `A883EE28EE9F552C63D8ED1E352F60501B2E256D8857CA178C6DD3AAE622723B`. Its code and `.rdata` look encrypted on disk and it has no plain 16:9 value, so an EXE edit is not practical.
- [ ] Get screenshots at 5120 x 1440 of the HUD, the mission selection map and a cutscene.
- [ ] Decide with the player whether it is in scope.

**Reports conflict.** A [2016 player at 3440 x 1440](https://steamcommunity.com/app/292730/discussions/0/276237094313014839/) described a stretched HUD and cutscenes. [WSGF](https://www.wsgf.org/dr/call-duty-infinite-warfare) rates the HUD as fine but says some mission map information cannot be read. [PCGamingWiki](https://www.pcgamingwiki.com/wiki/Call_of_Duty:_Infinite_Warfare) lists Arxan anti-tamper protection, so a DLL is the likely method.

## Black Ops III

- [ ] Get screenshots at 5120 x 1440 of a mission with the HUD, a hub area, the pause menu and a cutscene. [PCGamingWiki](https://www.pcgamingwiki.com/wiki/Black_Ops_3) reports that the HUD, menus and hub areas stretch but missions look fine.
- [ ] Decide whether the fault can be fixed by changing a value. A HUD fix may need changes to protected code, which this project does not attempt.
- [ ] If it can be fixed, discuss the method with the player before writing code.

**Method:** a DLL, not an EXE edit. The code and most of `.rdata` in `BlackOps3.exe` are encrypted on disk. Another DLL mod setup [started only about half the time](https://github.com/Callum-Bell/BO3-Mod-Check-Patch/issues/4) after an October 2026 game update, so test launches repeatedly.

**Ban risk:** the campaign, multiplayer and Zombies share one EXE, so a DLL would also load online. The player plans to block the game's internet access and play only the campaign. That protects only their own setup. Any public Black Ops III download needs a clear ban warning for everyone else.

## Modern Warfare (2019)

Left out for now. [Activision's policy](https://support.activision.com/modern-warfare/articles/call-of-duty-modern-warfare-security-and-enforcement-policy) prohibits software that modifies game data on disk or in memory, and it gives no campaign exemption. Bans can apply across Call of Duty titles.

The reported edge distortion at 32:9 is probably normal wide field-of-view stretching. Lowering the FOV slider reduces it. This has not been checked in game.

## Cutscenes in every game

**Do not start this until every game is confirmed working.** The player asked for it on December 24, 2026.

**Goal:** cutscenes keep their original shape instead of stretching, even if that leaves black bars at the sides. Gameplay keeps the correct aspect ratio and resolution. A 16:9 movie on a 5120 x 1440 screen would show at 2560 x 1440 with a 1280-pixel bar on each side.

- [ ] Confirm the remaining games. Black Ops and Black Ops II are still experimental.
- [ ] For each game, check which cutscenes stretch. Prerecorded movies and scenes the game renders live may need different handling.
- [ ] Find how each game sizes its movies, then discuss the method with the player before writing code. Do not convert the movie files in bulk.

## Rules for all of these

- Do not strip or defeat a game's protection.
- Do not name a mod file `dxgi.dll`. Other mods on the player's PC already use that name in the Advanced Warfare, Black Ops III and Infinite Warfare folders.
