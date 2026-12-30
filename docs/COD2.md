# COD2: Call of Duty 2 (2005)

Builds, hashes and what the player confirmed: `docs/TODO.md`. Evidence words: `AGENTS.md`.

## Identity
- EXE `CoD2SP_s.exe`, Steam app 2630, build 76657, packed with PECompact 2, Steam ownership check: not read, not changed.
- Edited: renderer `gfx_d3d_x86_s.dll`, stock SHA-256 `5B364ADCA51D945E3AF2EC321BE0646B38CB61AD129849939ACA548D4EEFA584`, backup `.bak`; and `main\players\<profile>\config.cfg` of every profile. The DLL is not packed or signed.
- No own log. `main\console.log` is the game's (the installer sets `logfile 2`). No log of movies: the player has to look.
- Multiplayer has its own renderer `gfx_d3d_mp_x86_s.dll` and, by players, `config_mp.cfg`. Neither is opened.

## Method
| In `gfx_d3d_x86_s.dll` | Place | Stock | At 32:9 |
| --- | --- | --- | --- |
| Ratio for Auto and Wide 16:9 | File `0x116F4` | 16:9 | 32:9 |
| Half angle for model detail | File `0x19BF90` | 40 degrees | 59.2 degrees |
| Movies | Call at file `0x2F682`, 154 bytes at `0x10B500`, in unused zeros behind the DLL's code | Stretched | 4:3, black sides |
| Preferred load address | File `0x154` and 38,464 places in the relocation table | `0x10000000` | `0x40000000` |
| FOV (optional) | Pointer at file `0x1366C`, code at `0x10B600` (`Fov.cs`, `mod/fov.s`) | Render function `0x10025BF0` | Our code first: finds `cg_fov` through two engine functions and sets it if it is 65 to 105 |
| Borderless (optional) | File `0x12B17` (`0x10012B17`) | Style `0x00C80000` | `0x80000000` |

- **Ratio:** `R_SetVidAspect` (`0x10011670`) also derives the pixel shape: 0.5 at 5120 x 1440 stock, 1.0 patched. With the ratio alone distant models vanish at half the 16:9 distance, hence the detail edit.
- **Load address = the crash fix.** Read in the crash record and the DLL's code. Stock game: applying graphics options runs `vid_restart`, which unloads and reloads the DLL while the renderer's second thread still waits inside the old copy (function `0x10034350`, return address `0x100343D9`). The new copy did not get `0x10000000`, the thread woke at an empty address: `0xC0000005`. Reported by players since 2013, at ordinary sizes too. `0x40000000` is normally free, so the DLL returns to the same place. It is the edit Windows makes in memory at every start, stored in the file. If that address is ever taken, the old crash could return.
- **Why not another way:** config only sets the size without the crash, but every wide screen counts as 16:9 and stays stretched. A proxy DLL could move HUD items, but needs code in the game and its HUD hooks would be in the EXE. A menu mod is not needed: the DLL builds the Video Mode list from the display's own list.

| `config.cfg` | Set to |
| --- | --- |
| `r_mode` | Chosen size, if Windows lists it or the desktop uses it |
| `r_displayRefresh` | Highest rate Windows lists for it |
| `r_fullscreen`, `r_aspectRatio` | `1` (borderless `0`, with `vid_xpos 0`, `vid_ypos 0`), `auto` |
| `cg_subtitlePosX` | 369 or 373 at 21:9, 376 at 24:10, 568 at 32:10, 640 at 32:9 |
| `logfile` | `2` |

- **Subtitles:** the original places them at `cg_subtitlePosX "120"`, `cg_subtitlePosY "400"`, in 1/480 of the height from the left edge: nearly centred at 4:3, far left at 32:9 (pixel 360). 4:3's place is 120 + (width in units - 640) / 2 = 653 at 32:9, but the game limits it to 640, so the text sits 39 pixels left of it; the player asked for the middle and sees it as centred. (Build 3 wrote 653, took the game's 640 for the player's own choice and left it on restore. By hand: set it to `120`.) A narrower shape picked in the game does not fit the number any more: choose the size in the installer or **Restore original**.
- Former values: `COD-Ultrawide-COD2.txt`; undo restores those lines only and keeps later changes. Full copy `config.cfg.before-ultrawide`. After a crash the game leaves a 4-byte file `__CoD2SP_s` and offers Safe Mode (640 x 480); the installer deletes it.
- **What can overwrite the resolution:** Safe Mode, "optimal settings" (choose **No** to both), applying graphics options. Leave the Steam launch options empty. The installer then shows **Set resolution**, also when there was no profile yet (start once, create one, close).
- SEEN at 5120 x 1440 in short tests: starts with the edited DLL, compass round at the left edge (270 x 270 px), text normal, checkpoints save, graphics options no longer crash (the game's log shows the renderer loaded twice in that run), subtitles centred, intro movies with black sides, FOV.

## Never
- Never read or change the EXE.
- Do not ask the player for a save by hand: they found no way to make one. Use a checkpoint.
- Do not write fixed addresses in `mod/movie.s`: it is not in the relocation table, so every address must come from `ebp`; a plain one is wrong at `0x40000000`.

## Open issues
None reported, none in the bug report. No hard lines at 16:9 (CODE): goggles, grain, blood edge, light flicker and the menus' black bars cover the screen; the menu painting is 896 units wide and almost black at both ends.
- **Player looks at:** press nothing at the start: do the intro movies run to their end (the player skipped them in every run so far)? Scopes, damage and fades cover the whole screen (wrong: the game shows beside them). Main and pause menu, the four later movies.
- **Not checked:** scopes, later movies, other sizes, borderless, a full playthrough.
- **HUD is laid out by the EXE (GUESS beyond the compass).** The DLL hands it size, ratio and pixel shape (`0x10013300`); `ui/menudefinition.h` speaks of 4:3 edges, a "viewable" area and full screen. If the HUD is wrong, the DLL can still scale or move finished pictures and text, but tells a compass from a full-screen effect only by picture name: a list of names, a larger mod.

## Movies
Seven, 512 x 512 for 4:3: `atvi`, `iw_logo`, `cod_intro` at launch, then `movie_eastern`, `movie_africa`, `movie_europe`, `movie_victory`. All decode outside the game. The DLL copies each picture into the place the EXE names (`0x1002F510`, called at `0x1002F681` for drawing command 17). Two faults: the copy happens at once while earlier pictures wait, so black handed over before lands on top (as in COD1); and it fills the whole place. `mod/movie.s` draws the waiting pictures first, narrows the place to 4:3 around its middle and fills the rest with black; 4:3 places are left alone. Not proven, both decided in the EXE: which place it names, whether movies end early on a fast PC, whether they were hidden before.

## FOV
SEEN to work. 80 is the game's own value. The game does not keep `cg_fov` in `config.cfg` and resets it at mission start; it belongs to the saved game. Very likely not cheat protected (LOG: switching cheats off did not reset it). That the number counts on a 4:3 picture is a GUESS here, not measured.
- **`fov.s`,** at every drawn scene: stop if the game refused before or no world is loaded; find `cg_fov` through the function pointer `0x101D4A3C`; if it is 65 to 105 and not ours, set it once through `0x101D4A84`. If the game does not take it, a flag at `0x1074AFF0` stops further tries. World pointer `0x101D1B9C`. The number follows the code at file `0x10B66B`; every address comes from `ebp`.
- 65 to 105 is replaced, not only 80, because saves carry their FOV. Scripts: Duhoc explosion 55 for 20 s stays; `credits` wants 80 and gets ours.
- Model detail shrinks with the angle by the game's own rule (compares with exactly 80 at `0x10025B98`).
- A save made at 95 keeps it after removal until the next mission; install 80 first to undo.
- Rejected: changing the angle inside the view (the EXE's own culling, aiming and mouse would keep 80); an own `.iwd` (multiplayer would load it).
- `GetRefAPI` (`0x10013430`) copies the EXE's function table to `0x101D49D8`; both pointers are in it. Mouse, mounted guns, vehicles and camera scenes at another FOV are decided in the EXE: unknown. Older installers refuse a file with an FOV and leave it alone. `main\console.log` should show `dvar set cg_fov 95`.

## Code facts
- In this DLL a file offset equals the address minus the load address (`Rebase` relies on it). Not true of most DLLs.
- `DRAW` `0x1002F510`: `eax` picture, `ecx` rows, stack x, y, width, height, columns. After `pushad` in `movie.s`: x `esp+36`, y `+40`, width `+44`, height `+48`.
- `FLUSH` `0x1003AD10` draws the pictures collected so far. `WAITING`, `WAITING2` (`0x1070BFD0`, `0x1070BFE0`) hold their number of corners; both zero means nothing waits.
- `side` calls Direct3D 9 `ColorFill`, `+0x8C` in the device's table. Device pointer `0x101D1BF8`, screen surface `0x101D4824`.
- `AspectOffset` is the number inside one instruction at `0x100116EE`. Auto on any screen wider than 16:10 and Wide 16:9 both reach it: one edit is enough.
- `Detail` holds atan(tan(40 degrees) x ratio / (16/9)) as a double, in the order of `DetailRatios`; single reference at `0x10025BB6`. Keep the listed numbers, so patched files for these sizes stay identical. `DetailFor` works out others.
- `Pick` in `Settings.cs`: with the monitor asleep Windows lists only common sizes, so the desktop's own mode is added. `Modes` stops at 256, the game keeps no more.
- `ApplySettings` writes the record of former values before `config.cfg`: keep that order or undo can lose them. A setting that stands twice: the game uses the last line.
- Older versions are recognized with `Outdated`. The extra line "this screen": wider than 16:9, at most 32:9.
- Scaling above 100%: the EXE does not handle it; with borderless the installer sets `HIGHDPIAWARE` for it and takes it back with the option.

## Build and test
- `.\build.ps1 -Game COD2`. After a change to `movie.s` or `fov.s`: run `mod/movie.py` or `mod/fov.py` with MSYS2 GCC's `as`, `ld`, `objcopy` on the path and paste the output into `Movie` in `COD2-Ultrawide.cs` or `FovCode` in `Fov.cs`. `test/installer.ps1` holds the movie bytes' SHA-256, and it and `test/renderer.py` expect 154 bytes: update both.
- `test/installer.ps1 -Stock <original DLL> -Work <empty folder> [-Build1 .. -Build3 <installer>]` leaves `patched-0.bin` to `patched-8.bin` for the next two. Build 1 is no longer on the player's PC: leave `-Build1` out, build 3 in its place gives 1 false failure. `test/reload.cs` (`csc /platform:x86`, original DLL and a patched copy). `test/renderer.py <original> <patched> <width> <height>` (`pip install unicorn pefile`); it needs a patched file without FOV and borderless, `reload.cs` one without borderless: their lists of allowed differences lack those places. `test/fov.ps1 -Stock <original DLL> -Work <empty folder>`.
- Last: 118 installer checks; 25 reload checks with build 3, and 5 each with the movie part and no FOV, 65, 95 and 105 (with `0x10000000` occupied the original landed at 5 addresses in 5 loads, the patched file at `0x40000000` every time, equal to Windows' own relocation); 765 renderer checks at nine sizes; 88 FOV checks. 0 failed. The renderer checks ran in an emulator, not in the game.

Facts, not code, from Steam threads on the crash ([1](https://steamcommunity.com/app/2630/discussions/0/864978835704740327), [2](https://steamcommunity.com/app/2630/discussions/0/1471967615865553044), [3](https://steamcommunity.com/app/2630/discussions/0/3417683014658692198), [4](https://steamcommunity.com/app/2630/discussions/0/3146305075707473209/): editing `r_mode` helped most often; XP mode, administrator and DirectX 9 helped only some; one player got a grey world after it), [cod2wide](https://github.com/0xtRx/cod2wide) (MIT, `d3d9.dll`; applies its ratio again after each `vid_restart`, moves the HUD to a centred 16:9 area, which suggests HUD items sit at the far edges without it), [CoD2x](https://github.com/eyza-cod2/CoD2x) (`mss32.dll`, no license stated), [WSGF](https://www.wsgf.org/dr/call-duty-2) (the same number corrects menus, movies and HUD; search summary only, the page refused access). Widescreen Fixer and Letlev Edition are ratio and HUD tools for it too (search summaries only). [WidescreenFixesPack](https://github.com/ThirteenAG/WidescreenFixesPack) lists no fix for this game.
