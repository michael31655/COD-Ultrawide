# Call of Duty: United Offensive ultrawide: test build 2

**Build 2 has not been run in the game yet.** Steam version, campaign only. Build 1 was never installed: in the December 25, 2026 test the player looked for 5120 x 1440 in the unmodified game's menu, did not find it, and stopped there. Build 2 sets the resolution itself and adds it to that menu.

## Test

1. Close the game. Copy `bin\UO-test-installer.exe` into the `Call of Duty` folder, beside `uo_cgamex86.dll`. Open it, check that it says **5120 x 1440**, click **Install mod**.
2. Start the **single player** game from Steam as usual. There is nothing to set in Steam or in the game.
3. Look: is the main menu sharp, unstretched and complete at the right and bottom edges? Start a mission: compass at the left edge, ammo and health at the right edge, everything round and unstretched?

If something is wrong, send a screenshot and `COD-Ultrawide-UO.log` from the `Call of Duty` folder. It holds the real picture, window and screen size.

**Undo:** close the game, open the installer, click **Remove mod**.

## What Install does

- Changes `uo_cgamex86.dll` and `uo_uix86.dll`. The originals are saved as `.bak`.
- Changes five lines in `uo\uoconfig.cfg`: `r_mode -1`, `r_customwidth`, `r_customheight`, `r_fullscreen 1`, and `r_ignorehwgamma 1`, which players use against a too dark full-screen picture. A copy is saved as `uoconfig.cfg.before-ultrawide`.
- If Windows display scaling is above 100%, sets "High DPI scaling: Application" for `CoDUOSP.exe`, for this Windows user only. Without it Windows enlarges the game, and its right and bottom parts leave the screen.
- Keeps the old values in `COD-Ultrawide-UO.settings`. Undo puts back only values that are still ours, so key binds and settings changed since then stay.

If the game has never been started, there is no settings file yet. The mod then sets the size at the first start and restarts the picture once.

**In the game:** Options, Graphics, Video Mode now also lists the installed size, for example `5120*1440`. Another mode can be picked there and the size picked again later.

**Borderless window** is a box in the installer, off by default. Try full screen first.

**Multiplayer** is not changed. It has its own files: `uo_ui_mp_x86.dll`, `uo_cgame_mp_x86.dll` and, by the players' guides, `uoconfig_mp.cfg`. No file is added to `Main` or `uo` that the game would load.

## Why edit the game DLLs

| Way | Result |
| --- | --- |
| **Edit the two campaign DLLs, plus settings** | **Chosen.** They are ordinary files that draw the HUD and the menus. Enough for the view, HUD, menu entry and log. Undone byte for byte, no effect on multiplayer or the original game |
| Settings only | Players have used `r_mode -1` for years. The HUD stays stretched and the picture is cropped at the top and bottom |
| Own menu file (`.pk3`) | Not needed. Multiplayer would load it too, and the load order cannot be checked without the EXE |
| Extra DLL beside the EXE | Works: CoDUO-YAP (GPL-3.0) does it, and can also reach movies and subtitles. But an extra DLL can also load into the other games in this folder, and it changes the EXE in memory |
| Edit `CoDUOSP.exe` | Ruled out. It is packed (PECompact 2) and its loader checks Steam ownership |

Known limits of this way: subtitles and game messages stay stretched, because the EXE draws them. Menu and loading backgrounds stay stretched. Movies are not changed.

Sources: [custom size and lost edges in both games](https://steamcommunity.com/app/2620/discussions/0/3426690829907295534), [settings and native resolution](https://steamcommunity.com/app/2620/discussions/0/2989789048625763846), [settings file names, menu showing a wrong size](https://csenger41.blogspot.com/2016/08), [CoDUO-YAP](https://github.com/Clippy95/CoDUO-YAP), [its report of crashes on Foy and Train Bridge](https://github.com/Clippy95/CoDUO-YAP/issues/35), [freezes cured by lowering World Dynamic Light Quality](https://steamcommunity.com/app/2640/discussions/0/4811511685067295205). Only facts were used, no code.

## Checked, on copies only

- 7440 drawing checks, 0 failed: the changed DLLs in an emulator at nine screen sizes, against the original at 4:3.
- 44 checks of the start-up code with a stand-in for Windows, 0 failed: 125% and 100% scaling, missing settings, a mode picked by the player, borderless, never more than one restart.
- 89 checks in a small 32-bit test program, 0 failed: Windows loads both DLLs, the game's real Video Mode list gets the new entry, clicking through it works, and the log is written.
- 103 installer checks, 0 failed: every size, undo, binds changed in between, missing, read-only and locked settings, other compatibility flags, updating and removing build 1, window texts. The Windows setting itself was simulated.
- 72 checks with the original game's installer in the same folder, 0 failed: every order of installing and removing, also over build 1 of either game. Multiplayer files stayed the same.
- Seven deliberate mistakes in the new menu, log and start-up code: all caught.

`test\` holds the scripts: `test_draw.py` and `test_window.py` (Python with `unicorn`), `load.ps1`, `installer.ps1`, `shared-folder.ps1`.

## Only the game can show

- Whether `CoDUOSP.exe` accepts the edited DLLs, `r_mode -1` and a 5120 pixel wide picture. The original game started normally with its edited DLLs in the same test.
- Whether the Windows setting is enough at 125% scaling, and whether the picture is too dark or too bright.
- Borderless window, Alt+Tab, performance, ReShade.
- The missions Foy and Train Bridge, where another mod has crash reports with no known cause.

## View and HUD

- **View:** the normal 4:3 height of view, with more at the sides. At 32:9 the default view is about 132 degrees wide. Leave `cg_fov` at 80, do not use the higher values from other guides.
- **HUD:** compass, stance, tank display and objectives at the left edge; ammo, weapon list and health at the right; hints and crosshair in the middle. Scopes are round and black to both edges.
- Fades and full-screen pictures cover the whole screen. At 4:3 or narrower nothing changes.

## Technical notes

`uo_cgamex86.dll` SHA-256 `38F65A0D...`, base `0x30000000`; `uo_uix86.dll` `DD1C3632...`, base `0x40000000`.

- Each DLL sends all engine requests through one pointer: `0x3006E980` and `0x4003AA58`. `dllEntry` (`0x30029EE0`, `0x40018560`) now jumps to our code in an added section, which puts `hook_sys` in that pointer.
- Pictures (0x4B to 0x4E, ui 0x23): x and width are divided by K = screen ratio / (4/3), around the centre. Text (0x37, 0x38, ui 0x39, 0x3A) is drawn letter by letter with the game's own fonts. Scene request 0x47, only for the player's view at `0x30275EB0`: both angles are widened in a copy.
- Other edits in cgame: `0x30013363` (crosshair, scope), `0x3001338C` (weapon list), `0x300133A5` (objectives), `0x30022152` (HUD items). HUD items 20 and 84 to 91 go left; 5, 6, 19, 70, 79 to 83 and 93 go right.
- Menu: the keyword table entry at `0x4003A828` (reader for `cvarFloatList`, `0x40016DE0`) points to `float_list`, which adds one entry with value -1 to the item for `ui_r_mode`. The game's own Apply copies that to `r_mode`.
- Start of the menu DLL, right after request 0x33: `window.c` writes the log, turns scaling off if the Windows setting is missing, removes the window frame if wanted, and restores the size once if the settings file did not have it. The chosen size is stored behind the mark `COD-ULTRAWIDE-S`.
- "Reset system to defaults" in the game's options runs `setRecommended` in the EXE and may change the mode. Pick the size again under Video Mode, or click **Set size again** in the installer.

`mod\*.patch` hold only our code, offsets and new values. Rebuild: `build.ps1 -Stock <folder with the two original DLLs>`. Shared with the test build of the original game: `text.c`, `uilog.c`, `window.c`, `Settings.cs`.

## Cutscene notes (not part of this build)

In-engine scenes get the wider view too; things parked just outside the 4:3 picture may become visible. Movies go through separate requests that are passed on unchanged. Players report that they can stay black at custom sizes.
