# Call of Duty (2003) ultrawide: test build 2

**Build 2 has not been run in the game yet.** Steam version, campaign only. In the December 25, 2026 test, build 1 started and closed normally with the edited game files, but at a 4:3 size: the resolution had to be set in Steam, and the game's own menu lists only 4:3 sizes. So the HUD and view fix has never been seen at 5120 x 1440. Build 2 sets the resolution itself.

## Test

1. Close the game. Copy `bin\COD1-test-installer.exe` over the old one in the `Call of Duty` folder. Open it, check that it says **5120 x 1440**, click **Update mod** (or **Install mod**).
2. Clear any launch options in Steam from build 1. Start the **single player** game as usual.
3. Look: is the main menu sharp, unstretched and complete at the right and bottom edges? Start a mission: compass at the left edge, ammo and health at the right edge, everything round and unstretched?

If something is wrong, send a screenshot and `COD-Ultrawide-COD1.log` from the `Call of Duty` folder. It holds the real picture, window and screen size.

**Undo:** close the game, open the installer, click **Remove mod**.

## What Install does

- Changes `cgamex86.dll` and `uix86.dll`. The originals are saved as `.bak`.
- Changes five lines in `Main\config.cfg`: `r_mode -1`, `r_customwidth`, `r_customheight`, `r_fullscreen 1`, and `r_ignorehwgamma 1`, which players use against a too dark full-screen picture. A copy is saved as `config.cfg.before-ultrawide`.
- If Windows display scaling is above 100%, sets "High DPI scaling: Application" for `CoDSP.exe`, for this Windows user only. Measured at 125%: without it, a 5120 x 1440 window becomes 6400 x 1800, and its right and bottom parts leave the screen.
- Keeps the old values in `COD-Ultrawide-COD1.settings`. Undo puts back only values that are still ours, so key binds and settings changed since then stay.

If the game has never been started, there is no settings file yet. The mod then sets the size at the first start and restarts the picture once.

**In the game:** Options, Graphics, Video Mode now also lists the installed size, for example `5120*1440`. Another mode can be picked there and the size picked again later. "Reset system to defaults" may change it: pick it again, or click **Set size again** in the installer.

**Borderless window** is a box in the installer, off by default. Try full screen first.

**Multiplayer** files are not changed, and nothing is added that they would load. By the players' guides multiplayer has its own settings file, `config_mp.cfg`.

## Is editing the game DLLs the right way?

Yes, together with the settings. The two DLLs are ordinary files that draw the HUD and the menus.

| Way | Result |
| --- | --- |
| **Edit the two campaign DLLs, plus settings** | **Chosen.** Enough for the view, HUD, menu entry and log. Undone byte for byte, no effect on multiplayer or United Offensive |
| Settings only | Players have used `r_mode -1` for years. The HUD stays stretched and the picture is cropped at the top and bottom |
| Own menu file (`.pk3`) | Not needed for the menu entry, and other games in the folder may load it too |
| Extra DLL beside the EXE | Works: Pavlov Fix (MIT, both games) does it. It can also reach movies and subtitles. But it hooks the EXE while it runs, and other games in the folder may load it |
| Edit `CoDSP.exe` | Ruled out. It is packed (PECompact 2) and its loader checks Steam ownership |

Known limits of this way: subtitles and game messages may stay stretched, because the EXE draws them. Menu and loading backgrounds stay stretched. Movies are not changed; players report that they can stay black at custom sizes.

Sources, used for facts only, no code taken and nothing downloaded:
[custom size, and a quarter of the screen missing](https://steamcommunity.com/app/2620/discussions/0/3426690829907295534),
[settings file and native resolution](https://steamcommunity.com/app/2620/discussions/0/2989789048625763846),
[dark full-screen picture](https://steamcommunity.com/app/2620/discussions/0/7119695153862330714),
[guide for the same settings in United Offensive](https://steamcommunity.com/sharedfiles/filedetails/?id=2496034454),
[Pavlov Fix](https://github.com/TGP482/CallofDuty-PavlovFix) (its notes name the scaling and dark picture problems too),
[CoDUO-YAP](https://github.com/Clippy95/CoDUO-YAP) (GPL-3.0, United Offensive only),
[CoDUO FoV Changer](https://github.com/Shady7557/CoDUO-FoV-Changer),
[WidescreenFixesPack, request closed as not planned](https://github.com/ThirteenAG/WidescreenFixesPack/issues/963).

## Checked, on copies only

- 2818 checks of pictures, view, crosshair, scopes, HUD sides, text and menus, against separate calculations and the original DLLs.
- 44 checks of the game start: settings in place or missing, scaling on or off, borderless, never more than one restart.
- 89 checks with the DLLs loaded by Windows: loading, the Video Mode list with the game's own menu file, the log, the start.
- 118 installer checks: every preset, update from build 1, undo, settings file (missing, read-only, in use, changed since, other line ends), damaged and unknown files, window texts.

The DLL code ran in an emulator or a small test program, with a stand-in for the engine. The Windows scaling entry was tested with a stand-in for the registry.

## Only the game can show

- Whether `CoDSP.exe` accepts `r_mode -1` and a 5120 pixel wide picture.
- Whether the Windows setting is enough at 125% scaling, and whether the picture is too dark or too bright.
- How the real engine places text, and whether subtitles are stretched.
- Borderless window, Alt+Tab, performance, ReShade.

## View and HUD

- **View:** the normal 4:3 height of view, with more at the sides. Leave `cg_fov` at 80, do not use the higher values from other guides.
- **HUD:** compass and stance at the left edge; ammo, weapon and health at the right; the rest in the middle. Crosshair and scopes are round, scopes black to both edges.
- Fades and full-screen pictures cover the whole screen. At 4:3 or narrower nothing changes.

## Technical notes

`cgamex86.dll` SHA-256 `6E51C61F...`, base `0x30000000`; `uix86.dll` `DD073804...`, base `0x40000000`.

- Each DLL sends all engine requests through one pointer: `0x300657E8` and `0x40034030`. It now points to `hook_sys` in an added section. `dllEntry` (`0x30022544`, `0x40017E84`) stores the engine's address in our variable instead.
- Picture requests 0x4B, 0x4C, 0x4E (ui 0x23): x and width are scaled by 4:3 divided by the screen ratio, around the centre. Text (0x37, 0x38, ui 0x39, 0x3A) is drawn letter by letter with the game's own fonts. Scene request 0x47: both angles are widened in a copy.
- Other edits in cgame: `0x300119F3` (crosshair), `0x300128B4` (border fill), `0x3001AC5D` (HUD items).
- Menu: the keyword table entry at `0x400347B8` (reader for `cvarFloatList`, `0x40016790`) points to `float_list`, which adds one entry with value -1 to the item for `ui_r_mode`. The game's own Apply copies that to `r_mode`.
- Start of the menu DLL, right after request 0x33: `window.c` writes the log, turns scaling off if the Windows setting is missing, removes the window frame if wanted, and restores the size once if the settings file did not have it. The chosen size is stored behind the mark `COD-ULTRAWIDE-S`.

`mod\*.patch` hold only our code, offsets and new values. Rebuild: `build.ps1 -Stock <folder with the two original DLLs>`. Shared with the United Offensive test build: `text.c`, `uilog.c`, `window.c`, `Settings.cs`.

## Cutscene notes (not part of this build)

In-engine scenes get the wider view too; things parked just outside the 4:3 picture may become visible. Movies go through separate requests that are passed on unchanged.
