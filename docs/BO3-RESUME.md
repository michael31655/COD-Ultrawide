# Black Ops III: pick up here

Written December 25, 2026, about 8:30 PM Eastern, right after picture test 4. Temporary page. Full background: [BO3.md](BO3.md). **Test 4's log, recordings and screenshots have not been looked at yet.**

## Current state

- Picture test 4 is installed: our `d3d11.dll` beside `BlackOps3.exe`. Field of View in the game is 120 (it was 80).
- **Works, confirmed by the player:** full-width 3D picture in the main menu, safehouse and first mission. Nothing vanishes at the sides and it does not feel slower (both said after test 3). The crosshair is right since test 4.
- No crash has been reported in tests 1 to 4.

## Open problems, in the player's words (test 4)

1. "in the main menu there is a noticable delay wwhen opening things before the sides update with what happened in the center"
2. "in the menu when loading the first mition the sides stay loaded with the previous background while the center is black. this is jank" (screenshot)
3. "The noticable lines are still there where you can see a seam seperating whats supposed to be rendered and what our mod is forcing to render, this seam still cuts off icons on screens where it crosses." (screenshot)
4. "i screenshotted where the cutscene still shows the world rendered on the sides"
5. "when in game there is not a delay on the sides however the seam is just really obvious"
6. "in game when i pause you can still see the wworld through the sides which is jank. i screenshotted this as well"

Also: "Crosshairs not squished anymore which is good"

## How test 4 works

- The layer passes Direct3D calls to Windows' own file. It does not read or change the game's code, values or files.
- **3D picture:** cameras in constant buffers of 3024 and 240 bytes get a 32:9 shape. At setting 120 the game's width is kept and the height is cropped.
- **HUD:** everything drawn onto the final picture after one opaque full-screen step is HUD or menu. `hud.h` sorts each step: covers from edge to edge stay full width, floating icons move onto their targets, videos keep 16:9 with black sides, screen-pixel parts (crosshair) are left alone, and the rest is narrowed.
- To sort them, the layer must read the HUD's corner positions from a vertex buffer (`corners_...` in `layer.c`). **If that fails or switches itself off, everything is narrowed as in test 3.** The crosshair does not depend on it.
- F9 turns the fix off and on, F8 only the camera part, F10 records a frame. It also records by itself.

## Best guesses, none checked

1. **Most likely: the position reading did not work in the game.** Seams, cut icons and open sides are exactly test 3's faults, while the crosshair, which does not need the positions, is fixed. The log can settle this.
2. Covers may be drawn in another way in some scenes, for example in several parts, or not quite edge to edge, so the rule misses them.
3. Menus, loading and pause: the sides may show an older or separate picture that the narrowed layer no longer covers (the coordinator's guess). It fits the late sides in the main menu.
4. Icons are only handled while the mouse cursor is hidden. If the game reports it as visible during play, icons are narrowed and cut.

A simple fallback for menus, loading and pause, untried: paint the sides black or stretch the background whenever a menu covers the middle.

## Tried and ruled out

- `hid.dll` value change: crashed after the intro movies. Do not use.
- Mod Tools / Workshop mod: dropped by the player. Cannot fix the main menu and may stop progress from saving.
- Squeezing the whole picture (test 1): black bars, and clicks land elsewhere.
- Only widening the camera (test 2): objects missing at the sides. Solved with Field of View 120.
- Narrowing the whole HUD together (test 3): seams, cut icons, open sides, narrow crosshair.

## Where everything is

| Item | Place |
| --- | --- |
| Source and tests | `experiments/BO3-D3D11-test`: `layer.c`, `hud.h`, `build.sh`, `build-installer.ps1`, `test/run.sh`, `test/installer.ps1`, `test/hud_check.c`, `test/read_hud.py` |
| Built files | `bin` in that folder. Installer SHA-256 `B48B81D9...`, DLL `3F9AB4B2...` |
| Older tests | `archive/test1` to `archive/test4`: source, builds, and recordings in `first-run` |
| Test 4's log and recordings | Copied to `archive/test4/first-run`. The originals are in the game folder and are replaced when the game starts again. |
| Game folder | `steamapps\common\Call of Duty Black Ops III` in the Steam library |
| Player's screenshots | `userdata\<account number>\760\remote\311210\screenshots` in the Steam folder. Test 4's are the ones after 8:20 PM on December 25 (names from `20261225202...`). |
| Save backup | `players - backup 2026-12-25` in the game folder, made before the first Mod Tools test |

## First steps next time

1. Open `archive/test4/first-run/COD-Ultrawide-BO3-layer.log`. Look for `Reading HUD positions` (did it start, or `turned off`?) and the `HUD steps:` lines. A high `not read` count, or 0 `full width`, proves guess 1.
2. Look at the new screenshots and match them to the log by time.
3. If the positions were read, run `test/hud_check.c` over the new `.hud` files and look at `placed` rows in the `.csv` files (1 cover, 2 icon, 3 video, 4 screen pixels) to see which steps were missed.
4. Fix that first. Then do menus, loading and pause, then the main menu's late sides.
5. Run `build.sh`, `test/run.sh`, `build-installer.ps1` and `test/installer.ps1`. Put the installer in the game folder only while the game is closed. Update this page and BO3.md.

## Back to the plain game

1. Close the game, open `BO3-Ultrawide-patcher.exe` in the game folder and click **Remove mod**.
2. In the game, set Field of View back to 80.

## Limits

- Never disable, hide from or get around the game's protection. If the layer sets it off, stop and say so.
- No download goes on GitHub or Nexus Mods until the player says yes.
- Multiplayer and Zombies use the same EXE, so there is a ban risk. Remove the mod before going online.
- Never change files while the game runs, and do not start or close it.
