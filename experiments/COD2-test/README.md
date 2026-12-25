# Call of Duty 2 (2005) campaign test build

Test build, not released and not yet run in the game. It is not part of the project's `build.ps1` or `release.ps1`. Do not offer it as a download until the player has tested it.

## Method: file edit, not a DLL

The tool changes two stored numbers in one file, `gfx_d3d_x86_s.dll`, and backs it up first.

| Option | Verdict |
| --- | --- |
| Settings only | Not enough. `r_aspectRatio` offers only Auto, Standard, Wide 16:10 and Wide 16:9, and Auto treats every wider screen as 16:9. |
| **Edit `gfx_d3d_x86_s.dll`** | **Chosen.** The file is not packed or signed, and the ratio is set in one place in it. The original is saved as `.bak`, and Steam's file check can also restore it. `d3d9.dll` stays free for ReShade. |
| Proxy DLL (`d3d9.dll`) | Would work for the same number, but it runs extra code in the game, takes the name ReShade uses and gains nothing here. |
| Edit `CoD2SP_s.exe` | Ruled out. See below. |

**The EXE is off limits.** `CoD2SP_s.exe` is packed with PECompact 2, and its loader also contains a Steam ownership check. The project does not strip or defeat protection, so the EXE's code was not read and is not changed. During identification the loader ran once in an emulator, on a copy, up to the first call of that check. The check was not answered or skipped, and no unpacked code was saved.

This matters because the HUD is laid out by code in the EXE, not in a separate file. The EXE's side of the HUD and field of view is therefore **inferred** below.

## What it changes

| | Ratio | Model detail |
| --- | --- | --- |
| Place | File `0x116F4`, VA `0x100116F4` | File `0x19BF90`, VA `0x1019BF90` |
| Stock | `39 8E E3 3F` (16:9) | `00 00 00 60 18 57 E6 3F` (40 degrees, in radians) |
| 32:9 | `39 8E 63 40` | `97 0A 2D 45 DD 88 F0 3F` |

**Ratio.** `0x10011670` sets the picture ratio. Auto works out `16 * height / width`, rounded, and anything below 10 uses this one number. Wide 16:9 uses it too. The function then stores `height * ratio / width`, the shape of one pixel. At 5120 x 1440 that is 0.5 in the stock game and 1.0 with the patch.

**Model detail.** `0x10025BA1` lowers model detail as the view gets wider, compared with a 40 degree half angle. With the ratio alone, distant models would lose detail and disappear at half the 16:9 distance. The second number keeps the 16:9 distances. It has one reference, `0x10025BB6`.

**Why this should also fix the HUD (inference).** `0x10013300` hands the EXE 11 values, including the size, the ratio and the pixel shape. The game's own `ui/menudefinition.h` describes HUD positions as the "left edge of a 4:3 screen", the left and right "viewable" edges, and full screen. Menu pictures are 896 x 480 units on a 640-unit canvas, which only makes sense if the game keeps units square on wide screens. With a pixel shape of 1.0, one unit should be 3 x 3 pixels at 5120 x 1440 instead of 6 x 3.

HUD items attached to the left and right should sit at the far edges of the screen.

## Checked

- **Installer:** 38 checks on copies, 0 failed. All five presets, switching, byte-for-byte restore, unknown files, foreign or missing backups, locked and read-only files, and every screen's text. No window was shown.
- **Renderer code:** 19 checks for each of the five presets, 95 in total, 0 failed. The two functions ran in an emulator from stock and patched copies at 640 x 480, 1920 x 1080, 3440 x 1440 and 5120 x 1440.
- **Screen modes:** Direct3D 9 on the player's PC lists 189 modes, including 5120 x 1440 at 120 Hz and below. The renderer has room for 256.

## Not checked

- **Anything in the real game:** whether it starts with the edited file, and how the picture and HUD look.
- **Whether the EXE checks this file.** If the game refuses to start or closes itself, restore the original and stop there.
- **Field of view.** It should show more at the sides with the same height. The public [cod2wide](https://github.com/0xtRx/cod2wide) notes imply this for 32:9, but that is another person's report.
- **Scope view, damage effects and fades.** They are drawn by the EXE. They should cover the whole screen.
- **Menu backgrounds.** Many are drawn 896 units wide, about 2,688 pixels at 5120 x 1440, so the sides may be empty.
- **Rendering limits.** cod2wide's notes describe objects disappearing at very wide views when detail distances are raised too far.

## Player test

1. Copy `bin/COD2-test-installer.exe` into the Call of Duty 2 folder, beside `CoD2SP_s.exe`.
2. **Without the patch first:** start the campaign from Steam. In the graphics options pick 5120x1440 and set the aspect ratio to **Auto**. Start a mission, take a screenshot and close the game.
3. Open the installer, keep **32:9** and click **Apply patch**.
4. Start the same mission and take a screenshot from the same spot.
5. Aim down a scoped rifle, take damage, die once and load a save.
6. Look at the main menu, the pause menu and the mission select screen.

| Look at | Right | Wrong |
| --- | --- | --- |
| Compass, bottom left | Round | An oval, twice as wide as tall. Expected without the patch |
| World | Same height as before, more at the sides | Zoomed in, with the top and bottom cut off |
| Scope, damage, fades | Cover the whole screen | A picture in the middle with the game visible beside it |
| Menu sides | Filled or black | Flicker or leftover pictures |
| Distant trees and buildings | As before | Popping in and out, or missing |

**Report:** the two screenshots, anything in the Wrong column, and the exit code from Steam's `logs/gameprocess_log.txt` if the game closes itself.

**If the picture is the wrong size:** the game has no DPI setting, and the player's display is at 125%, so Windows reports the desktop to it as 4096 x 1152. Exclusive fullscreen should not be affected. If it is, open the properties of `CoD2SP_s.exe`, then **Compatibility** > **Change high DPI settings**, and set the override to **Application**.

## Undo

Close the game, open the installer and click **Restore original**. The `.bak` file stays. Verifying the game files in Steam also restores the original.

Choose the preset that matches the resolution in use. A 32:9 patch at 1920 x 1080 gives a distorted picture.

## Borderless

The game has none. `r_fullscreen 0` opens a window with a title bar. The window style is one number in the same file (`0xC80000` at VA `0x10012B16`), so a borderless option looks possible, but it would also need the DPI override above. It is not built.

## Multiplayer

`gfx_d3d_mp_x86_s.dll` is a separate file and is never touched. That multiplayer uses only that file is inferred from its name.

## Cutscenes (notes only)

All seven movies, such as `cod_intro.roq` and `movie_africa.roq`, are RoQ files stored as 512 x 512 squares, so the game must stretch them to some shape. How they are placed on screen is decided in the EXE, so whether they stretch must be seen in the game. The cod2wide notes say briefing photos stretch across the screen.

## Files

- `COD2-test.cs`, `build.ps1`: the installer. It uses a generated copy of `shared/Menu.cs`, and `shared/Backup.cs` as it is.
- `test/installer.ps1 -Stock <original DLL> -Work <empty folder>`: file handling. It leaves `patched-0.bin` to `patched-4.bin` for the next test.
- `test/renderer.py <original DLL> <patched copy> <width> <height>`: the renderer code. Needs `pip install unicorn pefile`.

No code was copied from cod2wide (MIT license). Its page pointed to the ratio function and the detail scaling, and both were then confirmed in the installed file.
