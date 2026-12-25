# Call of Duty (2003) ultrawide: test build

**Not yet run in the game.** Everything below was checked on copies only. Steam version, campaign only.

## Verdict: edit the two campaign DLLs, not the EXE and not with an extra DLL

| Option | Result |
| --- | --- |
| Settings only | Sets the resolution, but the HUD stays stretched and the picture is cropped at the top and bottom |
| Edit `CoDSP.exe` | Ruled out. It is packed (PECompact 2) and its loader checks Steam ownership, so it stays as it is |
| Extra DLL beside the EXE | Would also load into multiplayer and United Offensive, and can clash with ReShade |
| **Edit `cgamex86.dll` and `uix86.dll`** | **Chosen.** Ordinary unpacked files that draw the HUD and the menus. Backed up first, undone byte for byte |

Steam's "Verify integrity of game files" will put the originals back. That is harmless: install again.

## What it changes

- **Picture:** keeps the normal 4:3 height of view and adds width at the sides. Leave `cg_fov` at 80. Do not add the wider `cg_fov` that other guides suggest, because both would add up.
- **HUD:** right proportions. Compass and stance sit at the left edge; ammo, weapon and health at the right edge; the rest is centred.
- **Crosshair and scopes:** round, with the scope's black area reaching both screen edges.
- **Fades and full-screen pictures:** still cover the whole screen. Menu and loading backgrounds are therefore stretched.
- **Menus:** right proportions, centred.

The mod reads the resolution from the game, so the files are the same for every preset. The preset only decides which launch options are shown. At 4:3 or narrower it changes nothing.

## Player test (about 10 minutes)

1. Close the game. Copy `bin\COD1-test-installer.exe` into the `Call of Duty` folder, beside `cgamex86.dll`, and open it.
2. Pick **32:9 | 5120 x 1440**, click **Install mod**, then **Copy launch options**.
3. In Steam, open the game's Properties and paste into Launch options:
   `+set r_mode -1 +set r_customwidth 5120 +set r_customheight 1440`
4. Start the **single player** game. Does it start, and does it fill the screen at 5120 x 1440?
5. Main menu: is the text sharp and unstretched, and does the mouse pointer hit the buttons?
6. Start the first mission. Check the compass (round, left edge), ammo and health (right edge), crosshair, hint texts and the pause menu.
7. Aim down the sights, and use a scoped rifle when you get one: is the circle round and black to both edges?
8. Save, load that save, and check the HUD again.

Do not change Video Mode in the game's options: its list has only 4:3 sizes.

**If the picture is too large or cut off** (Windows is at 125%): right-click `CoDSP.exe`, Properties, Compatibility, Change high DPI settings, tick "Override high DPI scaling behavior", choose Application.

**Windowed:** once the first test works, add ` +set r_fullscreen 0`. Whether that window has a border is unknown.

**Report:** which step failed, a screenshot, and the exact text of any error. If the game does not start, click **Remove mod** and try again with the same launch options. That shows whether the mod or the resolution is the cause.

## Undo

Close the game, open the installer, click **Remove mod**, and clear the Steam launch options. The game may remember the custom size: pick a Video Mode under Options. The `.bak` files can stay or be deleted after that.

## Known limits

- **Game messages and possibly subtitles stay stretched.** The game DLL hands these lines to the EXE, which draws them. Only the EXE decides their font and size.
- Movies are drawn by the EXE and are not changed. Players report that they can break at custom resolutions.
- Steam launch options may also apply to multiplayer. Clear them before playing it. Multiplayer files are not changed.

## Checked

- 632 checks: pictures, fills, rotated pictures, damage marker and field of view at 8 sizes, against separate calculations and the original DLL.
- 2186 checks: crosshair, scopes, HUD sides, text and menus at 5 wide sizes, against the original DLL at 4:3. Three 4:3 or narrower sizes send exactly what the original sends.
- 60 installer checks: every preset, undo, unknown, foreign, damaged, locked and read-only files, half-installed state, window texts.
- 4 checks: Windows loads both changed DLLs at their usual address and at another one.
- Six deliberate mistakes in an earlier build of the mod code were all caught by the tests.

These run the DLL code in an emulator with a stand-in for the engine.

## Not checked

- Whether the game accepts the edited DLLs.
- Whether this Steam version accepts `r_mode -1`. The settings exist in the game's own files; that value comes from player reports.
- How the real engine places text. The tests assume the usual rule for this engine family.
- Windowed mode, the 125% scaling, performance, ReShade, and any other game version.

## Technical notes

Addresses are for `cgamex86.dll` (SHA-256 `6E51C61F...`) and `uix86.dll` (`DD073804...`).

- Each DLL sends all drawing requests through one pointer: `0x300657E8` (cgame) and `0x40034030` (ui). It now points to `hook_sys` in an added section, which corrects x positions and widths and passes the request on. `dllEntry` (`0x30022544`, `0x40017E84`) stores the engine's address in our variable instead.
- Picture requests 0x4B, 0x4C, 0x4E (ui 0x23): x is scaled by 4:3 divided by the screen ratio, around the centre. Anything covering the full width is left alone.
- Text requests 0x37, 0x38 (ui 0x39, 0x3A): drawn glyph by glyph with the game's own fonts. If the font cannot be matched, the engine draws it as before.
- Scene request 0x47: both view angles are widened in a copy. The game's own horizontal value stays at 4:3, so aiming and crosshair spread stay right.
- Other edits in cgame: the crosshair call `0x300119F3`, the border fill call `0x300128B4`, and the HUD item function pointer at `0x3001AC5D`.
- The preset number is stored in the last 4 bytes of each file, which Windows does not load.

`mod\*.patch` hold only our code, offsets and new values. To rebuild: `build.ps1 -Stock <folder with the two original DLLs>`. Tests: `test\*.py` (need Python with `unicorn`) and `test\*.ps1`. `text.c` is shared with the United Offensive test build.

## Cutscene notes (not part of this build)

- In-engine scenes use the same scene request, so they get the wider view too. Things parked just outside the 4:3 picture may become visible.
- Movies go through separate requests that this build passes on unchanged.
