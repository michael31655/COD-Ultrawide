# Call of Duty: United Offensive ultrawide: test build

**Not yet run in the game.** Everything below was checked on copies only. Steam version, campaign only.

## Verdict: edit the two campaign DLLs, not the EXE and not with an extra DLL

| Option | Result |
| --- | --- |
| Settings only | Sets the resolution, but the HUD stays stretched and the picture is cropped at the top and bottom |
| Edit `CoDUOSP.exe` | Ruled out. It is packed (PECompact 2) and its loader checks Steam ownership, so it stays as it is |
| Extra DLL beside the EXE | Would also load into the original game and into multiplayer with PunkBuster, and can clash with ReShade |
| **Edit `uo_cgamex86.dll` and `uo_uix86.dll`** | **Chosen.** Ordinary unpacked files that draw the HUD and the menus. Backed up first, undone byte for byte |

Steam's "Verify integrity of game files" will put the originals back. That is harmless: install again.

## What it changes

- **Picture:** keeps the normal 4:3 height of view and adds width at the sides. At 32:9 the default view becomes about 132 degrees wide. Leave `cg_fov` at 80. Other guides suggest a higher `cg_fov`; do not combine that with this mod.
- **HUD:** right proportions. Compass, stance, tank display and objectives sit at the left edge; ammo, weapon name, weapon list and health at the right edge; hints and the crosshair stay in the middle.
- **Scopes:** round, with the scope's black area reaching both screen edges.
- **Fades and full-screen pictures:** still cover the whole screen. Menu and loading backgrounds are therefore stretched, as in the original.
- **Menus:** right proportions, centred.

The mod reads the resolution from the game, so the preset only decides which launch options are shown. At 4:3 or narrower it changes nothing.

## Player test (about 10 minutes)

1. Close the game. Copy `bin\UO-test-installer.exe` into the `Call of Duty` folder, beside `uo_cgamex86.dll`, and open it.
2. Pick **32:9 | 5120 x 1440**, click **Install mod**, then **Copy launch options**.
3. In Steam, open the Properties of **Call of Duty: United Offensive** and paste into Launch options:
   `+set r_mode -1 +set r_customwidth 5120 +set r_customheight 1440`
4. Start the **single player** game. Does it start, and does it fill the screen?
5. Main menu: is the text sharp and unstretched, and does the mouse pointer hit the buttons?
6. Start the first mission. Check the compass (round, left edge), ammo and health (right edge), weapon list, objectives, crosshair, hint texts and the pause menu.
7. Aim down the sights, and use a scoped rifle or binoculars when you get them: round, and black to both edges?
8. Save, load that save, and check the HUD again. In a later tank mission, check the tank display at the left.

Do not apply a Video Mode in the game's options: its list replaces the custom size.

**If the picture is too large or cut off** (Windows is at 125%): right-click `CoDUOSP.exe`, Properties, Compatibility, Change high DPI settings, tick "Override high DPI scaling behavior", choose Application. The EXE declares no DPI support, so this step may well be needed.

**Windowed:** once the first test works, add ` +set r_fullscreen 0`. Whether that window has a border is unknown.

**Report:** which step failed, a screenshot, and the exact text of any error. If the game does not start, click **Remove mod** and try again with the same launch options. That shows whether the mod or the resolution is the cause.

## Undo

Close the game, open the installer, click **Remove mod**, and clear the Steam launch options. The game may remember the custom size: pick a Video Mode under Options. After that the `.bak` files can stay or be deleted.

## Known limits

- **Game messages and subtitles stay stretched.** The game DLL hands these lines to the EXE, which draws them. Their font, size and fading are decided there. Drawing them in the DLL instead would mean guessing those, and could lose messages.
- Movies are not changed. See the cutscene notes.
- Steam launch options may also apply to United Offensive multiplayer. Clear them before playing it. Multiplayer files are not changed.

## Together with the original game

Both games share one folder. The original campaign's test build changes `cgamex86.dll` and `uix86.dll`; this one changes only `uo_cgamex86.dll` and `uo_uix86.dll`, with backups `uo_cgamex86.dll.bak` and `uo_uix86.dll.bak`. The two installers were run in one folder in both orders without affecting each other. That `CoDUOSP.exe` loads the `uo_` files is inferred from their names and contents. If it loaded the others instead, this mod would simply do nothing.

## Checked

- 7440 checks, 0 failed: pictures, fills, turned pictures, field of view, crosshair, five scope types, 16 HUD items, weapon list, objectives, text and menus. Nine screen sizes, plus 5120 x 1440 with the DLL at another address. The reference is the original DLL on a 4:3 screen of the same height; field of view and text are worked out separately.
- Two of the 16 HUD items, the tank barrel (91) and friendly tanks (89), drew nothing in this set-up. The drawing helpers they use were checked.
- Eight deliberate mistakes in the mod code: all caught by these tests.
- 60 installer checks, 0 failed: every preset, undo, unknown, foreign, damaged, locked and read-only files, half-installed state, window texts.
- 6 checks with the original game's installer in the same folder, 0 failed.
- 4 checks, 0 failed: Windows loads both changed DLLs at their usual address and at another one.

The drawing tests run the DLL code in an emulator with a stand-in for the engine.

## Not checked

- Whether the game accepts the edited DLLs.
- Whether this Steam version accepts `r_mode -1`. The settings `r_mode`, `r_customwidth` and `r_customheight` are in the game's own files; the value -1 comes from player reports.
- How the real engine places text: font choice, shadow, and the fixed letter width of the console font are inferred from the DLLs and the engine family.
- Borderless or windowed mode, the 125% scaling, performance, ReShade, and any other game version.

## Technical notes

Addresses are for `uo_cgamex86.dll` (SHA-256 `38F65A0D...`, base `0x30000000`) and `uo_uix86.dll` (`DD1C3632...`, base `0x40000000`).

- Each DLL sends all engine requests through one pointer: `0x3006E980` (cgame) and `0x4003AA58` (ui). `dllEntry` (`0x30029EE0`, `0x40018560`) now jumps to our code in an added section, which keeps the engine's address and puts `hook_sys` in that pointer.
- Picture requests 0x4B, 0x4C, 0x4D, 0x4E (ui 0x23): x and width are divided by K = screen ratio / (4/3), around the centre. Anything covering the full width is left alone. Thin menu lines stay at least one pixel wide.
- Text requests 0x37, 0x38 (ui 0x39, 0x3A): drawn letter by letter with the game's own fonts. If the font cannot be matched, the engine draws the text as before.
- Scene request 0x47, only for the player's view at `0x30275EB0`: both angles are widened in a copy. The game's own horizontal value stays at 4:3, so mouse speed, crosshair spread and screen positions stay right.
- Other edits in cgame: the calls at `0x30013363` (crosshair and scope), `0x3001338C` (weapon list), `0x300133A5` (objectives), and the HUD item function pointer at `0x30022152`.
- Screen edges: HUD items 20 and 84 to 91 go left; 5, 6, 19, 70, 79 to 83 and 93 go right.
- The last 4 bytes of each file hold the preset number. Our code does not use them.

`mod\*.patch` hold only our code, offsets and new values. To rebuild: `build.ps1 -Stock <folder with the two original DLLs>`. Tests: `test\test_draw.py` (needs Python with `unicorn`, and the font files from the game's pk3) and `test\*.ps1`. `text.c` is shared with the COD1 test build; `emu.py`, the installer and its test are adapted from it.

## Cutscene notes (not part of this build)

- In-engine scenes use the same scene request, so they get the wider view too. Things parked just outside the 4:3 picture may become visible.
- Movies go through separate requests that this build passes on unchanged. Players report that movies can break at custom resolutions.
