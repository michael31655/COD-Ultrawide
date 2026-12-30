# COD1: Call of Duty (2003), and everything it shares with United Offensive

Builds, hashes and what the player confirmed: `docs/TODO.md`. Evidence words: `AGENTS.md`. Facts here hold for both games unless a game is named. `docs/UO.md` has only what differs.

## Identity
- EXE `CoDSP.exe`, Steam app 2620, build 60145. Only the Steam version is supported and tested, both games; the installer refuses other DLLs. Both games live in the `Call of Duty` folder.
- Edited: `cgamex86.dll` (SHA-256 `6E51C61F...`, base `0x30000000`, HUD and view) and `uix86.dll` (`DD073804...`, base `0x40000000`, menus), backups `.bak`, plus `Main\config.cfg`. Log `COD-Ultrawide-COD1.log`: one per game start, a video restart adds to it.
- The mod calls itself "build 8" in its log; the installer's number is newer. A mod file that did not change keeps its old number.
- Multiplayer has its own files and settings (`config_mp.cfg`, by players' guides) and is not touched. No file is added that any game would load.

## Method
Edit the game's own unpacked DLLs and a few settings lines. Undo is byte for byte.
- **Why not another way:** settings only (`r_mode -1`, used for years) leaves the HUD stretched and crops top and bottom. An own `.pk3` menu is not needed and other games in the folder may load it. An extra DLL works (Pavlov Fix) and can reach movies and texts, but hooks the running EXE and other games may load it. The EXE is off limits: packed (PECompact 2), its loader checks Steam ownership.
- **Resolution** is set by the patcher, because the game lists only 4:3 sizes: `r_mode -1`, `r_customwidth`, `r_customheight`, `r_fullscreen 1`, `r_ignorehwgamma 1` (players use it against a too dark picture), `com_hunkmegs 256`. Steam launch options must be empty (build 1 needed them and started in 4:3 without). The size also appears under Options, Graphics, Video Mode. "Reset system to defaults" may change it: pick it again or click **Set size again**.
- **Windows scaling above 100%:** "High DPI scaling: Application" for the EXE, for this Windows user. Measured at 125%: a 5120 x 1440 window becomes 6400 x 1800 and its right and bottom leave the screen.
- **View:** normal 4:3 height, more at the sides, own `cg_fov` 80. **HUD:** compass and stance at the left edge, ammo, weapon, health at the right, rest in the middle. Crosshair and scopes round, scopes black to both edges. Fades cover the screen. Nothing changes at 4:3 or narrower.
- **Messages and subtitles** have the original's shape, places, sizes and line breaks. Ordinary messages stand at the screen's left edge above the compass. Gone after 5 s, bold ones 8 s, subtitles when the game says so.
- **Crosshair:** the game draws it at a fixed pixel size, tiny at high resolutions. Now as large as at 1024 x 768 (twice the pixels at 1440 lines); the gaps that show the spread are unchanged.
- Old values are in `COD-Ultrawide-COD1.settings`, a full copy in `config.cfg.before-ultrawide`. Undo puts back only values that are still ours. No settings file yet: the mod sets the size at the first start and restarts the picture once.
- SEEN at 5120 x 1440 in short tests, both games: view, HUD, text, crosshair, save by hand, intro movies with black sides, main menu and loading screens in 4:3, FOV.

## Never
- Never unpack or change the EXEs.
- **Never use builds 4:** its memory check used engine request 9 (writes through a pointer) instead of 10 (reads a setting) and crashed both games after every save by hand. The saves were complete.
- **Never release or commit the patched DLLs** that `mod/build.py` writes (`*.patched.dll`, for UO `uo_*.dll` in the work folder): they contain game code. The `.patch` files hold only our code, offsets and new values.
- Do not fill 32:9 with the menu pictures unstretched: it would cut almost two thirds of their height.

## Open issues
None reported, and nothing in the bug report. No hard lines at 16:9 found in the files (2026-12-29).
- **Player looks at:** press nothing at the start, let all intro movies run to their end (a key was pressed in every run, so the fix for movies cut short is not SEEN); mouse on the menu buttons; briefing, death and mission end pictures; pictures before a campaign's first mission. All should be in normal shape with black sides.
- **Not checked:** scopes, mounted guns, later movies, borderless, too dark or too bright, Alt+Tab, performance, ReShade, a full playthrough, in-engine scenes (they get the wider view, things parked outside 4:3 may show). GUESS: the fade at the end of a message (half a second) and the line spacing of bold messages.
- **Known limits:** a few rare messages may stay stretched: those the EXE writes itself. Texts with key names still to be filled in (`[{`) or unusual characters do, they go to the engine as before.

## Movies
COD1 has four: `atvi`, `iw_logo`, `cod_intro` at launch, `cod_end` after Berlin. 512 x 512 squares for a 4:3 screen: 1920 x 1440 with 1600 black on each side.
- **Why they were black, only sound:** wider than 4:3 the engine first fills the screen with black (unless a mission runs) as an ordinary picture, which waits until a picture with another image comes. A movie is drawn at once, so the waiting black lands on top. Happens without the mod too. Pavlov Fix and CoDUO-YAP describe the same.
- **Fix (`mod/movie.c`):** right after the black the engine asks the menu DLL whether a menu covers the screen (`vmMain` command 6). Then the DLL draws one picture without size from another image, which sends the black off first, and gives the movie its 4:3 place (request 0x50). Movies shown by a menu (0x4F, 0x50) get the same.
- **Cut short:** the engine does not clear how far the last movie came; on a fast PC the next `.roq` movie rushes to that point and ends at once. Set to 0 when a movie starts, at `0x0086A4A8` + `0x14C`, only while a movie's name stands at that address.
- `MOVIE_SLOT`: the name, `+0x124` = 1 if the engine started it, 0 if a menu did, `+0x14C` = frame it should be at. After a movie only the first letter of the name is cleared. The engine closes all menus (`set_menu` with 0) when it starts a movie, before it reads the file: that is the moment to clear `+0x14C`. `full_screen` clears it again as a second chance.
- `cgamex86.dll` has a setting `cg_letterbox`; what it does was not checked.

## Full width pictures (`mod/image.c`)
Menu backgrounds, loading pictures, briefings and mission-end screens are made for a full 4:3 screen, 640 x 480 units. Both DLLs ask the engine for a picture by name before drawing, so the mod remembers which number is which name. Menu DLL: every full width picture keeps 4:3 except the plain `white`, `black`, `fadebox`, `BLACKGRAD`, because fades must cover the whole screen. Game DLL: only `levelshots/` (briefings); scopes and other overlays stay as they are. Black sides are drawn at the same height and fade with a briefing. Mouse and buttons already used that 4:3 area. `image_name`: after a video restart the engine can give an old number to another name, so old entries must be cleared.

## Saving at high resolutions
After a save by hand or quicksave the engine takes a picture of the screen: 4 bytes a pixel, 29,491,216 bytes at 5120 x 1440. It must fit in the pool made at the start (`com_hunkmegs`, 128 MB) beside the mission, else `Hunk_AllocateTempMemory: failed`; the save is already written, only its picture is missing. Autosaves take none. By `hunkusage.dat` it is too much for COD1's car ride and dam. The original has the same limit; players solved it with 256 or 512.
- The installer sets 256: enough for the largest mission (119,884,614 bytes) at 7680 x 2160 even if the picture is needed twice. A larger value of the player's stays. SEEN in COD1 only in the training mission, which fits the old 128 MB too: car ride and dam are not tested. The larger pool itself is SEEN in UO's Bastogne.
- Setting lost: the menu DLL sets it again for the next start, and until then the mod leaves the picture out (`shot.c`, `screenshotJPEG savegame`).

## FOV
Only the line `seta cg_fov "N"` in the settings file; no mod file change. SEEN to work. 80 is the game's own default, not 65; it is saved and not cheat protected in the campaign.
- Our hook reads the angle as one of a 4:3 picture, so the number means the same as in later games. At 5120 x 1440: 80 is 131.8 x 64.4 degrees, 95 is 142.1 x 78.6, 105 is 147.9 x 88.7.
- **No line yet:** the game writes it only with the first mission; missing means 80. The installer then adds the line at the end, and undo removes it. Only without a settings file is the slider closed ("Start a mission first"). `InPlace` ignores `cg_fov`, so a change in the game does not bring up "Set size again".
- **Unchanged by it:** aiming (the weapon's `adsZoomFov`, `+0x218`), mounted guns (always 55), camera files (own angle). The DLL stores the mouse factor, view / `cg_fov`, at `0x301257AC` (CODE), so the mouse should turn slower by 80/N while aiming and at mounted guns (16% at 95, 24% at 105; GUESS that the engine uses it so). The gun looks smaller (23% at 95). Below 80, pistols and Panzerfaust (80) widen the view while aiming.
- View function `0x30025200`, table entry `0x30065920`. The Steam option `+set cg_fov` would probably win over the file. `cg_fov` is read only at `0x30025203` and `0x300253CA` and limited to 1 to 160. No script, menu or start file of the campaign sets it (`hex.cfg`, `kewk.cfg`, `theendlesswinter.cfg` are developer files nothing runs). In multiplayer it is cheat protected. In the tank it probably keeps the chosen number (GUESS).

## Code facts
Paths inside `games/COD1`. `text.c`, `msg.c`, `cross.c`, `shot.c`, `uilog.c`, `window.c`, `movie.c`, `image.c`, `Settings.cs` are copies in both games, not links: change both. `Sizes.cs` also in COD2.
- **Hook:** each DLL sends all engine requests through one pointer, `0x300657E8` and `0x40034030`, now to `hook_sys` in an added section. `dllEntry` (`0x30022544`, `0x40017E84`) stores the engine's address in our variable instead.
- **Requests:** numbers differ between the DLLs. cgame: 9 writes through a pointer, 0x39 translates a text name, 0x4B, 0x4C, 0x4E pictures, 0x37, 0x38 text, 0x47 scene, 0xF9 console command. Menu: 9 reads a setting, 0x23 picture, 0x39, 0x3A text. Pictures: x and width are scaled by 4:3 / screen ratio around the centre. Text is drawn letter by letter with the game's fonts.
- **`scene`:** the horizontal angle in the game's own copy must stay the 4:3 one, because mouse speed and crosshair use it. Only the vertical angle is written back, and a view drawn twice must not be widened twice.
- **Crosshair, `cross.c`:** the two sizes in the weapon data (`0xF0` and the next) are raised while the crosshair function runs and put back after. The gun in hand and a mounted gun can share one record: raise each size only once. `crosshair` / `w_crosshair` works from the screen centre in real pixels: do not squeeze its pictures again (`g_raw`, `raw`). One kind of scope uses the same field but scales it itself, so `cross_scope` gives the scope function (`0x3000F770`) the originals.
- **Messages, `msg.c`:** texts arrive with requests 2 (message), 3 (bold), 4 (subtitle with a time) and are kept in our lists; 0x1C, 0x1D, 0x1F, which draw the engine's lists, give place and transparency. The engine still draws its own lists too: they hold the texts left to it. Places, sizes and breaks were measured in screenshots of the original.
- **`text.c`:** `pick` copies the font rule of the menu DLL. Font 5, the console font, needs a fixed cell width, because the game places such text by count times width.
- Other cgame edits: `0x300119F3` crosshair, `0x3001001E` scope, `0x300128B4` border fill, `0x3001AC5D` HUD items.
- **Video Mode entry:** keyword table entry `0x400347B8` (reader for `cvarFloatList`, `0x40016790`) points to `float_list`, which adds an entry with value -1 to the item for `ui_r_mode`; the game's Apply copies it to `r_mode`.
- **Start, `window.c`** (right after menu request 0x33): log, scaling off if the Windows setting is missing, frame removed if wanted, size restored once if the settings lost it. Turning scaling off while the game runs does not repair an existing window: it needs one video restart.
- **The game loads the menu DLL again at every video restart,** so its variables are lost. Kept outside: settings `uw_tried` (stops an endless restart) and `uw_pool` (the pool this run really has), and an environment variable named like the log file (one log per start). `com_hunkmegs` counts only from the next start: use `uw_pool` to know what fits now.
- A mode picked in the menu leaves `r_customwidth` and `r_customheight` alone: that is how `window_start` tells the player's choice from lost settings.
- The size and borderless choice stand behind the mark `COD-ULTRAWIDE-S`.
- **Installer:** read and write the settings file with code page 28591, one byte per character; any other encoding can change key binds and names. If a setting stands there twice, the game uses the last. The record of old values is written before the settings file. Records of builds 2 and 3 have five settings, without `com_hunkmegs`, and must stay readable. `Publish`: see `File.Replace` in `docs/SHARED-CODE.md`. A screen of another wide size gets its own line "this screen": wider than 16:9, at most 32:9.
- **`build.py`** links the code twice, one megabyte apart; words that differ need a relocation. The game's own addresses must be moved by the same amount in the second link. The added code has no imports, C runtime or static constructors: it finds Windows functions through the game DLL's own `GetModuleHandleA` and `GetProcAddress` slots. The two games' `.patch` formats differ, and so do the readers; in COD1 the installer copies the old relocation table from the original DLL.

## Build, test, log
- After a change in `mod/*.c`: `games/COD1/build.ps1 -Stock <folder with the two original DLLs>` (Python, MSYS2 GCC), which then calls the main `build.ps1`. **Without `-Stock` it packs the old `.patch` files without a warning.** Installer only: `.\build.ps1 -Game COD1`.
- `build.ps1` deletes its work folder, but the tests need the patched DLLs and `.sym` files: run `build.py <stock> <output>` directly. Use each game's own `emu.py`, the `.sym` formats differ. Python needs `unicorn`.
- `test_draw.py`, `test_more.py` (COD1 only), `test_msg.py`: `<stock> <build> <fonts>` (folder with the game's `fontImage_NN.dat`). `test_image.py <build> <stock>`. `test_window.py <build>`. `test_movie.py <build> <original menu DLL>`: **without that file it silently skips the comparison with the original.**
- `load.ps1 -Menu <ui/options_graphics.menu>` loads the DLLs in Windows. `installer.ps1 -Build1 <folder with both DLLs, their .bak and config.cfg as build 1 left them>`. `fov.ps1`. `view.ps1 -Stock <folder> -Built <folder> -Work <folder>` loads the original and our cgame DLL and checks view, mouse factor, crosshair, aiming and mounted guns at FOV 65 to 105 in six sizes.
- A test must replace `Settings.ReadLayer`, `WriteLayer`, `ScalingInUse` and `Game.Screen` first, else it reads or writes the real registry and depends on the screen.
- Last: 4478 drawing, 558 message, 58 start, 89 load, 12314 full width picture, 580 movie, 137 installer, 7920 view, 208 FOV checks, 0 failed. The DLL code ran in an emulator or small test program with a stand-in for the engine; the Windows scaling entry was only simulated. Same for UO.

Log: desktop, window and picture size, `Wanted width`, `r_mode`, `cg_fov`, `Memory pool`; `Settings were not in place. Setting them and restarting the video once.`; `Windows scaling was on. Restarting the video once.`; `Frame removed`; per movie `Movie seen after milliseconds` or `Movie not seen on the screen`, `Brightest point on the left side` (0 = black), `Movie over after milliseconds`, `A key or button was pressed meanwhile`.

Facts, not code, came from [custom size](https://steamcommunity.com/app/2620/discussions/0/3426690829907295534), [native resolution](https://steamcommunity.com/app/2620/discussions/0/2989789048625763846), [dark picture](https://steamcommunity.com/app/2620/discussions/0/7119695153862330714), save error ([1](https://steamcommunity.com/app/2640/discussions/0/1747895668024421704), [2](https://steamcommunity.com/app/2640/discussions/0/1692669912388355199)), [CoDUO FoV Changer](https://github.com/Shady7557/CoDUO-FoV-Changer), [Pavlov Fix](https://github.com/TGP482/CallofDuty-PavlovFix) (MIT), [CoDUO-YAP](https://github.com/Clippy95/CoDUO-YAP) (GPL-3.0). WidescreenFixesPack [closed the request](https://github.com/ThirteenAG/WidescreenFixesPack/issues/963).
