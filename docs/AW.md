# Advanced Warfare campaign at 32:9

**Confirmed in game on December 24, 2026.** With the mod installed, the player reported that the game recognizes 5120 x 1440 and that the picture and HUD look right in gameplay. It is released. The aspect ratio setting stays on **Auto**, because the menu has no 32:9 option.

**Not yet confirmed:** whether menus are readable in borderless mode, prerecorded movies, other ratios and a full campaign playthrough. Movie fixes are [needed for 1.0](POLISH-PASS.md). The player wants to play borderless, and the stock menus zoomed in too far to read in that mode.

Target the original Windows Steam campaign, app 209650, build 24781812, `s1_sp64_ship.exe`. The file is 13,877,232 bytes, version 2.0.0.1, SHA-256 `A30A1100F040FF2A248657784ED9CA7173C446614AB4AE5EA24B31BC4CC1FF56`. Steam can allocate a full-size file of zeros while downloading. Never use that file as a baseline.

## How the mod works

`AW-Ultrawide-patcher.exe` adds or removes one file, `hid.dll`, beside the EXE. It never edits the EXE, whose code and data are encrypted on disk. That is why searching the file finds no 16:9 value. Source is in [games/AW](../games/AW).

- **Loading:** the game imports `hid.dll` itself, and ReShade does not use that name. The mod passes every call on to the Windows copy.
- **Checks:** the mod stays idle in any other EXE. It also checks the campaign EXE's version before doing anything.
- **Change:** it waits for the game to unpack its own data, then changes the 16:9 value only if exactly one exists in `.rdata`. Otherwise it changes nothing. It never changes code or the game's protection.
- **Log:** `COD-Ultrawide-AW.log`, in the game folder, records the values found and the window size for the first 30 minutes. It still calls itself "test build 1", because the released mod file is the exact one the player tested.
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
