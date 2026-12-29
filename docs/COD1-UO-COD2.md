# Call of Duty (2003), United Offensive (2004) and Call of Duty 2 (2005) campaign handoff

**In release 0.5.2, December 29, 2026:** the new installer window and the [FOV slider](FOV.md) in all three. The player saw FOV work in each of them. After that only the resolution list and the slider's start value changed.

**All three are released and confirmed in short in-game tests at 5120 x 1440, on December 25, 2026.** No full campaign has been played. They are part of [version 1.0](TODO.md#version-10).

This page holds the state and history of all three. How each patcher works, its tests and its sources are in the notes beside the source.

| Game | Single-player EXE | Steam app / build | Files edited | Newest file, SHA-256 | Full notes |
| --- | --- | --- | --- | --- | --- |
| Call of Duty (2003) | `CoDSP.exe` | 2620 / 60145 | `cgamex86.dll`, `uix86.dll`, settings | Build 8 with FOV, `6AC9EA63...` | [games/COD1](../games/COD1/NOTES.md) |
| United Offensive | `CoDUOSP.exe`, in the same folder | 2640 / 1024 | `uo_cgamex86.dll`, `uo_uix86.dll`, settings | Build 8 with FOV, `1957B654...` | [games/UO](../games/UO/NOTES.md) |
| Call of Duty 2 | `CoD2SP_s.exe` | 2630 / 76657 | `gfx_d3d_x86_s.dll`, settings | Build 5 with FOV, `F20FFF68...` | [games/COD2](../games/COD2/NOTES.md) |

## Known issues

- None open besides the [known limits](#known-limits). The bug report of December 26 and 27, 2026 has no item for these games.

## How they work

- **Method:** each patcher edits the game's own unpacked DLL files and a few lines of its settings. It saves backups first and has a one-click undo. It adds no file that the game loads and does not touch the EXE or multiplayer.
- **EXEs are off limits.** All three are packed and contain a Steam ownership check. Do not unpack or change them.
- **Resolution:** the patchers set it themselves, because the first two games list only 4:3 sizes and Call of Duty 2 crashes when it changes resolution. Leave the Steam launch options empty.
- **Call of Duty (2003) and United Offensive:** the edit corrects the view, HUD, menus, messages, subtitles and crosshair, and adds the installed size to the Video Mode list. If Windows display scaling is above 100%, the patcher turns it off for that EXE.
- **Call of Duty 2:** the edit changes the ratio and the distance for model detail. It also moves the address where the DLL loads, which stops the game's own crash when graphics options change. The subtitles sit near the middle, at the player's request.

## Known limits

- **Saving at high resolutions, first two games:** after a save by hand the game takes a picture of the screen, which did not fit in its 128 MB memory pool beside some missions. The patchers raise the pool to 256 MB with `com_hunkmegs`.
- **First two games:** a few rare messages may stay stretched. In the older release 0.5.0 the menu backgrounds and loading screens are stretched and the intro movies stay black, see [Release 0.5.1](#release-051).
- **Call of Duty 2, released build 3:** at 32:9, **Restore original** leaves the subtitles in the middle. To put them back by hand, set `cg_subtitlePosX` to `120` in `main\players\<profile>\config.cfg`.
- **Call of Duty 2:** the player found no way to save by hand, so do not ask for it.
- **Not reported on:** scopes, mounted guns, later movies, borderless and other screen sizes.

## Release 0.5.1

**In release 0.5.1:** build 8 of Call of Duty (2003), SHA-256 `24C1F93B...`, and of United Offensive, `716735AA...`, and build 5 of Call of Duty 2, `6972EAB5...`. Release 0.5.0 has builds 5, 5 and 3.

- **Intro movies, confirmed by the player in all three games on December 26, 2026:** at sizes wider than 4:3 the original games paint black over their own intro movies. The new builds show them in their 4:3 shape with black sides. Call of Duty (2003) also cut some movies short on a fast PC. Details are in each game's test page.
- **Main menu and loading screens, first two games, confirmed on the same day with build 8:** they are in their 4:3 shape with black sides. The player said they look better now.
- **Not reported yet:** the mouse on the menu buttons, and the briefing, death and mission end pictures, which have the same fix. The player skipped the intro movies in every run, so none has been seen running to its end.
- **Also new:** a screen with another wide size gets its own line in the list, Call of Duty 2 lists single sizes, "test" is gone from names and titles, and **Restore original** puts the Call of Duty 2 subtitles back.
- **Unchanged:** all other edits to the game files.

## What each build showed

On December 25 and 26, 2026, at 5120 x 1440.

| Game and build | Result |
| --- | --- |
| Call of Duty (2003), build 1 | Started normally, but at a 4:3 size. It needed Steam launch options that were not set. |
| United Offensive, build 1 | Never installed. The unmodified game does not list 5120 x 1440. |
| Call of Duty 2, build 1 | The player remembers applying it, but the files show it was not active. Why is not known. The unmodified game crashed on the change to 5120 x 1440. |
| Call of Duty (2003), build 2 | View, compass, health and ammo were right. Messages and subtitles were stretched and the crosshair was very thin. |
| Call of Duty (2003), build 3 | The player said the HUD, text and crosshair look great. |
| United Offensive, build 3 | The player said it looks correct. A save by hand stopped the game with a memory error. |
| Both, build 4 | **Do not use.** A wrong call in the mod crashed both games after every save by hand. |
| **Both, build 5, in release 0.5.0** | The player confirmed that saving by hand works. The logs show build 5, 5120 x 1440 and the 256 MB pool, and both runs closed normally after less than a minute. The United Offensive save was in Bastogne, where build 3 had failed. The Call of Duty (2003) save was in the training mission, which is small enough for the old limit. |
| Both, build 7 | The player said the intro movies are fixed. The main menu and loading screens were still stretched. |
| **Both, build 8** | The player said the main menu and loading screens look better now. The logs show build 8 at 5120 x 1440 in both games. |
| Call of Duty 2, build 2 | The player said it works. The log shows 5120 x 1440, the compass is round in a screenshot and four checkpoints saved without errors. |
| **Call of Duty 2, build 3, in release 0.5.0** | The player confirmed centered subtitles and no crash when changing graphics options. |
| **Call of Duty 2, build 5** | The player confirmed the intro movies. |

## Notes on the code, Call of Duty and United Offensive

Both games unless a game is named. Paths are inside `games/COD1` and `games/UO`.

**Building**

- **Never release or commit the patched DLLs** that `mod/build.py` writes (`*.patched.dll` for COD1, `uo_*.dll` in the work folder for UO). They contain game code. The `.patch` files do not.
- After a change in `mod/*.c`, run `build.ps1 -Stock <folder>`. Without `-Stock` it packs the old `.patch` files without a warning. It needs Python and MSYS2 GCC. The project's main `build.ps1` and `release.ps1` do not build these two installers.
- `build.ps1` makes its menu by replacing exact pieces of text in `shared/Menu.cs`. An edit there can stop it with "Menu text not found exactly once".
- The files shared by both games are copies, not links: change both. `Sizes.cs` is also the same in `games/COD2`.
- The two `.patch` formats differ, and so do the readers in `COD1-Ultrawide.cs` and `UO-Ultrawide.cs`. In COD1 the installer copies the old relocation table from the original DLL.
- `build.py` links the code twice, one megabyte apart. The words that differ are the addresses that need a relocation. The game's own addresses must be moved by the same amount in the second link.
- The added code has no imports, no C runtime and no static constructors. It finds Windows functions through the game DLL's own `GetModuleHandleA` and `GetProcAddress` slots.

**Drawing**

- Request numbers differ between the two DLLs. In cgame 9 writes through a pointer and 0x39 translates a text name. In the menu DLL 9 reads a setting and 0x39 draws text.
- `scene`: the horizontal angle in the game's own copy must stay the 4:3 one, because mouse speed and the crosshair code use it. Only the vertical angle is written back, and a view drawn twice must not be widened twice.
- `crosshair` / `w_crosshair`: this game code works from the screen centre in real pixels, so its pictures must not be squeezed again (`g_raw`, `raw`).
- `cross.c`: the gun in hand and the mounted gun can share one weapon record, so each size is raised only once. One kind of scope uses the same size field but already scales it with the screen, so `cross_scope` gives it the original.
- `msg.c`: the engine still draws its own lists too, because they hold the texts that were left to it. Places, sizes and line breaks were measured in screenshots of the original.
- `text.c`: `pick` copies the font rule of the game's menu DLL (UO: `0x40008080`). Font 5, the console font, needs a fixed cell width, because the game places such text by count times width.
- `image_name`: after a video restart the engine can give an old picture number to another name, so old entries must be cleared.

**Movies (`movie.c`)**

- Engine data at `MOVIE_SLOT`: the name, `+0x124` = 1 if the engine started the movie and 0 if a menu did, `+0x14C` = the frame it should be at. After a movie only the first letter of the name is cleared.
- The engine closes all menus (`set_menu` with 0) when it starts a movie, before it reads the file. That is the moment to clear `+0x14C`. `full_screen` clears it again as a second chance.

**Start of the game (`window.c`, `uilog.c`)**

- The game loads the menu DLL again at every video restart, so its variables are lost. What must survive is kept outside: the settings `uw_tried` (stops an endless restart) and `uw_pool` (the pool this run really has), and an environment variable named like the log file (one log per start).
- `com_hunkmegs` counts only from the next start. Use `uw_pool`, not `com_hunkmegs`, to know what fits now.
- A mode picked in the menu leaves `r_customwidth` and `r_customheight` alone. That is how `window_start` tells the player's choice from lost settings.
- Turning Windows scaling off while the game runs does not repair a window that already exists. It needs one video restart.

**Installer (`Settings.cs`, `COD1-Ultrawide.cs`, `UO-Ultrawide.cs`)**

- Read and write the settings file with code page 28591, one byte per character. Any other encoding can change key binds and names. If a setting stands there twice, the game uses the last one.
- The record of old values is written before the settings file. Records of builds 2 and 3 have five settings, without `com_hunkmegs`, and must stay readable.
- `Publish`: `File.Replace` can fail after Windows has already taken the old file away. The code then finishes with a move. Do not delete the temporary file in that case.

**Tests**

- A test must replace `Settings.ReadLayer`, `WriteLayer`, `ScalingInUse` and `Game.Screen` first. Otherwise it reads or writes the real registry and depends on the screen.
- `build.ps1` deletes its work folder, but the tests need the patched DLLs and `.sym` files. Run `build.py` directly: COD1 `<stock> <output>`, UO `<stock> <gcc bin> <output>`. Use each game's own `emu.py`, because the `.sym` formats differ.
- Arguments: `test_draw.py`, `test_more.py` (COD1 only) and `test_msg.py` take `<stock> <build> <fonts>`, where fonts holds the game's `fontImage_NN.dat`. `test_image.py` takes `<build> <stock>`. `test_window.py` takes `<build>`. `test_movie.py` takes `<build>` and the path of the original menu DLL file. Without that file it silently skips the comparison with the original.
- `load.ps1 -Menu` wants the game's `ui/options_graphics.menu`. COD1 `installer.ps1 -Build1` wants a folder with both DLLs, their `.bak` and `config.cfg` as build 1 left them. In UO, `-Build1` is an older installer and optional.

## Notes on the code, Call of Duty 2

- **`mod/movie.s` holds no fixed addresses on purpose.** It is not in the DLL's relocation table, so every address must be worked out from `ebp`. A plain address would be wrong at the new load address `0x40000000`.
- **`DRAW`, `0x1002F510`:** `eax` is the picture, `ecx` the rows. The stack holds x, y, width, height, columns. After `pushad` in `movie.s`, x is at `esp+36`, y at `+40`, width at `+44`, height at `+48`.
- **`FLUSH`, `0x1003AD10`,** draws the pictures collected so far. `WAITING` and `WAITING2` (`0x1070BFD0`, `0x1070BFE0`) hold their number of corners. Both zero means nothing is waiting.
- **`side`** calls Direct3D 9 `ColorFill`, at `+0x8C` in the device's function table. The device pointer is at `0x101D1BF8`, the screen surface at `0x101D4824`.
- **After a change to `movie.s`:** run `mod/movie.py` with MSYS2 GCC's `as`, `ld` and `objcopy` on the path, and paste its output into `Movie` in `COD2-Ultrawide.cs`. `test/installer.ps1` holds the SHA-256 of these bytes, and it and `test/renderer.py` expect 154 bytes. Update both.
- **`Pick` in `Settings.cs`:** with the monitor asleep or off, Windows lists only common sizes. That is why the desktop's own mode is added to the list.
- **`Modes` in `Settings.cs`** stops at 256, because the game keeps only that many display modes.
- **`ApplySettings`** writes the record of former values before it changes `config.cfg`. Keep that order, or undo can lose the old values. If a setting appears twice in `config.cfg`, the game uses the last line.
- **`AspectOffset`** is the number inside one instruction at `0x100116EE`. Auto, on any screen wider than 16:10, and Wide 16:9 both reach it, so one edit is enough.
- **`Detail`** holds atan(tan(40 degrees) x ratio / (16/9)) as a double, in the order of `DetailRatios`. The stock number has a single reference, at `0x10025BB6`. Keep the listed numbers as they are, so that the patched files for these sizes stay identical. `DetailFor` works out other sizes.
- **`Rebase`** works on file offsets, because in this DLL a file offset equals the address minus the load address. That is not true of most DLLs.
- **`MoviesActive`** has to return true. The shared menu falls back to its Modern Warfare 2 part here, which asks for it and would otherwise offer an update. Call of Duty 2 checks for older versions with `Outdated`.
