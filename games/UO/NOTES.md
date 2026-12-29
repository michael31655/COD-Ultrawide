# Call of Duty: United Offensive ultrawide: build 8

**Build 8 shows the main menu background and the loading pictures in their original 4:3 shape. The player confirmed the main menu and loading screens in game at 5120 x 1440 on December 26, 2026.** Build 7 still stretched them over the whole screen. See [Full width pictures](#full-width-pictures).

**Not reported yet for build 8:** whether the mouse hits the menu buttons where they are drawn, the pictures before the first mission of a campaign, and the screens after dying and after a mission. All should have their normal shape with black at both sides.

**Build 7 is confirmed in game at 5120 x 1440 (2026-12-26): the intro movies are visible, in 4:3 with black sides.** At any size wider than 4:3 the original game paints the screen black over its own movies, so only their sound is left. See [Movies](#movies). The log lists each movie, whether it was seen, and whether a key or button was pressed. In that run the player skipped them, so no movie was watched to its end.

**Build 6 changed only the installer and was never used on the game.** A screen with a wide size that is not in the list now gets its own line, marked "this screen". It has to be wider than 16:9 and at most 32:9.

**Build 5 is confirmed in game: saving by hand works in both games at 5120 x 1440 (2026-12-25), here in the large mission Bastogne that crashed before.** Build 4 crashed after every save by hand in both games: a new memory check of the mod used the wrong engine request (9, which writes through a pointer, instead of 10, which reads a setting). The saved games were complete. Steam version, campaign only. Build 3 ran at 5120 x 1440 on December 25, 2026: the player reports that it looks correct, but the game stopped with a memory error on a save by hand. Build 1 was never installed: in the December 25, 2026 test the player looked for 5120 x 1440 in the unmodified game's menu, did not find it, and stopped there. Since build 2 the mod sets the resolution itself and adds it to that menu. Build 3 also gives messages and subtitles their normal shape and the crosshair its original size.

## Test

1. `UO-Ultrawide-patcher.exe` is on the project's [releases page](https://github.com/michael31655/COD-Ultrawide/releases). Close the game and put it in the `Call of Duty` folder, beside `uo_cgamex86.dll`. Open it, check that it says **5120 x 1440**, click **Install mod**.
2. Start the **single player** game from Steam as usual. There is nothing to set in Steam or in the game.
3. Look: is the main menu sharp, unstretched and complete at the right and bottom edges? Start a mission: compass at the left edge, ammo and health at the right edge, everything round and unstretched? Subtitles, messages and crosshair in their normal shape, none shown twice?

If something is wrong, send a screenshot and `COD-Ultrawide-UO.log` from the `Call of Duty` folder. It holds the real picture, window and screen size.

**Undo:** close the game, open the installer, click **Remove mod**.

## What Install does

- Changes `uo_cgamex86.dll` and `uo_uix86.dll`. The originals are saved as `.bak`.
- Changes six lines in `uo\uoconfig.cfg`: `r_mode -1`, `r_customwidth`, `r_customheight`, `r_fullscreen 1`, `r_ignorehwgamma 1`, which players use against a too dark full-screen picture, and `com_hunkmegs 256`, see "Saving at high resolutions". A copy is saved as `uoconfig.cfg.before-ultrawide`.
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

Known limits of this way: messages that the EXE writes by itself, without the game DLL, may stay stretched.

Sources: [custom size and lost edges in both games](https://steamcommunity.com/app/2620/discussions/0/3426690829907295534), [settings and native resolution](https://steamcommunity.com/app/2620/discussions/0/2989789048625763846), [settings file names, menu showing a wrong size](https://csenger41.blogspot.com/2016/08), [CoDUO-YAP](https://github.com/Clippy95/CoDUO-YAP), [its report of crashes on Foy and Train Bridge](https://github.com/Clippy95/CoDUO-YAP/issues/35), [freezes cured by lowering World Dynamic Light Quality](https://steamcommunity.com/app/2640/discussions/0/4811511685067295205). Only facts were used, no code.

## Checked, on copies only

- 8261 drawing checks, 0 failed: the changed DLLs in an emulator at ten screen sizes, against the original at 4:3.
- 558 checks of messages, subtitles and the save picture, with the game DLL's own save command, 0 failed: place, size, line breaks, colors, times, fading, several at once, texts left to the engine.
- 58 checks of the start-up code with a stand-in for Windows, 0 failed: 125% and 100% scaling, missing settings, a mode picked by the player, borderless, never more than one restart.
- 89 checks in a small 32-bit test program, 0 failed: Windows loads both DLLs, the game's real Video Mode list gets the new entry, clicking through it works, and the log is written.
- 12314 checks of full width pictures, 0 failed, also with the DLLs moved: eleven screen sizes, five heights, colors and fading, fills, small pictures, numbers given out again, the loading picture through the menu DLL's own function.
- 580 checks of movies, 0 failed, with a model of the engine: ten wide sizes and four others, order of drawing, shape, sides, the log, answers as in the original DLL.
- 112 installer checks, 0 failed: every size, five screens with other sizes, four that are not supported, undo, binds changed in between, missing, read-only and locked settings, other compatibility flags, updating and removing builds 3 and 5, window texts. The Windows setting itself was simulated.
- 72 checks with the original game's installer in the same folder, 0 failed: every order of installing and removing, also over build 5 of either game. Multiplayer files stayed the same.
- Seven deliberate mistakes in build 2's menu, log and start-up code: all caught.

`test\` holds the scripts: `test_draw.py`, `test_msg.py`, `test_window.py` and `test_movie.py` (Python with `unicorn`), `load.ps1`, `installer.ps1`, `shared-folder.ps1`.

## Only the game can show

- Whether the picture is too dark or too bright.
- Borderless window, Alt+Tab, performance, ReShade.
- The missions Foy and Train Bridge, where another mod has crash reports with no known cause.

## Saving at high resolutions

After a save by hand or a quicksave, the engine takes a picture of the whole screen for the save menu: 4 bytes a pixel, 29,491,216 bytes at 5120 x 1440. It has to fit in the memory pool made at the start (`com_hunkmegs`, 128 MB) beside the mission. If it does not, the game stops with `Hunk_AllocateTempMemory: failed`. The saved game is already written by then and only lacks its picture. Autosaves take no picture.

By the mission sizes in the game's `hunkusage.dat`, 5120 x 1440 is too much for eight of its missions: both Bastogne and both Sicily missions, Foy, Ponyri, Trenches and the second Kharkov mission. The original game has the same limit without the mod.

- The installer sets the pool to 256 MB. That is enough for the largest mission (119,884,614 bytes) at 7680 x 2160, even if the engine needs the picture twice. A larger value of the player's own stays.
- If the setting is lost, for example by "Reset system to defaults", the menu DLL sets it again for the next start. Until then the mod leaves the picture out instead of letting the game stop.
- Players solved the same error the same way, with 256 or 512: [report](https://steamcommunity.com/app/2640/discussions/0/1747895668024421704), [report](https://steamcommunity.com/app/2640/discussions/0/1692669912388355199).

## View and HUD

- **View:** the normal 4:3 height of view, with more at the sides. At 32:9 the default view is about 132 degrees wide. The game's own `cg_fov` is 80. The installer has a slider from 65 to 105, see the [FOV page](../../docs/FOV.md).
- **HUD:** compass, stance, tank display and objectives at the left edge; ammo, weapon list and health at the right; hints and crosshair in the middle. Scopes are round and black to both edges.
- **Messages and subtitles:** game messages, bold messages in the middle and subtitles have their normal shape and the places, sizes and line breaks of the original. Messages stay at the left edge above the compass. They are gone after 5 seconds, bold ones after 8, subtitles when the game says so.
- **Crosshair:** the game draws it at a fixed size in pixels, so it gets tiny at high resolutions. It now looks as large as at 1024 x 768: twice the pixels at 1440 lines. The gaps, which show the spread, are not changed.
- Fades and full-screen pictures cover the whole screen. At 4:3 or narrower nothing changes.

## Movies

The movies are 512 x 512 squares made for a 4:3 screen: 1920 x 1440 on a 5120 x 1440 screen, with 1600 of black on each side.

- **Why they were black:** on a screen wider than 4:3 the engine first fills the screen with black, unless a mission is running. It hands that over as an ordinary picture, which waits until a picture with another image comes. A movie is drawn at once, so the waiting black lands on top of it. This happens without the mod too, as soon as such a size is set. Two other projects describe the same fault: [Pavlov Fix](https://github.com/TGP482/CallofDuty-PavlovFix) (MIT) and [CoDUO-YAP](https://github.com/Clippy95/CoDUO-YAP) (GPL-3.0). Facts only, no code taken.
- **Fix (`mod/movie.c`):** right after the black, the engine asks the menu DLL whether a menu covers the screen (`vmMain` command 6). At that moment the DLL now draws one picture without any size from another image, which sends the black off first. It also gives the movie the 4:3 place (request 0x50).
- **Movies cut short:** the engine does not clear how far the last movie had come. On a fast PC the next one in the older `.roq` format then rushes to that point, so a short one ends at once. The number is set to 0 when a movie starts. This is written in the engine's data at `0x00877558` + `0x14C`, and only while the name of a movie stands at that address. The movies of United Offensive itself are `.bik` files and do not need it. They also ignore the volume setting, which is not changed.
- **Movies shown by a menu** (requests 0x4F and 0x50) get the same shape and black sides.
- **Confirmed in game on December 26, 2026:** the log shows the movies on the screen and pure black at both sides. The player skipped them with a key or button, which also explains why the movies ended early in older runs. Not seen yet: a movie running to its end.

## Full width pictures

The menu backgrounds, loading pictures, mission briefings and the screens after a mission are made for a full 4:3 screen, 640 x 480 in the game's own units. The game stretches everything it draws to the screen's width. Smaller things were already corrected. Pictures over the full width were left stretched, because plain fades have to cover the whole screen.

- **Fix (`mod/image.c`):** both DLLs ask the engine for a picture by its name before they draw it. The mod remembers which numbers belong to which names. In the menu DLL every full width picture keeps 4:3, except the plain ones: `white`, `black`, `fadebox` and `BLACKGRAD`. In the game DLL only pictures from `levelshots/` do, which are the briefings. Scopes and other overlays are left alone.
- **Black sides:** drawn beside each picture at the same height. Beside a briefing picture they fade together with it.
- **Mouse and buttons** already used the same 4:3 area since build 2, so they need no change.
- Filling a 32:9 screen without stretching would cut off almost two thirds of the picture's height, so that is not done.

## Technical notes

`uo_cgamex86.dll` SHA-256 `38F65A0D...`, base `0x30000000`; `uo_uix86.dll` `DD1C3632...`, base `0x40000000`.

- Each DLL sends all engine requests through one pointer: `0x3006E980` and `0x4003AA58`. `dllEntry` (`0x30029EE0`, `0x40018560`) now jumps to our code in an added section, which puts `hook_sys` in that pointer.
- Pictures (0x4B to 0x4E, ui 0x23): x and width are divided by K = screen ratio / (4/3), around the centre. Text (0x37, 0x38, ui 0x39, 0x3A) is drawn letter by letter with the game's own fonts. Scene request 0x47, only for the player's view at `0x30275EB0`: both angles are widened in a copy.
- Messages (`msg.c`): texts arrive with requests 2 (message), 3 (bold) and 4 (subtitle, with a time) and are kept in our lists. Requests 0x1C, 0x1D and 0x1F, which ask the engine to draw its lists, give place and transparency; our lines are drawn there. Texts with key names still to be filled in (`[{`) or unusual characters go to the engine as before and stay stretched.
- Crosshair (`cross.c`): the two picture sizes in the weapon data (`0x110` and the next) are raised while the crosshair function runs, for the gun in hand and a mounted gun, and put back after it. The scope function (`0x300110B0`) gets the original sizes.
- Save picture (`shot.c`): cgame request 0xFB with `screenshotJPEG savegame` is left out if the pool of this run (`uw_pool`, noted by `window.c`) is too small.
- Other edits in cgame: `0x30013363` (crosshair), `0x30011942` (scope), `0x3001338C` (weapon list), `0x300133A5` (objectives), `0x30022152` (HUD items). HUD items 20 and 84 to 91 go left; 5, 6, 19, 70, 79 to 83 and 93 go right.
- Menu: the keyword table entry at `0x4003A828` (reader for `cvarFloatList`, `0x40016DE0`) points to `float_list`, which adds one entry with value -1 to the item for `ui_r_mode`. The game's own Apply copies that to `r_mode`.
- Start of the menu DLL, right after request 0x33: `window.c` writes the log, turns scaling off if the Windows setting is missing, removes the window frame if wanted, and restores the size once if the settings file did not have it. The chosen size is stored behind the mark `COD-ULTRAWIDE-S`.
- "Reset system to defaults" in the game's options runs `setRecommended` in the EXE and may change the mode. Pick the size again under Video Mode, or click **Set size again** in the installer.

`mod\*.patch` hold only our code, offsets and new values. Rebuild: `build.ps1 -Stock <folder with the two original DLLs>`. Shared with the test build of the original game: `text.c`, `msg.c`, `cross.c`, `shot.c`, `uilog.c`, `window.c`, `movie.c`, `image.c`, `Settings.cs`.

## Cutscene notes (not part of this build)

In-engine scenes get the wider view too; things parked just outside the 4:3 picture may become visible. Movies are part of build 7, see above.
