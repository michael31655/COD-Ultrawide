# Black Ops II (2012) campaign mod

**Build 4 is the released version. Build 5 waits for a look in the game.** Build 4 is `BO2-Ultrawide-patcher.exe` on the project's [releases page](https://github.com/michael31655/COD-Ultrawide/releases). It is confirmed in game at 5120 x 1440. For the current state and what is still open, see the [game page](../../docs/BO2.md). It is not built by the project's `build.ps1`.

## Every test build

| Build | Result |
|---|---|
| 1 | Never played. It logged only eight places, once, which could have missed the HUD in a mission. |
| 2 | **Confirmed on December 25, 2026.** Loading a save works, the checkpoint reloads after a death without a crash, and the HUD and menus look good. The log shows the ratio set 0.2 seconds after the start and a 5120 x 1440 picture. In the campaign the player then found cropped movies, a broken mission title and a shaking crosshair. |
| 3 | The mission title "appears to be fixed". The movies were still cropped, because the mod looked for a slightly wrong size. |
| 4 | **Released.** "Cutscenes are fixed and playing in their original aspect ratio." The log shows three movies found and moved to the center, and the new place still there 1, 3.5 and 6 seconds later. Not in that log: a mission title, and a movie inside a mission. |
| 5 | Patcher 1.1, December 28, 2026. Not seen in the game. Black sides for the start screen and movies, visor to the edges, credits in 16:9, skip line inside the picture, movies of the ending found again every quarter second. |

Builds and logs are in `archive` on the player's PC. Build 2 was SHA-256 `E4FB3927...`, build 4 is `46498A64...`, build 5 is `0FF977B7...` with DLL `126F867D...`. The 49 installer checks on copies are recorded for build 2.

## Why a DLL

`t6sp.exe` has the same Steam layout as World at War: it starts in `.bind` and its code is encrypted on disk. World at War refused an edited EXE, and its replacement `faultrep.dll` was confirmed in game. This build uses the same method. No game code is changed, in the file or in memory, and `t6sp.exe` stays original.

If the game rejects the DLL or closes itself, stop there. Do not look for ways around the copy protection. The EXE's debug path contains `codSteam_CEG_bin`, so it may have the same kind of checks as Black Ops.

## What it does

| Part | Detail |
|---|---|
| File | `faultrep.dll`, 32-bit, beside `t6sp.exe`. The game imports only `ReportFault` from it. `d3d11.dll` and `dxgi.dll` stay free for ReShade. |
| Passed on | `ReportFault` and `ReportCoreHang`, to the copy in Windows. Parts of Windows import the second one. |
| Change, ratio | One float at VA `0xB26A60` (file `0x724C60`), 16:9 to the chosen ratio. It is the only 16:9 value in the readable data, next to 16:10 and 4:3. The page is made read-only again. |
| Timing | After Steam's startup has replaced the first, middle and last code bytes. In the game it was set 0.2 seconds after the start. |
| Change, movies and title | Places in the game's own writable data, see [below](#movies-and-mission-title). |
| Check | Base address, time stamp and image size of Steam build 26246181. Any other EXE, including multiplayer and Zombies, is left alone. |
| Log | `COD-Ultrawide-BO2.log` in the game folder, overwritten at each start. If that file is still held by an earlier process, the name gets the process number. |

In Black Ops the matching value is read when the renderer starts and on a video restart, and Auto uses it for every ratio wider than 16:10. Black Ops II works the same way as far as its log shows: the game takes over the ratio and holds no 16:9 value afterwards.

## Movies and mission title

The player's screenshots at 5120 x 1440 showed two faults. Both come from the game's own scripts, which handle a very wide screen badly. Test build 3 was the first to change them, and test build 4 corrected it. The addresses and layouts below come from the test build 2 log and from public dumps of the scripts. The game's code and data files were not opened.

| Fault | Cause | What the mod does |
|---|---|---|
| Movies before and between missions lose a quarter at the top and a quarter at the bottom | The `Briefing` menu keeps the full width and makes the movie taller than the screen: top = (720 - 720 x ratio x 0.5625) / 2 | Finds the screen element with exactly these numbers and gives it a centered 1280 x 720 place instead |
| Movies inside a mission should be cut the same way (from the scripts, not seen yet) | `create_movie_hud` uses a HUD element of 640 x (480 x ratio x 0.5625) | Finds that element while `r_loadingScreen` is 1 and gives it 16:9 in the center |
| The mission title shows sliced, narrow letters | `TitleCard` shrinks its hidden text picture above a ratio of 2, and its strips then read the wrong height | Scales the height values in each strip by ratio / 2 and widens the strip |

- **Safety:** all of these are the game's own writable numbers. Each is changed only when a whole group of numbers matches the scripts' formula. At 16:9 nothing matches. No code is changed.
- **Layout used:** elements of `0x148` bytes from `0x03077B18`. `+0x10` hidden picture number, `+0x14` to `+0x20` left, top, right, bottom, `+0xC8` parent, `+0xD0` next, `+0xD4` first child, `+0x110` to `+0x11C` the same place in pixels.
- **Guesses only a run can settle:** whether mission movies are corrected. The log has a copy of each element before, after and a few seconds later. It also describes a movie or title that was open but not recognized.
- **Movies already placed right by the scripts:** the Strike Force start-up movie and the picture box in the HUD.
- **Movie size:** a public copy of the script shows the number 0.56, but the game uses 0.5625 (9/16). At 32:9 the movie's top is -360, not -356.8, so build 3 did not recognize it. This came from a read-only copy of the running game's data, where the closed movie element still held -360, 360 and -720 to 2160 pixels.
- **`r_loadingScreen`:** its record does not point at the name in the EXE, so build 3 never found it. Build 4 looks for its number `0x752B8F54` (the game's name hash: start 5381, times 33, plus each lowercase letter).
- **Title strips:** each strip keeps two saved states at `+0xE8` and `+0xEC` while it moves, and the game rebuilds the strip from them. Build 4 corrects those too.
- **Mission movies:** script HUD elements hold x and y as decimals and the size in one number, width plus 65536 x height. That is one of the two forms the mod looks for. No mission movie has been seen yet.
- **Closed elements** keep their old numbers but have no parent. The mod leaves them alone.

## Black sides, visor and credits (build 5)

The menu and HUD scripts are public as text dumps ([t6-lua-dumps](https://github.com/Gustavo10Destroyer/t6-lua-dumps), [COD-GSC-Source](https://github.com/SyndiShanX/COD-GSC-Source)). They were read to find names and numbers. None of their code is in this project.

- **Black sides, [screen.h](mod/screen.h):** the mod looks through the game's data for the address of its Direct3D 11 swap chain and asks the object what it is. That object gets a private copy of its function table with only `Present` replaced. Before a frame is shown, `ClearView` paints both sides black. The game's code, Windows' files and the table that ReShade and the Steam overlay share stay as they are. If the address is not found within 40 tries, nothing is painted and the log says so.
- **When:** the start screen (its fog pictures are 2880 wide), a movie between missions that is not hidden, or a movie inside a mission. Strike Force hides that movie and shows its own wide screen, so nothing is painted there.
- **Visor:** elements from -660 to 660 at the top (-20 to 159) and bottom (-159 to 20) get the full width. The sweeping honeycomb `visor_hexagon` and the glow `hud_sam_glow` of the SAM turret and the spider robot have the same fault and are recognized by name.
- **Credits:** the last part of the HUD next to its black background, only while `r_loadingScreen` is 1.
- **Other parts of an element:** `+0x00` material, whose first number points to its name. `+0x48` to `+0x54` red, green, blue and alpha. `+0xE0` the function that draws it, `0x00847AC0` for a picture.
- **Left alone:** the F-35 honeycomb and frame lines are also made for 1280, but only the honeycomb is widened.
- **ReShade:** tested in the stand-in with a copy of the player's ReShade 6.9.1. The sides are painted before ReShade's effects.

## Copy protection risk (reviewed December 25, 2026)

- **What crashed Black Ops:** a HUD fix that changed program code. Loading a save after a death ran a check that covers that code.
- **What this mod does:** it changes the 4 bytes of the ratio, once. Since test build 3 it also changes numbers in the game's ordinary writable data, which the game itself changes all the time. The stand-in confirms that code and all other data stay the same.
- **Closest evidence:** the released Black Ops mod changes the same kind of number in read-only data, in the same way. It has been through a death, many mission loads and a session of 4 hours 34 minutes.
- **In game, December 25, 2026:** loading a save and dying both went fine. Whether Black Ops II ever checks the area that holds its ratio cannot be seen on disk.

## Reading the log

1. `Ratio set.` and `16:9 already copied into game data: 0` mean the write came early enough, as far as can be seen.
2. `code references to the ratio` should be at least 1.
3. Each settled window size lists the size, the style, where the game keeps its size and ratio, and its display and safe area settings. The same list is written again after about 45 seconds and 3, 8, 15 and 25 minutes, because the game places its HUD again when a mission loads.
4. Movies and mission titles have a copy of their numbers before, after and a few seconds later. A movie or title that was open but not recognized is described too.
5. The last line is `The game closed.` with the time, unless Windows ended the process. That line also appears when the copy protection closes the game, so always compare with the exit code in Steam's `logs/gameprocess_log.txt`. `0x8000DEAD` was the copy protection in Black Ops.

## Online modes

Multiplayer and Zombies are separate Steam apps, 202990 and 212910, that install into the same folder. Neither is installed on the player's PC. `faultrep.dll` would probably load there too. It does nothing in them, but an unknown DLL in an online game with anti-cheat still carries a ban risk. Remove the mod before playing them.

## Crosshair shaking and ReShade

**Crosshair shaking on the river barge:** no cause proven. The mod does nothing with aiming, and its log was idle at that moment. The best guess is the game's own jitter at high frame rates on something that moves. The player plays at about 120 frames per second, agreed with that guess and asked to leave it. Do not raise it again. If the player does, compare at a limit of 60 frames per second with **Sync Every Frame** off, then without the mod.

**ReShade:** the `dxgi.dll` in the player's game folder is the 32-bit version, and `ReShade.log` shows it loading in this game at 9:45 PM on December 25, 2026, together with the mod.

## Files

- `mod/`: DLL source and build script. Uses MSYS2 `mingw64` GCC with `-m32`. Repeat builds are identical.
- `BO2-Ultrawide.cs`, `build.ps1`: the installer. It uses a generated copy of `shared/Menu.cs` in its Black Ops form. The shared file is unchanged.
- `test/run.ps1 -Stock <original EXE>`: runs the DLL in a stand-in program with the game's memory layout. None of the game's or Steam's code runs. `-Timeout` adds the two-minute case, `-ReShade <dxgi.dll>` one with ReShade, `-Only <case>` runs one. A real Direct3D 11 screen on a hidden window is read back to check the black sides.
- `test/installer.ps1 -Stock <original EXE>`: tests the installer on copies. No window is shown.
