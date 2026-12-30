# UO: Call of Duty United Offensive (2004)

**Read `docs/COD1.md` first:** same engine, method, rules, open points and shared source. Only differences are here. Paths inside `games/UO`.

## Identity
- EXE `CoDUOSP.exe` in the same `Call of Duty` folder, Steam app 2640, build 1024, packed with PECompact 2, Steam ownership check: never unpack or change.
- Edited: `uo_cgamex86.dll` (SHA-256 `38F65A0D...`, base `0x30000000`), `uo_uix86.dll` (`DD1C3632...`, base `0x40000000`), settings `uo\uoconfig.cfg` (copy `uoconfig.cfg.before-ultrawide`, old values `COD-Ultrawide-UO.settings`). Log `COD-Ultrawide-UO.log`.
- Multiplayer has its own `uo_ui_mp_x86.dll`, `uo_cgame_mp_x86.dll` and, by players' guides, `uoconfig_mp.cfg`. An own `.pk3` menu would be loaded there too, and the load order cannot be checked without the EXE: one more reason against it.

## What differs in the game
- HUD: compass, stance, **tank display and objectives** at the left edge; ammo, **weapon list** and health at the right; hints and crosshair in the middle. Default view at 32:9 about 132 degrees.
- The unmodified game does not list 5120 x 1440. "Reset system to defaults" runs `setRecommended` in the EXE.
- **Save picture:** by `hunkusage.dat` 5120 x 1440 is too much for eight missions: both Bastogne, both Sicily, Foy, Ponyri, Trenches, the second Kharkov. SEEN: with build 5 a save by hand in Bastogne works, where build 3 had stopped with the memory error.
- **Movies:** seven: `atvi`, `gmi_logo`, `coduo_intro` at launch, then `coduo_british`, `coduo_american`, `coduo_russian`, `coduo_outro`. UO's own movies are `.bik`, need no "cut short" fix (which writes at `0x00877558` + `0x14C`) and ignore the volume setting (not changed). Intro movies SEEN, later ones not.
- **FOV:** the closing scene of the last mission sets 80.

## Open issues
As COD1, and:
- FOV after the closing scene of the last mission.
- Missions **Foy** and **Train Bridge**: another mod has [crash reports](https://github.com/Clippy95/CoDUO-YAP/issues/35) with no known cause. Other players cured freezes by [lowering World Dynamic Light Quality](https://steamcommunity.com/app/2640/discussions/0/4811511685067295205).

## FOV
As COD1. View function `0x3002CC20`, table entry `0x3006DE00`, `adsZoomFov` and `turret_fov` at `+0x274`; a gun's own `turret_fov` counts if it is 30 to 99 (`ptboat_turret` 30), else 55. UO does not take the number from `Main\config.cfg`. `cg_fov` is read only at `0x3002CC21` and `0x3002D008`; mouse factor at `0x30275F38`, sent with request 0x57. Mounted guns: flags `0x6000` at `0x3026DA58`. Flag `0x100000` (the player's tank, GUESS) keeps `cg_fov` while aiming; how the tank's sight looks at 105 is unknown.
- **`kharkov2.gsc` sets 80** when the closing scene starts and ends and does not put the old number back, so every mission afterwards runs at 80 until the slider is used again. No other script sets it. Rejected: letting our DLL put the number back. It needs a new build of a confirmed file and cannot tell the script's 80 from the player's. The installer says the FOV was changed and can set it again; **Remove mod** then leaves 80.

## Code facts
- Engine pointers `0x3006E980` and `0x4003AA58`. `dllEntry` (`0x30029EE0`, `0x40018560`) jumps to our code in an added section, which puts `hook_sys` in that pointer.
- Pictures 0x4B to 0x4E (menu 0x23): x and width divided by K = screen ratio / (4/3), around the centre. Scene 0x47 only for the player's view at `0x30275EB0`. Console command is 0xFB (0xF9 in COD1).
- Crosshair sizes in the weapon data at `0x110` and the next. Scope function `0x300110B0`. `pick` in `text.c` reads the font rule at `0x40008080`.
- Other cgame edits: `0x30013363` crosshair, `0x30011942` scope, `0x3001338C` weapon list, `0x300133A5` objectives, `0x30022152` HUD items. HUD items 20 and 84 to 91 go left; 5, 6, 19, 70, 79 to 83 and 93 go right.
- Video Mode: keyword table entry `0x4003A828` (reader `0x40016DE0`).

## Build and test
- `games/UO/build.ps1 -Stock <folder>`; `build.py <stock> <gcc bin> <output>` (one argument more than COD1; unlike COD1's it also overwrites `mod/*.patch`, even when run only for the tests). Installer only: `.\build.ps1 -Game UO`.
- Tests as COD1, without `test_more.py`, plus `shared-folder.ps1` (both installers in one folder, every order of install and removal, also over build 5 of either). In `installer.ps1`, `-Build1` is an older installer and optional.
- Last: 8261 drawing, 558 message, 58 start, 89 load, 12314 full width picture, 580 movie, 112 installer, 72 shared folder, 16284 view, 220 FOV checks, 0 failed. Seven deliberate mistakes in menu, log and start code were all caught.

More facts from [settings file names and wrong size in the menu](https://csenger41.blogspot.com/2016/08) and [the same settings for UO](https://steamcommunity.com/sharedfiles/filedetails/?id=2496034454).
