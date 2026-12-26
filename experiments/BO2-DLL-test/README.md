# Black Ops II (2012) campaign DLL test build

**Test build 2 is confirmed in a short in-game test at 5120 x 1440.** On December 25, 2026 the player reported that it works in game, that loading a save works, and that the game reloaded the checkpoint after a death without a crash. The player also said the HUD and menus look good. The log shows test build 2, the ratio set 0.2 seconds after the start and a 5120 x 1440 picture. The installer is `BO2-Ultrawide-patcher.exe` on the project's [releases page](https://github.com/michael31655/COD-Ultrawide/releases). It is not built by the project's `build.ps1`.

**Test build 4 works in the game (December 25, 2026).** The player said "cutscenes are fixed and playing in their original aspect ratio". The log of that run, in `archive/build4`, shows three movies found and moved to the center, and the new place still there 1, 3.5 and 6 seconds later. Not seen in that log yet: a mission title with build 4, and a movie inside a mission. The build keeps movies whole and corrects the mission title at the bottom left. It is the released version since that evening. Test build 2, released before it, is kept in `archive/build2` with the log of the first long session.

**Test build 3 in game, December 25, 2026:** the player said the mission title "appears to be fixed" and the movies were still cropped. Why, and what build 4 changes:

- **Movies:** a public copy of the script shows the number 0.56, but the game uses 0.5625 (9/16). At 32:9 the movie's top is -360, not -356.8, so the mod did not recognize it. This came from a read-only copy of the running game's data, where the closed movie element still held -360, 360 and -720 to 2160 pixels.
- **`r_loadingScreen`:** its record does not point at the name in the EXE, so the mod never found it. Build 4 looks for its number `0x752B8F54` (the game's name hash: start 5381, times 33, plus each lowercase letter).
- **Title:** each strip keeps two saved states at `+0xE8` and `+0xEC` while it moves, and the game rebuilds the strip from them. Build 4 corrects those too. The strips' numbers sit where build 3 found them.
- **Mission movies:** the same data shows script HUD elements with x and y as decimals and the size in one number, width plus 65536 x height. That is one of the two forms the mod looks for. No mission movie has been seen yet.
- Closed elements keep their old numbers but have no parent. Build 4 leaves them alone.

## Test builds 3 and 4: movies and mission title (December 25, 2026)

The player's screenshots at 5120 x 1440 showed two faults. Both come from the game's own scripts, which handle a very wide screen badly. The addresses and layouts below come from the test build 2 log and from public dumps of the scripts. The game's code and data files were not opened.

| Fault | Cause | What the mod does |
|---|---|---|
| Movies before and between missions lose a quarter at the top and a quarter at the bottom | The `Briefing` menu keeps the full width and makes the movie taller than the screen: top = (720 - 720 x ratio x 0.5625) / 2 | Finds the screen element with exactly these numbers and gives it a centered 1280 x 720 place instead |
| Movies inside a mission should be cut the same way (from the scripts, not seen yet) | `create_movie_hud` uses a HUD element of 640 x (480 x ratio x 0.5625) | Finds that element while `r_loadingScreen` is 1 and gives it 16:9 in the center |
| The mission title shows sliced, narrow letters | `TitleCard` shrinks its hidden text picture above a ratio of 2, and its strips then read the wrong height | Scales the height values in each strip by ratio / 2 and widens the strip |

- **Safety:** all of these are the game's own writable numbers. Each is changed only when a whole group of numbers matches the scripts' formula. At 16:9 nothing matches. No code is changed.
- **Layout used:** elements of `0x148` bytes from `0x03077B18`. `+0x10` hidden picture number, `+0x14` to `+0x20` left, top, right, bottom, `+0xC8` parent, `+0xD0` next, `+0xD4` first child, `+0x110` to `+0x11C` the same place in pixels.
- **Guesses only a run can settle:** whether mission movies are corrected. The log has a copy of each element before, after and a few seconds later. It also describes a movie or title that was open but not recognized.
- **Movies already placed right by the scripts:** the Strike Force start-up movie and the picture box in the HUD.

**Crosshair shaking on the river barge:** no cause proven. The mod does nothing with aiming, and its log was idle at that moment. The best guess is the game's own jitter at high frame rates on something that moves. The player plays at about 120 frames per second, agreed with that guess and asked to leave it. If it comes up again, compare at a limit of 60 frames per second with **Sync Every Frame** off, then without the mod.

**ReShade:** the `dxgi.dll` in the player's game folder is the 32-bit version, and `ReShade.log` shows it loading in this game at 9:45 PM on December 25, 2026, together with the mod.

## Why a DLL

`t6sp.exe` has the same Steam layout as World at War: it starts in `.bind` and its code is encrypted on disk. World at War refused an edited EXE, and its replacement `faultrep.dll` was confirmed in game. This build uses the same method. No game code is changed, in the file or in memory, and `t6sp.exe` stays original.

If the game rejects the DLL or closes itself, stop there. Do not look for ways around the copy protection. The EXE's debug path contains `codSteam_CEG_bin`, so it may have the same kind of checks as Black Ops.

## What it does

| Part | Detail |
|---|---|
| File | `faultrep.dll`, 32-bit, beside `t6sp.exe`. The game imports only `ReportFault` from it. `d3d11.dll` and `dxgi.dll` stay free for ReShade. |
| Passed on | `ReportFault` and `ReportCoreHang`, to the copy in Windows. Parts of Windows import the second one. |
| Change, ratio | One float at VA `0xB26A60` (file `0x724C60`), 16:9 to the chosen ratio. It is the only 16:9 value in the readable data, next to 16:10 and 4:3. The page is made read-only again. |
| Timing | After Steam's startup has replaced the first, middle and last code bytes. In the stand-in the write follows within about a millisecond. |
| Check | Base address, time stamp and image size of Steam build 26246181. Any other EXE, including multiplayer and Zombies, is left alone. |
| Log | `COD-Ultrawide-BO2.log` in the game folder, overwritten at each start. If that file is still held by an earlier process, the name gets the process number. |

In Black Ops the matching value is read when the renderer starts and on a video restart, and Auto uses it for every ratio wider than 16:10. Black Ops II works the same way as far as its log shows: the game takes over the ratio and holds no 16:9 value afterwards.

## Copy protection risk (reviewed December 25, 2026)

- **What crashed Black Ops:** a HUD fix that changed program code. Loading a save after a death ran a check that covers that code.
- **What test build 2 does:** it writes to the game's memory in one place, once: the 4 bytes of the ratio. Test build 3 also changes numbers in the game's ordinary writable data, which the game itself changes all the time. The compiled DLL has a single instruction that writes there, and the stand-in confirms that code and all other data stay the same.
- **Closest evidence:** the released Black Ops mod changes the same kind of number in read-only data, in the same way. It has been through a death, many mission loads and a session of 4 hours 34 minutes.
- **In game, December 25, 2026:** loading a save and dying both went fine. Whether Black Ops II ever checks the area that holds its ratio cannot be seen on disk.

## Not known yet

- Whether the whole campaign runs without problems.
- Whether movies inside a mission are right in test build 4, and whether the mission title still looks right with it.
- Whether **Windowed (Fullscreen)** needs its own check. In the logged session the game saw the full 5120 x 1440.

## Reading the log of test build 2

1. `Ratio set.` and `16:9 already copied into game data: 0` mean the write came early enough, as far as can be seen.
2. `code references to the ratio` should be at least 1.
3. Each settled window size lists the size, the style, where the game keeps its size and ratio, and its display and safe area settings. The same list is written again after about 45 seconds and 3, 8, 15 and 25 minutes, because the game places its HUD again when a mission loads. These places are the starting point for a HUD fix that only changes stored numbers.
4. The last line is `The game closed.` with the time, unless Windows ended the process. That line also appears when the copy protection closes the game, so always compare with the exit code in Steam's `logs/gameprocess_log.txt`. `0x8000DEAD` was the copy protection in Black Ops.

Test build 1 listed only eight places, once, shortly after the window opened. That could have missed the HUD in a mission. Test build 2 changes the log only.

## Online modes

Multiplayer and Zombies are separate Steam apps, 202990 and 212910, that install into the same folder. Neither is installed on the player's PC. `faultrep.dll` would probably load there too. It does nothing in them, but an unknown DLL in an online game with anti-cheat still carries a ban risk. Remove the mod before playing them.

## Files

- `mod/`: DLL source and build script. Uses MSYS2 `mingw64` GCC with `-m32`. Repeat builds are identical.
- `BO2-DLL-test.cs`, `build.ps1`: the installer. It uses a generated copy of `shared/Menu.cs`. The shared file is unchanged.
- `test/run.ps1 -Stock <original EXE>`: runs the DLL in a stand-in program with the game's memory layout. None of the game's or Steam's code runs. `-Timeout` adds the two-minute case.
- `test/installer.ps1 -Stock <original EXE>`: tests the installer on copies. No window is shown.
