# Advanced Warfare campaign at 32:9

**In release 0.5.2, December 29, 2026,** installer replaced the same day to add the [FOV slider](FOV.md), which is not confirmed in this game. The log shows the setting going from 65 to 90, the player has not said how it looks. Installer `06D99B89`. Patcher 1.5. Centered cutscenes were confirmed with 1.3. **1.3 crashed once while quitting, on December 29, 2026 at 2:48 PM Eastern,** and 1.4 only adds the fix for that. With the [quit fix](../HANDOFF.md#notes-on-the-shared-code) the player started and closed the game once on December 29, 2026 at 3:42 PM Eastern, exit code 0.

**Confirmed in game on December 24, 2026.** With the mod installed, the player reported that the game recognizes 5120 x 1440 and that the picture and HUD look right in gameplay. It is released. The aspect ratio setting stays on **Auto**, because the menu has no 32:9 option.

**Patcher 1.1, December 26, 2026, its movie fix is wrong:** movies show cut off on the right half, see [AW-1](#known-issues). Never release it. The same `hid.dll` was meant to give the intros, the movies between missions and the mission titles black sides. Installed copies show **Update mod**. The ratio part is unchanged. If the game closes or complains with it, click **Remove mod**, read the log and go back to the older patcher in `bin/archive/from-game-folders-2026-12-26-evening`. Method and movie list are in [CUTSCENES.md](CUTSCENES.md).

**Patcher 1.3 (`B6864D05`), December 29, 2026, in the game folder. Centered cutscenes are confirmed by the player on December 29, 2026, the rest is not seen.** It holds everything from 1.2 and adds the turret HUD, the upgrade screen, the green edge, the launcher view and the Fullscreen size, see [what 1.3 does](#what-patcher-13-does).

**Not yet confirmed:** whether menus are readable in borderless mode, prerecorded movies, other ratios and a full campaign playthrough. Movie fixes are [needed for 1.0](POLISH-PASS.md). The player wants to play borderless, and the stock menus zoomed in too far to read in that mode.

Target the original Windows Steam campaign, app 209650, build 24781812, `s1_sp64_ship.exe`. The file is 13,877,232 bytes, version 2.0.0.1, SHA-256 `A30A1100F040FF2A248657784ED9CA7173C446614AB4AE5EA24B31BC4CC1FF56`. Steam can allocate a full-size file of zeros while downloading. Never use that file as a baseline.

## Known issues

Reported by the player on December 26 and 27, 2026, at 5120 x 1440. Screenshots are named by date and time and are in Steam's folder for app 209650. An item leaves this list only when the player has seen the fix work.

The player is in the middle of this campaign. Greece was the last mission in the log of December 28.

| Id | Problem | Picture |
| --- | --- | --- |
| AW-1 | **Movies are cut off** (fixed since 1.2, the player confirmed on December 29, 2026 that cutscenes are centered again): black left half, and the left half of the movie stretched over the right half of the screen. Intro and all movies between missions. **Our bug, new in patcher 1.1.** The game takes the picture's share of the buffer from the movie's own width, so it shows only the left 1920 of our 3840 pixels. | `20261226171019`, `20261226171102` |
| AW-2 | (1.2 should fix it) Main menu: the prerecorded scenes behind it are stretched, and the menu items do not line up with the box they belong in. The movies are `sp_menus_bg_main_menu` and `sp_menus_bg_campaign`. | None found |
| AW-3 | (1.3 should fix it) Turret in the first mission: its HUD is stretched and blurry. The player does not want it back in 16:9. If it is too hard, it may wait. | `20261227202111` |
| AW-4 | (1.2 should fix it) Pop-up feeds during play (mission updates, "Incoming message", "Incoming data") are stretched wide. | `20261227202533`, `20261227220113`, `20261227221803` |
| AW-5 | (1.3 should fix it) **Upgrade screen:** items are squeezed and out of place, and the mouse does not match them. Sprint reacts only below and to the right of it, Reload only far to the left. | `20261227203514`, `20261227203709`, `20261227203738` |
| AW-6 | (1.3 should fix it) A green 16:9 frame that should go around the edges of the screen. Seen when the rescue of the president fails, and it stayed on for a long time afterwards. Find out whether it should last that long. | `20261227205657`, `20261227214746` |
| AW-7 | (1.3 should fix it) Homing launcher: its view is a 16:9 box with the game visible beside it. The player finds 16:9 with black sides fitting here, or 32:9 if that causes conflicts. | `20261227231158` |
| AW-8 | (1.3 should fix it) **Fullscreen** stretches the picture and looks horrible. The frame rate setting can be changed only in fullscreen. | None |
| AW-9 | Stutter. Better, but not gone, with `r_videoMemoryScale "0"` and `in_mouse "2"` in `players2\config.cfg`, and with the caching of sun and spot shadow maps turned off in the settings. | None |

**Patcher 1.2, December 28, 2026, `3078CBDD`: replaced by 1.3 before the player saw it, kept in `bin/archive/aw-1.2`.** Its mod file is source file `69D97250`. The confirmed-bad 1.1 is in `bin/archive/aw-1.1`. It changes:

- **AW-1, cut off movies:** the mod now also gives the movie a matching width (`SHOW_WIDTH` in `games/AW/ratio/hid.rs`), and puts the real one back while the library hands out its buffers and closes. `tests/movies64.c` shows the bug with the 1.1 file (16 times "WRONG SHARE") and none with 1.2. `fusion_endlogo`, the big logo after Fusion, was stretched and is now in the list too. Ghosts shows the whole buffer and does not need this. **Do not rebuild the Ghosts `hid.dll` for it,** the confirmed file stays.
- **AW-2, menu backgrounds:** the box behind the menu items is part of the movie, a blurred panel from 5% to 26% of its width. The movie was stretched, the items were not. These movies now keep their real shape at the left edge (`menu_style`), and the right side shows a blurred, darker mirror image. The background of the upgrade screen is centered. The start screen has black sides. **A guess:** that the items stand at the left edge, like the title of the upgrade screen. There is no picture of the main menu.
- **AW-4, feeds:** they are movies too, 850 x 478, with their own frame on black, which the game treats as see-through. They now have the shape they have in the file (`feed_scale`). The game itself draws them about 1.4 times too wide even in 16:9, measured in `20261227220113`, so they end up a little narrower than in the original. The turret's texts ("EMP READY", "REBOOTING SYSTEM") are corrected the same way. `fusion_videolog02`, in the helicopter, is left alone: it may be a screen in the world.
- **AW-9, stutter:** a second button, **Apply fixes for high vram gpus**, sets the four values in `players2\config.cfg` (`games/AW/HighVram.cs`). It copies the file first and can be undone. Installing the mod never touches the settings. Still to do: look for further causes.

### What patcher 1.3 does

The earlier belief that AW-3, 5, 6 and 7 need a drawing layer was wrong. The campaign's whole menu and HUD layout is plain script data in `patch_code_post_gfx.ff` (107 files, LZ4 blocks), on a grid of 1280 x 720 units. Pictures and effects are plain in the level files. The mod file (`games/AW/ratio/hid.rs` with `shared/scene.rs`, SHA-256 `CE2D7D14`) finds these in memory while the game runs, compares a checksum or the exact numbers, and changes only a full match.

| Id | Cause | Change |
| --- | --- | --- |
| AW-3 | The turret HUD is one 1024 x 512 picture (`bls_ui_turret_overlay*`, five of them) pulled over the whole screen. | A wider copy of the picture: the circle stays round, the lines run on to the edges. |
| AW-5 | In `ui/lui/sp_menus/upgrades.lua` the boxes count from the left edge, the soldier stands in the middle. | A changed copy of the layout moves boxes and points by 640 units at 32:9. The mouse areas belong to the same boxes. |
| AW-6 | `vfx/ui/ui_exo_health_overlay_sp`, two sheets in front of the camera that reach 3,393 pixels, the width measured in the pictures. | Doubled in width at 32:9. |
| AW-7 | `ui/lui/sp_hud/stingerm7hud.lua` shows `stinger_hud_full` 1280 units wide. | The layout covers the whole width, with a wider copy of the picture. |
| AW-8 | Borderless uses the desktop's size, Fullscreen the saved `r_mode`, which was `1024x768`. | The installer writes the screen's size into `players2\config.cfg` when the saved one has a different shape. Nothing else in the file changes. |

**AW-6, whether it should last:** the green edge is the healing effect of the exo suit, so it should show while the exo heals. This comes from the effect's name. Why it stayed for so long is not known. The earlier idea that it marks the training simulation was wrong.

**Assumptions to check in the game:** the game reads a layout again when a level loads, so the change is in time. The tilt of the upgrade boxes may be slightly stronger than in 16:9. The points on the mission complete screen move with the same change.

**Where the numbers come from:** the layout record in memory is name, length at +8, buffer at +16. `upgrades.lua` is 61,966 bytes, `stingerm7hud.lua` 1,768. Twelve new constants go in at 0x1EB2 of `upgrades.lua`, their count is at 0xDE0 (244 to 256), 22 places use them, and the 900.0 at 0xD47D moves too. An effect element is 0x140 bytes, its sizes sit at +36 and +40 of each 112-byte sample.

**Tests:** `tests/aw64.sh` at 32:9, 21:9 and 16:9, 12 checks each. `tests/movies64.sh` at 32:9 and 21:9, 48 checks each. The installer: `tests/test-aw.ps1`, 31 checks, and `experiments/movie-fix-tests/hid.ps1`. **`test-aw.ps1` rebuilds the patcher,** so copy `bin/AW` to the game folder again afterwards. For `hid.ps1` the third argument is an older `hid.dll`, not a patcher.

**Seen in the files, not reported and not changed:** `s1_pdrone_player_overlay`, `pdrone_2d_visor` and `hud_ar_visor_overlay` are also full-screen pictures.

**FOV:** the campaign has no slider. The menu files hold one from 65 to 90 (`SliderBounds.FOV` in `ui/lui/cod.lua`), but `ui/lui/advancedvideo.lua` adds it only when `Engine.IsMultiplayer()` is true, and `ui/lui/pcoptions.lua` copies `ui_cg_fov` to and from `cg_fov` under the same check. Switching it on means changing those checks in both files. Whether the campaign then uses `cg_fov` is not known. See the [FOV page](FOV.md). The mod file of the test build found the setting on December 29, 2026 and set 90, so the campaign does have `cg_fov`.

**For AW-3 to AW-7 the player's rule is:** keep the detail, fill our aspect ratio, and do not stretch. No 16:9 box in the middle of the screen.

## How the mod works

`AW-Ultrawide-patcher.exe` adds or removes one file, `hid.dll`, beside the EXE. It never edits the EXE, whose code and data are encrypted on disk. That is why searching the file finds no 16:9 value. Source is in [games/AW](../games/AW).

- **Loading:** the game imports `hid.dll` itself, and ReShade does not use that name. The mod passes every call on to the Windows copy.
- **Checks:** the mod stays idle in any other EXE. It also checks the campaign EXE's version before doing anything.
- **Change:** it waits for the game to unpack its own data, then changes the 16:9 value only if exactly one exists in `.rdata`. Otherwise it changes nothing. It never changes code or the game's protection. Since version 1.1 it also redirects six movie functions in the import table.
- **Log:** `COD-Ultrawide-AW.log`, in the game folder, records the values found and the window size for the first 30 minutes. The released file calls itself "test build 1", the new one "version 1.1".
- **Multiplayer:** it shares this folder. Remove the mod before playing it.
- **Manual removal:** close the game and delete `hid.dll`.

## What the first run showed

The log from the player's run on December 24, 2026 matches the report.

- The game data was already unpacked when the mod looked, 0.3 seconds after loading.
- There was one 16:9 value, at `0x00633E48` from the image base. It was changed to 3.555556 and read back correctly. Four places in the code refer to it.
- The window went from 2515 x 1415 to 5120 x 1351, then to 5120 x 1440. The game's own stored ratio followed each size and ended at 3.555556.
- The config then held `r_fullscreen "1"`, `r_fullscreenWindow "1"` and `r_aspectRatio "auto"`. `vid_width` and `vid_height` still held the old window size.
- Before the mod, the config said `r_mode "5120x1440"` while the game ran in a 2515 x 1415 window. While the game is windowed, `r_mode` is not the size in use.

## Build and test

Rebuild the mod file with `games/AW/ratio/build.ps1`, then the patcher with `build.ps1 -Game AW`. A new mod file needs a new test in the game. Run the installer checks with `tests/test-aw.ps1`. They never touch the game folder, and any warning box fails the test.

The mod file was also run against a small stand-in program with the same data layout. This covered one, no and two matching values, a different EXE version, a different EXE name and data that never unpacks. The stand-in is not in the repository.

## Movies

The installation contains 211 Bink files, including 112 at 1920 x 1080 and 26 at 1280 x 720. Some have square or other unusual sizes, including in-world displays. Avoid a global video conversion. Check the specific movie on screen first.

## What the reports establish

| Source | Evidence and limits |
| --- | --- |
| [Widescreen Gaming Forum test](https://www.wsgf.org/dr/call-duty-advanced-warfare) | Reports native horizontal expansion, an optimized HUD, vertical menu cropping and stretched prerecorded video. The two ultrawide resolutions listed are 2560 x 1080 and 3440 x 1440. Neither establishes 5120 x 1440 behavior. |
| [32:9 gameplay report](https://www.youtube.com/watch?v=Y1IEXR5Ccy8) | The uploader describes native support with an Alt+Tab workaround. A HUD removal mod prevents using this report to assess the stock HUD. |
| [Steam display report](https://steamcommunity.com/app/209650/discussions/0/521643320364865967/) | A player reported missing menu options at 5760 x 1080. That is a wider setup than 32:9. Do not delete settings to reproduce this. |
| [PC port review](https://primagames.com/featured/call-of-duty-advanced-warfare-pc-port-impressions) and [campaign player report](https://steamcommunity.com/app/209650/discussions/0/1743355067114810696/) | The original PC release restricted the FOV slider to multiplayer. Check the installed campaign before assuming the same limitations today. |

## If something still looks wrong

1. Read `COD-Ultrawide-AW.log` first. It shows whether the ratio was changed and which window size the game used.
2. At a stationary campaign checkpoint, aim at a distinct distant landmark. Compare 2560 x 1440 and 5120 x 1440, keeping all other settings the same. Use automatic aspect selection when available. Confirm the 16:9 reference actually renders at 16:9. Use uncropped screenshots without photo mode, aiming down sights, sprinting or an active scripted camera.
3. Match center detail and vertical framing first. The center 2560 columns of the wide capture should resemble the reference. Inspect the outer quarters for actual additional scenery. A stretched image, uniform magnification, black side bars and normal perspective near the edges require different decisions.
4. Repeat while aiming at the same spot. Check reticle alignment, scope shape, weapon and hand clipping, HUD readability, subtitles, menu reachability, real-time scenes and prerecorded video. Record any differences with display mode and after a restart.

## Read-only measurement

Run `python shared/compare_view.py reference.png wide.png` with NumPy and Pillow. The tool measures relative X and Y magnification in several scene regions. It reads both images and writes no files. The measurements assume the same camera and an uncropped frame. Reject weak or ambiguous matches and visually confirm results. It cannot recover absolute FOV from those two frames alone.

- Both scales near 1 with extra scenery at the sides indicate horizontal expansion. Leave the world projection alone.
- X near 2 with Y near 1 at 32:9 suggests a stretched 16:9 image. Check the selected aspect and display scaling before FOV.
- Both scales above 1 suggest loss of vertical view. Check the projection separately from the first-person weapon.
- If the scene matches and only HUD, menus or videos are distorted, isolate the affected layer. A 16:9 movie fits 5120 x 1440 at 2560 x 1440 with 1280-pixel bars on either side.

For a rectilinear camera, preserve vertical framing with `2 * atan(tan(horizontal_reference / 2) * wide_aspect / reference_aspect)`. Use radians internally. A genuine 90-degree horizontal reference at 16:9 would give about 126.87 degrees at 32:9. This is an example, not a proposed game setting. Confirm which convention any engine value uses first.

## Notes on the code

- **`STORED` in `ratio/hid.rs`:** encrypted samples of `.rdata` as they are in the EXE. The first bytes of `.rdata` are plain on disk, so a sample there would never change and the mod would wait until its timeout.
- **`feed_scale`, 0.79:** the game draws the small feeds in a box of about 480 x 256 on a 640 x 480 grid that is stretched over the screen. The file is 850 x 478. So 0.79 = (480 / 640) / (256 / 480) / (850 / 478), and times the screen's ratio it says how much wider the buffer must be.
- **`PAINTINGS`, `side`:** the strip that is repeated to both edges. It is 40 for `stinger_hud_full`, because its fine grid repeats every 40 dots. Another number breaks the grid.
- **`SCRIPTS`:** `moved` changes a number in place. `new` and `users` exist because the layout uses some numbers for other things too, so those places get new constants instead.
- **Constants in a layout** are one type byte, 3 for a number, and a 4-byte float. In `change_extra` the operand of an instruction is 256 plus the index of the constant.
- **`EARLY`:** the list of layouts is in the game's own data, and the game reads a layout when it opens its menus. So the mod looks for it four times a second in the first minute, before the slow search of all memory.
- **`say` and `LINE`** belong to the worker thread only. Code that runs on the game's threads, such as the movie functions and `on_frame`, must use its own `Line`.
- **`players2\config.cfg`** is read and written as code page 28591, one byte per character. Any other encoding can damage names in it.
