# BO3: Black Ops III (2015)

Builds, hashes and what the player confirmed: `docs/TODO.md`. Evidence words: `AGENTS.md`. Paths inside `games/BO3` unless said otherwise.

**On hold:** the player skips this game until it gives a better experience. Do not offer work on it. When they come back, start at "Next session".

## Identity
- EXE `BlackOps3.exe`, Steam app 311210, build 24784313, 106,059,256 bytes, signed, SHA-256 `51CA63BBC660E0826943C60DA67606F6BCB4B3B519528B5E0548C68C9423A323`. Shared by campaign, multiplayer and Zombies; no separate campaign EXE.
- Added file: `d3d11.dll` (the game imports `D3D11CreateDevice` from it by name). It changes Windows' graphics objects in the running game: only what is drawn and how the pointer is shown. It reads and changes no game code, stored value or file, so saves should not be affected (not checked over a campaign). Nothing on a 16:9 screen.
- Log `COD-Ultrawide-BO3-layer.log`, new at each start; says 1.4.0, because the mod file is the released one.
- Settings: `players/config.ini`, line `FOV = "80" // 65 to 120`. No checksum, not in Steam Cloud, no progress in it. TESTED: changing the number in a copy gave exactly the file the game writes after choosing 120.

## Never: goal and limits
- One mod for the whole campaign at 32:9: mission HUD, all menus, main menu, safehouse. Saves and progress must work. The player turned down playing stretched or with black bars around everything. Cutscenes: "we should just have 16:9 cutscenes render in 16:9 and have black bars beside them when appropriate". **No bars while the player is in control.** No keys in the released mod.
- Never disable, hide from or work around the protection. If a build sets it off, stop and say so.
- The mod would also load online. The player accepts the ban risk for themself and will not play this game online; state it plainly to everyone else, and before each test.
- Never name a mod file `dxgi.dll`; leave `dxgi.dll`, the ReShade files, `reshade-shaders` and the save folders alone.
- Keep Treyarch's scripts and Mod Tools files out of the repository. The shaders saved by the deep recorder are the game's: never share or publish them. Ask before any download.
- No Steam Workshop version. A changed download and an upload to Nexus Mods each need the player's yes.
- Dead ends with their reasons: end of "Next session", "Field of View 80", "Dropped routes". Read them too.

## What the unmodded game does
SEEN in the player's screenshots at 5120 x 1440: main menu, its character, and the safehouse (`cp_sh_mobile`) are stretched to twice their width; the first mission (`cp_mi_eth_prologue`) is right in 3D; menus, icons, prompts, ammo counter are stretched everywhere; text and shapes drawn by a script are right. Measured: the same kind of gun sight 284 x 268 px in the mission, 568 x 265 in the safehouse; a 40 x 40 script box 120 x 120 in both. Cause: main menu and safehouse put a 16:9 camera on the whole picture, the mission a 32:9 one; why is unknown. Other missions, other safehouses and the 88 MKV movies: not checked.

## Method
**3D picture.** The game leaves out what its own view cannot see, so a widened view has gaps at the sides. **Field of View 120** makes its 16:9 view 113.7 degrees wide, about a normal 32:9 view; the layer keeps that width and takes a normal height out of it.
- Cameras are in constant buffers of 3024 bytes (offsets 0, 128) and 240 bytes (offsets 0, 64). Values under 0.15 belong to blur steps: left alone. `x` is the sideways scale at 16:9, a bigger number is a narrower view; setting 120 is 0.653. `HIP` is 0.6596 at 32:9 = 0.653 x `INSIDE` 1.01 (`2.1835 * narrow * 9 / 16` where that is larger, 0.92 at 21:9): change both together, because showing more than the game prepares makes the edges flicker while turning (6% more did).

| Game camera | Shown |
| --- | --- |
| `x` up to `HIP` | The game's width, 1% inside, height cropped. 120 looks like about 74 |
| `HIP` to twice `HIP` | Held at `HIP`, so the view does not jump while the game zooms |
| Above: menus, aiming | Widened; objects can be missing at the sides |
| Already 32:9 (missions) | Same rules, so 120 does not become far too wide |

- **16:9 scenes with a camera of their own** keep 16:9 with black sides (`box_or_not`, `box_picture`): the view cuts to 74 degrees or less with no menu open. A gun zoom changes step by step and does not count. A turret, vehicle or drone with such a view could get bars by mistake; none seen.

**HUD and menus.** One opaque full-screen step puts the finished 3D picture on the screen; everything after it is HUD or menu: rectangles in one vertex buffer, 4 corners of 32 bytes, on a 1920 x 1080 sheet or in screen pixels. Background and icons are decided in `hud.h`; the small window check, video (`is_video`), `story_picture`, ally names (`move_names`) and screen pixels in `layer.c`:

| HUD step | Recognized by | Treatment |
| --- | --- | --- |
| Background, fade, tint | Reaches from edge to edge, also while moving or growing | Full width; narrowed if shown only through a small window |
| Video | Three single-color textures, or one uncompressed 16:9 picture, no menu open | 16:9, black sides |
| Picture on solid black (text scene of the first mission) | `story_picture`: on solid black from its first frame, or from the second among five or more wide layers; missions only; up to 16 pictures remembered until gone; the black layer is judged by the picture in slot 0, not the largest one (the game leaves an unused 388 x 24 texture in slot 7) | 16:9, black sides |
| Floating icon and label | Tidy sizes at places with an odd fraction; parts keep exactly the same distances and are remembered; one step can hold symbols of several icons; no menu open | Normal shape, moved onto its target |
| Ally name | Screen pixels, color 94 D6 DE | Moved with the camera, stays above the head |
| Crosshair, script text | Screen pixels | Left alone |
| Everything else | | Narrowed around the center |

- **Reading the positions:** the game writes into our copy of the 17.5 MB HUD buffer, we pass on the changed parts: only around the last write, the whole buffer once a frame. 0.2 to 1.0 ms a frame. More than 4 ms for 200 frames: rests 20 s, everything narrowed meanwhile.
- **Fire, smoke, dust, sparks (`sprites.h`):** below. **Pointer (`pointer.h`):** below.
- **Field of View by the installer:** **Install mod** and **Update mod** write the old value to `COD-Ultrawide-BO3-FOV.txt` and set 120; an update keeps the first old value. **Remove mod** puts it back unless the player changed it since (theirs is 80). Not 120 while installed: button **Set view to 120**. No file yet: start the game once, reopen the installer. A read-only or unknown file is left alone, the mod still installs.
- **ReShade** works beside it as `dxgi.dll` (SEEN, 6.9.1). As `d3d11.dll` only one of the two can exist: the installer replaces or removes only a file with our tag, else it stops and says what to do; ReShade installed later over ours replaces it. A report from about 2016 that only the name `d3d11.dll` works in this game was wrong here.

## State
- **SEEN** at 5120 x 1440 with Field of View 120: main menu, safehouse, part of the first mission. 3D picture, crosshair, HUD, menus, pause menu, no seam, no cut icons, 16:9 scene before the first mission, ally names, free pointer in menus, installer's Field of View. No slowdown noticed (picture test 3). No crash in picture tests 1 to 7, versions 1.1 and 1.2 and private test 1; none noted for private tests 2 and 3.
- The released mod file (1.4 = private tests 1 to 4 without the recorder) ran once on 2026-12-29; the player has not said how it looked.

| # | Open point | State |
| --- | --- | --- |
| 0 | Icons jump, safehouse and missions | Cause found, fix in 1.4, not SEEN |
| 0a | Fire, footstep dust, smoke, floor grid move with the camera or grow while aiming; light beams in the tunnel cut into boxes with hard edges (right at Field of View 80) | Very likely ours. `sprites.h` in 1.4, not SEEN. Cause of the beams not proven |
| 0b | Spare ammo count ("240") near the right edge instead of beside the loaded rounds | Ours, 1.2 and 1.3. Fixed in 1.4: right in screenshots, player has not confirmed |
| 1 | Text scrolling on black at the start of the first mission starts stretched for a split second | Fix in 1.4. In test 3 "basically fixed, perhaps one odd frame": maybe a faint 832 x 540 pattern across the screen for four frames before it (GUESS). Leave it unless seen again |
| 2 | Characters look bad until close, lights of a power box vanish a few steps back, a guard's details pop in | Open. Same at Field of View 80 and 120. The mod does not touch the game's choice of detail. Needs one look **without** the mod. Compare only from the same spot: an old note "lights come on twice closer at 120" compared different spots and was wrong. Lead: in the test 3 screenshots of 2:23:49 and 2:23:52 PM one small step switches on a light panel and the red signs on the left |
| 3 | Grenade and flashbang symbols look wrong | Same place and look in every build since picture test 1; the game sends each as five shifted copies plus one part. Whether that is the game's normal look is open: check it without the mod, Next session 1 |
| 4 | Arrow of an objective at the edge stands far from its hexagon | The arrow is a turned square with 27-unit sides; rule since test 3, not SEEN. The enlargement is not the cause: it was the same while aiming at Field of View 80, where our change is 1.00 |
| 5 | Faint outline above the gun sight before a door; hit marker looks off center (centered in one screenshot, in the other the gun itself had swung away). In the screenshot: a dark bar in the glass of the sight and a patch of smoke above it with a straight edge. Ask the player which one they mean | Not identified; watch |
| 6 | Other missions, videos and movies with the mod, aiming, other sizes, saves and progress, a full playthrough; 16:9 left alone | Not checked |
| 7 | **Pause menu:** grey tab bar ends with a hard line at 1280 and 3840 px, black beside it; two thin title lines end at 3840 | Found in the recordings, not reported by the player; left alone: a menu they confirmed. An option if they ask, see "Pictures" |
| 8 | Nexus Mods | Not uploaded. First: the player's yes, [file rules](https://help.nexusmods.com/article/28-file-submission-guidelines) again (AI tag rules from 2027-01-02), check in a browser that a page for the game exists (the automatic check was refused) |

## Next session
1. **Without the mod** (**Remove mod**), F12 at each: the power box from the same two spots, a distant character, the guard in the guard post with gun HUD and grenades visible, a look around the safehouse. Settles points 2 and 3. The safehouse is only a cross-check: the icon bounce is proven ours.
2. **With the mod.** State the ban risk. Fire, footstep dust, yellow plume, light beams in the tunnel while turning; smoke and grid while aiming; safehouse icons while turning; in the first mission the earpiece icon with its F key, from far and close (right in the test 2 screenshots, not confirmed), and the "Camera Control" icon. Also anything wrong with light, reflections or shadows: `view_numbers` may cause it. If a recording is needed: private test 4 in `bin/archive/from-game-folders-20261229/BO3` (never played), else the normal installer. For a recording: stand still near fire or smoke for a few seconds, then aim for a few seconds.
3. **Read the recording before changing anything:** `test/read_deep.py <session folder> sprites`: "Corrected" near 0 and clearly below "as the game sent them". Sprites still wrong: is "Sprites are moved into the corrected view" in the log?

**Dead ends, do not try again:** correcting the view numbers to fix sprites (3.39 million corrections, no effect), Field of View 80, looking for sprites in the draw steps, judging icons only by the old replay count, squeezing the whole picture (bars, clicks in the wrong place), widening only the camera (objects missing), narrowing the HUD as one piece (visible line, world shows beside cutscenes, icons cut, crosshair squished), checking the whole HUD buffer after every write (too slow), moving the drawing area for icons (cuts them off; they are drawn from a copy of their corners).

## When the player reports a bug
1. Where? To compare without the mod: **Remove mod** or a recorder build.
2. Game closed: copy the log and any `COD-Ultrawide-BO3-frame-*` files to a new folder in `archive`; the next start overwrites them. Steam screenshots help.
3. Log: `resting` = reading the HUD took too long, everything narrowed for 20 s, backgrounds too. `found late` = a write to the HUD buffer was missed, the whole buffer is checked from then on. Every build also logs `Camera shape 1.7778` (16:9) or `3.5556` (32:9) `, Field of View ..., shown like ...`, the number of steps `full width`, `on targets`, `video`, `A 16:9 scene, Field of View ...: black at the sides`, `A picture of a story scene, W x H`, `Something else has the mouse`.
4. Not clear: `build.sh recorder`.
5. Add a case to `test/standin.c` that shows the problem, then fix it.
6. `build.sh`, `test/run.sh`, `build-installer.ps1`, `test/installer.ps1`.
7. Installer into the game folder while the game is closed. Replace the download only after the player confirmed it and said yes.

## Icons
- The game computes an icon's place with its own camera; missions already use the screen's shape, so its places are off only because we enlarge the picture about two times (Field of View 120). At 80 our change is 7% and the icons were just as bad: **the rule that decides what is an icon is the weak point,** not the enlargement. The mod must still know what is an icon, because the HUD sheet is stretched and each icon must be narrowed around its own middle with its parts together. Principle: once an icon, always an icon until it is gone.
- **Causes found so far:** (1) rooms away from the middle shrink to one symbol, and the game draws the symbols of several rooms in one step. (2) Neighbors with the same fraction were mixed up: now known by the exact distances between parts. (3) One odd frame turned an icon into fixed HUD, about 1,000 px away: history now counts more. (4) Room symbols leave the screen, only objectives wait at its edge (`hud_waits` learns which). (5) A room behind the camera puts its symbol millions of pixels away and the rule gave up on the whole step, so the visible symbols became fixed HUD (test 3): now that symbol is skipped (`hud_place`). (6) Corners of the conversation box were taken for icons: rule since test 3. The replay had missed (5) because it treated a given-up step as one shape and could not match it to the symbols of the frame before; now it also counts every symbol in view that is taken for the HUD. It is ours, not the game's: around the player's screenshots no symbol moved more than 1 px a frame before our change.
- **Measured by replay** (`test/replay.py`), symbols taken for fixed HUD, before to after: test 1 2,599 to 0, test 3 63 to 0, test 2 638 to 489, Field of View 80 234 to 28; samples of the rest are a pair that always stands at 612, 656, real HUD; not every one was looked at.
- **Ammo count:** pixel shaders `40b47c19` (draws the "240"), `057a6559`, `430c04e8` draw gun HUD parts from one large texture: their numbers look like those of an icon, so a step with one of them never starts or joins an icon. No real icon in 42 frames uses them.

| Shader | Draws |
| --- | --- |
| `31282676` | Room or objective symbol, 58.5 square; room box, 109.5 high; objective arrow, turned square of 27; a 30 x 9 part only icons with a distance have |
| `787385cf` | Room label, 39 high |
| `26b85ead` | Part of the distance under an objective; only objectives have it and wait at the edge |
| `61870663` | With 8 corners a normal HUD layer that is always there, never a story picture |

- Shaders are known by the first 8 hex digits of a 64-bit FNV-1a hash of their code (`name_shader`): after a game update a rule can stop **without an error**.
- `hud_target` uses fixed offsets, because a room's symbol comes after its box and label: 79.395, 45 from the box; 3, 19.5 from the label.
- An odd fraction does not find every icon: at the edge the game holds a symbol at a tidy place, so `hud_symbol` also goes by shader and size. Text sits on whole numbers; pulsing hands and keys, single letters, turned arrows never have a tidy size and can only be placed through the icon they stand in.
- Rings of the fixed HUD can look like an icon's start for a frame: their middle stands still while the size changes, which no icon's first part does. Menu buttons look like icons: `icons_allowed` turns icons off from 6 full-width parts (a menu has 10 or more, play 2).

## Sprites
- **Cause, from the shaders:** the game's processor works out where each flat sprite lands with its own old view and sends finished places in a buffer `spritePos`. Calculation steps (`943e43a3`, `4ac4b46a`, `28e5e309`, `dd39bfb4`, `5c74d8c3`, `57438e50`) paint them without a camera. Not proven in the game: no recording holds that buffer's values. Private test 4 would record them. Already right: draws `998cc3c4`, `7f3c15d2`, `f01fb438`.
- **Fix:** before such a step a small calculation of ours writes a corrected copy, and the step reads that. The shader is found by the buffer's name. Camera change k, picture middle m: pixel p shows what stood at m + (p - m) / k.
- **Entry,** 32 bytes: a, b, c, d, x, y, depth, one more. Pixel p stands at (a p.x + b p.y + x, c p.x + d p.y + y) in the sprite, 0 to 1. The first three numbers of a 48-byte `spriteExtra` entry are its place in the world.
- The correction shader (in `make.py`) reads the picture size from `a[44].xy` in slot `b1`, as the game's own; it uses `t127`, `b13`, `u0`, and `sprites_before` must put the game's contents back.
- **View numbers (`view_numbers` in `layer.c`):** the game also sends its view as plain numbers: 3024 block byte 1168 (2/x, -2/y, 1/x, -1/y), 240 block byte 224 (1/x, 1/y), 2016 block byte 64 (1/x, 1/y; other layouts x, y at 0 and 2/x, 2/y at 248). About 15 full-screen lighting and effect steps a frame run while the 3024 block holds them; whether they use them is not proven. They stay corrected because such numbers turn a screen point into a place in the world: with the old ones a step puts things about two times too far from the middle. They are corrected only when the size fits the frame's camera to 0.1% and the shape to 0.4%. In 53 recorded frames they stood only in these places. The 3024 block has the screen's shape even where the camera is 16:9; the 2016 block belongs to steps at a quarter of the screen size. **This does not fix smoke, fire or grid.** GPU culling by such numbers stays possible for point 2, no recording shows it.

## Field of View 80, tested 2026-12-26
Mission view 74.3 degrees and 61.7 while aiming, the same as at 120, gun the same size, light beams right (at 120 cut into boxes), but the safehouse loses its sides and icons are as bad. The player hates how 80 looks. Probably the safehouse, since the mission view measures the same (GUESS, not asked). The setting is one value for the whole game, and the mod does not write the game's values: **stay at 120.** From standing to aiming, flat smoke grew about 1.4 times (rough, smoke moves by itself) while the walls grew 1.27 (the game's zoom 1.36, ours 1.27): it misses our correction. Volumetric smoke does not grow (SEEN).

## Pointer
SEEN. The real pointer moves over the whole screen, hidden; the mod draws an arrow where a click lands. In menus the game gets mouse messages, no raw input, and very likely asks Windows for the pointer's place (so changing the messages alone would not be enough), so `pointer.h` puts the hidden pointer (`SetCursorPos`) where the game has to read it and draws the arrow where the player moves it.
- Over the menu: at the matching spot of the full screen. Beside it: `POINTER_ROOM` (48 px) from the edge, because at the edge a move toward it could not be seen, and our window handler (`my_window` in `layer.c`) keeps presses from the game; **releases must always reach it.** Lower right corner: at the arrow itself, so Steam's notifications can be clicked. If the pointer moves and the game's window hears nothing, something else has the mouse: left alone. Only in menus, with the game in front and its pointer showing. The arrow hides after 3 s.

## Pictures over the whole screen
Checked 2026-12-29 in all clips of private tests 1 to 3 and 10 screenshots (safehouse, start of the first mission; later missions, turrets, drones, tactical view unknown): **no 16:9 box in the HUD.** Bottom shade (`61870663`, 832 x 540), tints and fades reach both ends; no visor lines.
- **Tab bar:** left end x 0 to 96, right end x 636 to 6312 of the sheet, y 126 to 189, shader `787385cf`, 24 x 24 picture. At full width the right end would start at 1696 px and cover the tabs (to about 2128). It needs a new placement: keep each end piece's inner edge, carry only the outer edge out, tell end pieces from tabs (same shader and picture; the start moves with the number of tabs), draw them twice so the divider line inside does not get up to 15 times wider. Title lines: 48 x 12 picture, x 93 to 1960, y 213 and 314.

## Code facts
- The game writes to the HUD buffer hundreds of times a frame; asking Windows about the whole buffer costs about 10 microseconds. `corners_pass_on` asks only around the last write, and about everything when that part is empty or changed up to its end. Asking resets Windows' list of changed pages: never call `corners_send` inside `max()` or another macro that can run it twice.
- The first corner of each ally name arrives as 0, 0 in our copy (unexplained), repaired for names. Names drift without correction, because the world moves 2.02 times further from the middle.
- A menu looks like a picture on black for its first frame: that is why the story rule works only in missions.
- Windows rewrites each drawing context's method table after every frame, so entries changed there do not last. The mod therefore gives each context a table of its own (`add_context`), put back in place at every frame end (`attach`). Contexts are followed only if made after the layer loads, up to 64.
- Frames without the opaque full-screen step (perhaps loading screens, GUESS) are not narrowed.
- Keep the text `COD-ULTRAWIDE-B3-LAYER` in `tag` (`layer.c`): the installer updates and removes only a file that has it.
- `config.ini`: code page 28591, so every other byte stays as it is. `Publish` and `File.Replace`: `docs/SHARED-CODE.md`.

## Build and test
- **`build.sh`** (MSYS2 mingw64 GCC, Python) makes `bin/d3d11.dll`. **Every variant writes to that file:** after `build.sh recorder` or `build.sh clips` the installer script without `-Test` would pack a private build as the release without a warning. Always run plain `build.sh` last, then `test/run.sh` (it fails on a `recorder` build, not on a `clips` build; that one has `PRIVATE TEST 4` in its tag and log).
- `build-installer.ps1` calls the main build. Installer again after every build of `d3d11.dll`, else its test reports 8 failures. `-Test` reads `bin/clips/d3d11.dll`, which `build.sh` does not put there: copy it by hand.
- `test/run.sh`: 27 ways in a hidden stand-in, 732 drawing checks, starts `test/icons.c` first (icons under a turning camera, at most 0.11% out of place). `test/clips.sh`, `test/sprites.sh` (12), `test/pointer.c`, `test/hud_batch.c`. `test/installer.ps1`: 45 checks with the older builds from the archive, 38 without.
- **Recorder builds, never release:** `build.sh recorder` (F9 fix off and on, F8 camera part, F10 one frame; also records by itself 12 and 42 s after a loading screen, then every minute, up to 24 a session; writes `COD-Ultrawide-BO3-trace.csv`). `build.sh clips` (no keys; `clips.h`, `deep.h` are not in the repository): `COD-Ultrawide-BO3-recordings` in the game folder, a folder per start, 300 MB a session and 3000 MB in all; 60 clips a session, 15 of them in the safehouse. At 3000 MB nothing more is recorded: move the folder to the archive after each test. A clip starts when a menu opens or closes, the view zooms or turns, a 16:9 or story scene starts or ends, else about every 10 s; `cameras.bin` (every camera before our change), `clip-NN-why.bin` (120 frames, 10 before the event, every HUD step), `.bmp` of the 60th frame. `deep-N` files: sprite places before and after the fix, up to 16 frames (3 in the safehouse, at most 5 while aiming), 8 s or more apart, each can cause a short hitch. Read with `test/read_clip.py`, `test/read_deep.py`, `test/read_hud.py`, `test/hud_check.c`, `test/story.py` (replays the rule for pictures on black over clips).
- **Frame files:** `.csv` drawing steps, `.bmp` half size (shows the frame before the list, not the same one; in the clips picture and list match), `.bin` constant buffers, `.hud` HUD data. `camera` rows show the game's values before our change, `shape` 1.7778 or 3.5556; scale 0.0125 is a blur step. HUD steps are late, without depth, with blending. `placed`: 1 full width, 2 icon, 3 video, 4 screen pixels, 5 ally name, 6 picture on black. Not recorded: draws whose count comes from the graphics card, compute steps, partial copies.

## Dropped routes
- **DLL that changes stored values** (`hid.dll`, one 16:9 value at `0x02F28C90`, 3 s after loading): the game closed about 25 s later, after the intro movies, `0xC0000005`; without it normal. Protection is the likely cause, not proven; the loading method or a wrong value are possible too. `experiments/BO3-DLL-test`: do not use. Its log was `COD-Ultrawide-BO3.log` in the game folder, not to be read as today's.
- **Mod Tools and Workshop: do not offer again.** They would not fix the main menu, and the player does not want a playthrough lost because it will not save: a [report](https://steamcommunity.com/sharedfiles/filedetails/?id=3849441429) says progression is off while a mod is loaded, which fits our look (checkpoint saved, statistics file 10 bytes in use against 26, its counters stayed at zero; not proven: no mission was finished with the mod on). Learned (app 455130, `experiments/BO3-mod-test`): loads from a plain folder; the linker stops with `Lua not supported`, and HUD and menus are Lua whose source is not included; `PrintLn` stops a mission outside developer mode; scripts have no documented way to write a file (`logfile` setting untested); `ViewAspect` says 1.7778 and field of view 64.306 in both the stretched and the right scene, extra cameras 0; the main menu gave no readings, campaign scripts do not run there; the [licence](https://store.steampowered.com/eula/455130_eula_0) allows sharing mods only free of charge and bars reverse engineering the tools; our layer uses no Mod Tools files.
- **Leads, not tested:** ReShade's [add-on interface](https://raw.githubusercontent.com/crosire/reshade/main/REFERENCE.md) (needs full add-on support; the fallback if our layer fails), [3DMigoto](https://github.com/bo3b/3Dmigoto) (moved another game's HUD by shader patches), a [template](https://github.com/Darkstar6423/Black-ops-3-Moddable-Campaign-Template) that wraps `LUI.createMenu.T7Hud_CP` and says it repairs campaign progression, and a [splitscreen mod](https://github.com/Felix-tar/Black-Ops-3-Splitscreen-and-tournament-mod) using `core_frontend_patch_require.lua` (both need L3akMod, which replaces `libtiff64r.dll` in the tools; `setScale` takes one value), `r_extracam_custom_aspectratio` (normally -1; the first mission's script changes it for a security camera; menu and safehouse both load `_multi_extracam.csc`, but test 1 counted no extra camera: weak). `r_aspectRatio` (in a public Black Ops II list) was not found among the settings in our crash dump. The game reportedly checks its code in many places: in a related game failed checks gave delayed crashes like ours, but stored data was not checked there. Ruled out: a custom client that removes ownership checks. No published layer like ours was found for this game (web search 2026-12-25).

## Where things are (player's PC only)
`games/BO3/archive`: `test1` to `test7` (source, files, `first-run`), `private-test-1` to `-3` (recordings, `build`; `fov80` in the first); private test 1 has no clips of the first mission, only `cameras.bin` covers it, `before-private-test-2` to `-4` (source before), `release-1` to `-3` (source of the first release, 1.1, 1.2). `players - backup 2026-12-25` in the game folder: saves before the first Mod Tools test. Screenshots: Steam folder of app 311210.
