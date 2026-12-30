# BO2: Black Ops II (2012)

Builds, hashes and what the player confirmed: `docs/TODO.md`. Evidence words (SEEN, TESTED, CODE, GUESS): `AGENTS.md`.

## Identity
- EXE `t6sp.exe`, Steam app 202970, build 26246181, 11,127,288 bytes, 32-bit, base `0x400000`, stamp `0x6ADF0AE4`, image `0x3D50000`.
- Stock SHA-256 `6ECB35C2EBA856A63F70F2DB110A42F0BCCAF3B87A7A5FFF6AC39628321B9858`.
- Mod: `faultrep.dll` beside the EXE. The EXE stays original, no backup. Log `COD-Ultrawide-BO2.log`, overwritten each start (process number in the name if an earlier process still holds it).
- Multiplayer (app 202990, `t6mp.exe`) and Zombies (212910, `t6zm.exe`) install into the same folder. Not on the player's PC. The DLL would probably load there and do nothing, but an unknown DLL online is a ban risk: remove it first.
- The player's ReShade 6.9.1 is the 32-bit `dxgi.dll` in the same folder and loads together with the mod.
- The mod file reports 1.2 / build 6 while the installer has a higher number: only the installer was renumbered.

## Method
- Code is encrypted on disk (`.bind`, same Steam layout as World at War, whose edited EXE Steam refused; debug path has `codSteam_CEG_bin`, so it may have the same kind of code checks as Black Ops, GUESS). World at War's replacement `faultrep.dll` was confirmed in game; same method here. The DLL changes stored numbers, never code.
- Why this DLL: `t6sp.exe` imports only `ReportFault` from `faultrep.dll`; `d3d11.dll` and `dxgi.dll` stay free for ReShade. `ReportFault` and `ReportCoreHang` are passed to the Windows copy (parts of Windows import the second).
- Ratio: one float at VA `0xB26A60` (file `0x724C60`, `.rdata`), stock `39 8E E3 3F`, 32:9 `39 8E 63 40`. The only 16:9 value in the readable data (the code is encrypted); 16:10 and 4:3 follow it. Written after Steam's startup has replaced the first, middle and last code bytes (0.2 s after start in the game), then the page is read-only again.
- The game takes the ratio over soon after unpacking and keeps no 16:9 value (log). Black Ops reads its value at renderer start and on video restart, and Auto uses it above 16:10.
- Everything else is numbers in the game's own writable data, changed only when a whole group matches the scripts' formula. At 16:9 nothing matches.
- Black sides: a private copy of the swap chain's function table with only `Present` replaced; `ClearView` paints both sides before ReShade's effects (TESTED in the stand-in with a copy of the player's ReShade). Address not found in 40 tries: nothing painted, the log says so.
- Names and numbers come from public text dumps of the scripts ([t6-lua-dumps](https://github.com/Gustavo10Destroyer/t6-lua-dumps), [COD-GSC-Source](https://github.com/SyndiShanX/COD-GSC-Source)). None of their code is in this project. The game's own code and data files were not opened, and a dump can differ from the game (see Movie size under Never).

| Fault | Cause in the game's scripts | What the mod does | State |
| --- | --- | --- | --- |
| Movies before and between missions lose a quarter at top and bottom | `Briefing` keeps full width and makes the movie taller: top = (720 - 720 x ratio x 0.5625) / 2 | Centered 1280 x 720 place | SEEN right 2026-12-25 |
| Movies inside a mission would be cut the same way (CODE) | `create_movie_hud`: 640 x (480 x ratio x 0.5625) | Same, while `r_loadingScreen` is 1 | Log 2026-12-26: two found and set to x 160, width 320. Look not reported |
| Mission title (bottom left) in sliced, narrow letters | `TitleCard` shrinks its hidden text picture above ratio 2, its strips then read the wrong height | Scales strip heights by ratio / 2, widens the strip | "appears to be fixed" (build 3), nothing since |
| BO2-1 to BO2-4 | See Open issues | Build 5 and later | See Open issues |

SEEN 2026-12-25 at 5120 x 1440 (all pixel numbers here are for that size): saves load, checkpoint after a death loads, HUD and menus good, cutscenes between missions in their original ratio. Full campaign finished 2026-12-27 with build 4 ("excellent"); it found BO2-1 to BO2-4, nothing stops progress. Quit fix (`docs/SHARED-CODE.md`): one start and quit, exit code 0.

## Never
- Do not edit `t6sp.exe`: Steam is likely to refuse it, as with World at War. An old EXE patcher with the same file name (`CAEEA585...`) did, was never tested in the game, left the release page 2026-12-25. Do not use or offer it. Its source is `experiments/BO2-EXE-patcher`; `build.ps1 -Game BO2` builds the mod installer, not that.
- Do not change code in memory: a HUD fix that changed code crashed Black Ops, because loading a save after a death runs a check that covers that code. Changing the ratio in read-only data is the same kind of change as the Black Ops mod's, which survived a death, many loads and 4 h 34 min. The HUD numbers are in ordinary writable data that the game itself changes all the time. Whether this game ever checks that area cannot be seen on disk.
- If the game refuses the DLL or closes itself: stop, do not work around the protection.
- Leave the binary profiles, `t6mp.exe` and `t6zm.exe` alone.
- Never change the shared swap chain table: ReShade and the Steam overlay use it.
- Do not raise the crosshair shaking on the river barge again: player's decision. The mod does nothing with aiming and its log was idle then. GUESS: the game's own jitter at about 120 fps on something moving. If the player raises it: 60 fps limit with **Sync Every Frame** off, then without the mod.
- Movie size: the public script dump says 0.56, the game uses 0.5625. With 0.56 build 3 looked for -356.8 instead of -360 and missed every movie. Found by reading the running game's memory: closed elements keep their last numbers (-360, 360, -720 to 2160 px).

## Open issues
Player's screenshots: Steam folder of app 202970, named by date and time. An item leaves only when the player has seen the fix. All fixes are in the released file since build 5. BO2-2 to BO2-4 are TESTED in the stand-in only, not SEEN.

| Id | Symptom | Cause and fix | Confirms it |
| --- | --- | --- | --- |
| BO2-1 | "Press start": 16:9 picture, loaded level at the sides (`20261226173831`) | `LockOutMenu` uses fixed 1280 x 720 pictures. Sides painted black while open | **Closed**, SEEN 2026-12-29 |
| BO2-2 | Tinted box in the middle 2560 px, modern-day missions only (`20261226174129`) | Visor script gives top and bottom picture a fixed width of 1320; left and right sit at the edges. Top and bottom now reach the edges, curves flatter and longer. They run 40 px past both edges on purpose, so no line is left. Build 6 log: top -40 to 5160 x -40 to 318 px, bottom y 1122 to 1480, still so 8 s later (the game recalculated the pixels from the element and kept them) | Player says in a modern mission that it reaches the edges and does not look stretched (their wish) |
| BO2-3 | White sides beside the movie before Karma; a second movie turned black part way (`20261226212013`, `20261227091755`, `20261227091759`) | White is the game's own mission-end fade behind the movie. Sides painted black while a movie is open; skip line moved inside the 16:9 part | Player sees black sides |
| BO2-4 | Ending: the credit cards in between the grave scenes are stretched, the final credits too; the scenes themselves are 16:9 (`20261227113320`) | Credits and their picture are one element over the whole screen; it gets the middle 16:9. **Least certain:** the drawing code cannot be read and may not follow the element | Log line "Credits found" and the player's look |

Also open: mission title; look of a movie during a mission (in the log of 2026-12-26, copy in `games/BO2/archive`, one 50 s opening at 2888 s had no recognized movie, maybe a plain loading screen); **Windowed (Fullscreen)** (the logged session saw the full 5120 x 1440). FOV: the game's own slider is reported as 65 to 90, not seen; ask whether the menu has it and whether it holds after a mission loads. No FOV or borderless in our installer: the game's video menu has borderless and stores it in binary files we do not touch.

## Full-screen pictures in the HUD
Searched 2026-12-29 for boxes ending at the middle 2560 px: 321 campaign menu and HUD scripts, 386 mission scripts, for fixed 1280, 720 and 640. Nothing new to build. The visor fix meets the HUD box rule (`AGENTS.md`): it widens four kinds of picture, none holds other elements, so compass, objective, ammo and subtitles do not move. The faint lettering in the bottom picture gets twice as wide.

| Element | Where | State |
| --- | --- | --- |
| Visor top and bottom | Modern missions | Was 1240 to 3880 px (screenshot and script). Done, size proven by log |
| Honeycomb `visor_hexagon` | Modern missions, F-35 | Was 2560 wide. Done, log 0 to 5120 for the visor, not yet for the F-35 |
| Glow `hud_sam_glow` of SAM turret and spider robot | Los Angeles, Karma | Was 2560 wide (CODE). Done, in no log yet |
| Fades, flashes, low health, blood, cap in Panama, Menendez' rage, lost signal in Strike Force | All | Reach both edges (CODE), picture twice as wide, look GUESS. No box, left alone |
| Helmet, mask, cracked glass, rain, night vision, binoculars, TOW view | Several | Screen effects, GUESS that they reach the edges. Not changeable by stored numbers |
| Frames of drones, turrets, F-35 (lines made for 1280), wingsuit | Several | Centered on purpose, normal size (CODE) |
| Small camera picture grown to full size | Visor missions | 16:9 in the middle because its movie is (CODE). Left alone |
| Dark band behind a question or pause window | Menus | 2560 wide (CODE), a menu window, left alone |

## FOV
The campaign has its own slider: Settings, Graphics, Field of View, 65 to 90 (public script dumps; not seen). It works only from the main menu, a mission greys it out. Setting `cg_fov_default`, probably saved in `players\hardware.chp`. Scripts return to it after scripted views; own numbers in the F-35 flight (`la_2`), `la_intro`, `angola_savannah`, `haiti_anim`. Our mod does not depend on it. Not examined: a hook of our own, and whether the game takes more than 90.

## Code facts
Source `games/BO2/mod/faultrep.c`, `screen.h`. Addresses from the build 2 log and the script dumps.
- **Element:** `0x148` bytes, list from `0x03077B18`. `+0x00` material (its first number points to the name), `+0x10` hidden picture number, `+0x14` to `+0x20` left, top, right, bottom, `+0x48` to `+0x54` RGBA, `+0xC8` parent, `+0xD0` next, `+0xD4` first child, `+0xE0` drawing function (`0x00847AC0` = picture), `+0xE8` and `+0xEC` two saved states, `+0x110` to `+0x11C` place in pixels.
- A moving or fading element is rebuilt from the saved states: change those too.
- Closed elements keep old numbers but have no parent: skip them.
- **Mission movies** are script HUD elements: x, y as decimals, size in one number = width + 65536 x height (one of two forms searched). Keep searching: scripts set some sizes a second time, and the ending keeps one loading screen open for minutes with one movie after another in it (searched every 0.25 s while credits show, else every second).
- `r_loadingScreen`: its record does not point at the name in the EXE. Found by hash `0x752B8F54` (start 5381, times 33, plus each lowercase letter).
- **How `look` recognizes things:** start screen by its fog, -1440, -360, 1440, 360 (2880 wide). Visor: -660 to 660 at top (-20 to 159) and bottom (-159 to 20). Honeycomb and glow by name. Credits: last part of the HUD next to its black background, only while `r_loadingScreen` is 1. A movie with color or alpha 0 is hidden: Strike Force shows its own wide screen then, so nothing is painted. The Strike Force start-up movie and the HUD picture box are already placed right by the scripts.
- **`screen.h`:** the game keeps its swap chain's address in its data. `table` starts one entry before the first function, because that entry belongs to the table. `SLOTS` is 64: the newest swap chain has 41 functions. `Present` is entry 8. Functions can lie in Windows' or ReShade's `dxgi.dll`, `is_screen` accepts both. Some video settings make a new swap chain, so `watch_screen` checks every second. Once found it rereads only that one place, empty means wait. Never search again: that crashed Advanced Warfare on quit (`docs/SHARED-CODE.md`).
- `work`: write the ratio first, log afterwards. `timeBeginPeriod(1)` is needed or `Sleep(1)` can take 16 ms.
- `ReportCoreHang` has undocumented arguments: the stub hands the stack over untouched. Do not make it a normal function.

## Build, test, log
- Mod: `games/BO2/mod/build.ps1` (MSYS2 `mingw64` GCC, `-m32`, repeat builds identical). Then the installer, which embeds `mod/faultrep.dll`: `.\build.ps1 -Game BO2`.
- `games/BO2/test/run.ps1 -Stock <original EXE>`: the DLL in a stand-in with the game's memory layout, no game or Steam code runs; a real Direct3D 11 screen on a hidden window is read back. It also checks that code and all other data stay the same. `-Timeout` adds the two-minute case, `-ReShade <dxgi.dll>` one with ReShade, `-Only <case>` runs one.
- `games/BO2/test/installer.ps1 -Stock <original EXE>`: installer on copies, no window. Takes the installer from `bin\BO2` and the old EXE patcher from `bin\archive\BO2-EXE-patcher`.
- `tests/test-steam.ps1` and `tests/test-backup.ps1` still accept `-Game BO2`, but they test the retired EXE patcher. Do not use them for the mod.
- An EXE edited by the old patcher (32:9 SHA-256 `5FF916B773EA91255ADD2D21B0F9BCB2A69A8219DD7D6C2B8B331FD96818D291`) is restored by **Install mod** or **Remove mod**: the installer writes 16:9 back and checks the stock hash. It does not read the old backup `t6sp.exe.bak` (`t6sp.exe.original-26246181.bak` in older versions).
- Go back: **Remove mod**, or close the game and delete `faultrep.dll`. Older builds and logs: `games/BO2/archive`, `bin/archive/BO2-DLL-build2`.

Log:
- No log or an old one: the DLL did not load, or base, stamp or image size did not match. Any other EXE is left alone without a log.
- `Black Ops II ultrawide, build 6. Selected ratio ...` then `Ratio set.`: the write worked. `Unexpected values at the ratio`: right build, but the floats are not stock (an edited EXE). `within two minutes. Nothing was changed.`: code never unpacked in time. `The ratio could not be set.` In these three the mod does nothing more. `The game put a different ratio back.`: logged once, not written again.
- `Game window ...`: each settled size, style, screen size, first element. Stops after 12 changes.
- `Screen found, kept at ...`, `The screen was not found. There are no black sides.`, `The game made a new screen.`, `Black sides on (start screen).` or `(movie).`, `Black sides off, painted on N frames.` (with `Error 0x...` if painting failed). `Loading screen or movie opened.` and `Closed again. The movie was put in place N times.` frame each loading screen.
- Element copies ("later" = 1, 3.5, 6 and 8.5 s): `Movie found.` before, after, later. `Mission movie found.` before, after. `title after`, `visor after`, `overlay after` (honeycomb, glow), `skip line after`, each with later. `Credits found.` before, later. Not recognized: `A loading screen is open and no movie was recognised.` (after 4 s, copies `unknown`), `A mission title is open and was not recognised.`
- `The game closed.` last, unless Windows ended the process. It also appears when the protection closes the game: compare with the exit code in Steam's `logs/gameprocess_log.txt` (`0x8000DEAD` was the protection in Black Ops).
