# Ghosts: Call of Duty: Ghosts (2013)

Builds, hashes and what the player confirmed: `docs/TODO.md`. Evidence words: `AGENTS.md`.

## Identity
- EXE `iw6sp64_ship.exe`, Steam app 209160, build 24723416, x64, 13,016,568 bytes. Its code is encrypted on disk.
- SHA-256: stock `E9F62F2B780D2DCE8180F4B5FD9F0022E10C9F2596CC8066128C21169B74F110`, 32:9 ratio only `FCA02545D2A117ECF61C7AFA475363299805A01DD0BB2F162F40E354A07E308B`.
- Changed: the EXE (ratio, stack) and an added `hid.dll` (movies, pictures, FOV). Log `COD-Ultrawide-Ghosts.log`. Settings `players2\config.cfg`.
- **Backups on the player's PC:** `iw6sp64_ship.exe.original-24723416.bak` is the original. `iw6sp64_ship.exe.bak` was made by the player's own script from an EXE that already had our ratio edit. The installer must recognize their EXE and both backups: a file counts as the original when only our two edits differ.
- The multiplayer program would load `hid.dll` too. It does nothing there, but restore before playing online.

## Method
- **Ratio (EXE):** file `0x6C27C0` in `.rdata`, `0x1406C43C0` in memory, `39 8E E3 3F` to `39 8E 63 40`. The only exact 16:9 float in the file. In-game aspect ratio: **Auto** or **Wide 16:9**, native resolution. For a new build of the game compare both at the same checkpoint.
- **Stack (EXE), Ghosts-2:** `SizeOfStackReserve`, 8 bytes at PE offset + 24 + 72, to 2,097,152. ReShade warns that the EXE reserves 755,360 bytes and needs 1 MB; without it the picture is broken with blinding light. The normal **Apply patch** does it, no extra button (player's wish). The result is byte for byte the EXE the player used for the whole campaign.
- **`hid.dll`:** data in memory after the game has loaded it, no game code and no file. Movies: `docs/CUTSCENES.md`. Pictures: `shared/scene.rs`, table in `games/Ghosts/movies/hid.rs`.
- SEEN at 5120 x 1440: full campaign finished 2026-12-27 with 1.1 (movies right, the player counts cutscenes as fixed); water effect 2026-12-29 (1.3); one start and quit with the quit fix, exit code 0.

## Never
- Never distribute the synthetic tool of `games/Ghosts/test-ghosts.ps1` (`GHOSTS_TEST`): its offset and hash have nothing to do with Steam.
- Never replace all matches of the ratio in another build; verify layout and hash first.
- Do not remove `vfx_scrnfx_tocam_blastdust_m` from `EFFECTS` as unused: every level has it, so it shows where the game keeps its list of effects.

## Open issues
Reported 2026-12-26/27 at 5120 x 1440 with 1.1. Screenshots: Steam folder of app 209160. An item leaves only when the player has seen the fix.

| Id | Symptom | Cause | Fix since 1.3 | State |
| --- | --- | --- | --- | --- |
| Ghosts-1 | Main menu mask looks too wide (player not sure), `20261227115648` | `background_start`, a 1280 x 720 painting stretched over the screen, so exactly twice too wide. `frontend_cam_art_1` to `_4` replace it as the story goes on | A wider copy made on the graphics card: painting at the right in its real shape, left of it its first fifth mirrored and drawn out (dark fog). No bars, no edge | TESTED, not SEEN |
| Ghosts-3 | 16:9 box with a water effect: flood, each crouch into the water, glass breaking behind Rorke; the first time it spins. `20261227150129`, `150547`, `190809` | Flat pictures just ahead of the eye, such as 10 x 6.5 half size at 11.5 units: a 16:9 view | Width and height x 2 at 32:9 (they turn with the view) | **Closed**, SEEN 2026-12-29 (scene not named; the glass at the ending is a question in `docs/TODO.md`) |
| Ghosts-4 | Space missions: helmet inside stretched at the sides. `20261227185303`, `190056`, `190100` | The model ends 1.9 to 2.3 units ahead of the eye; behind are smeared faces 16:9 never shows. A drawing of the model equals the screenshot | Model root moves back 0.74 units at 32:9, 0 at 21:9 | TESTED. **Least certain:** unknown whether the game uses this number for a model in the player's hands; if not, nothing changes |
| Ghosts-5 | Beach ending, when Rorke comes up from behind: dark box in the middle, meant as vignette. `20261227191232` | As Ghosts-3, `end_tunnel_vision` | Width only, so the dark edge follows the screen | TESTED, not SEEN |
| Ghosts-2 | ReShade needs a bigger stack, `20261227124519` | Above | Since 1.2 | TESTED; not SEEN on an unpatched game |

- **FOV slider and the FOV line in the menu:** TESTED only.
- **Need a screenshot (GUESS that they end at 16:9), nothing built:** Javelin sight `hud_javelin_bg` in `common` (`satfarm`, `satfarm_b`, `oilrocks` have the weapon; unknown if it can be aimed; same menu as in COD4, whose fix is in `docs/COD4.md`); `apache_zoom_overlay` in `oilrocks` (helicopter zoom); `dogcam_frame_top`, `dogcam_frame_bot` in `black_ice` (snake camera). The scripts place them in the middle; size and picture not read.
- If the game closes or looks wrong: patcher 1.2 in `bin/archive/ghosts-1.2` has no picture fixes.

## Pictures
- Also widened, never reported: glass and frost of the space helmets, views of snake camera, dog camera, torpedo. They hold only scratches, frost, static, distortion: no text, number or crosshair, so no information moves.
- **Looked for and nothing more changed** (2026-12-29, all 19 campaign levels, `common`, `patch_common`): no other flat 16:9 picture ahead of the eye (the snake camera's tunnel already reaches past 32:9). Script overlays (blood, dirt, fades, gas mask, goggles, headcam, rain, tank, turret, Osprey) use `fullscreen` in both directions; in the other games of this engine that reaches all edges (CODE, not SEEN here). Loki's satellite screen is tied to all four edges. Its red helmet lamps `vfx_scrnfx_space_helmet_dmg_lts`: two soft lamps, no line. `hud_gasMaskOverlay` (854 x 480 in `common`): an old menu, no script turns it on.
- The numbers came from the level files (`.ff`), which are plain; `private-notes/tools` reads them.

## Movies
Get black sides: all `_load` movies, `startup`, `carrier_intro`, `satfarm_transition_ghost`. **Not chosen, unknown whether they fill the screen:** `carrier_flashback_1`, `_3`, `carrier_test_2`, `loki_ending_train`, the `loki_rog_intro_` ones, `payback_fade`. The log names every movie, its size and whether it got sides. First ones: `startup`, `prologue_load`.

## FOV in the game's menu
The page has an FOV line that the game shows only in multiplayer. The mod gives the game changed copies of two menu scripts in memory.
- **Main menu, `ui/lui/advancedvideo.lua`:** multiplayer check skipped, 41 steps instead of 16, a step counts at once without **Apply**, hover text hidden (the campaign has none).
- **In a level, `ui/lui/sp_hud/ingameadvancedvideo.lua`:** the same list without the line; the mod puts the main menu page's two list functions in their place, copied from the game's memory.
- The line drives `ui_cg_fov`. Whether the campaign has it could not be read (encrypted); if not found, it drives `cg_fov`. The log says which.
- **Choice:** one step in the menu sets `cg_fov` and is saved in `COD-Ultrawide-FOV-2013.txt`, which wins over the installer's number; the installer shows and keeps it. A scene's own value, such as 50, stays. A new level sets 65 and the mod puts the choice back. Widened pictures follow at once.
- **Limits:** without `ui_cg_fov`, a step up from 105 does not wrap to 65, because a new level looks the same. A number from an earlier session stored in a save can come back with that save.
- **Guard:** name, length and checksum of both scripts. After a game update the menu stays as it was; the installer's number still works.

## FOV mechanics
`movies/fov.rs`: the search and the 65-only rule as in COD4 (`docs/COD4.md`, FOV), record as in AW (`docs/AW.md`). Unlike COD4 it always runs (65 when no number is chosen), and its own numbers carry the 4-step mark below, not 0.002 (0.002 is still recognized in old saves). `cg_fov1` is no longer checked.
- **Widened pictures** just cover the view at 65, so `near_scale()` multiplies them by tan(FOV / 2) / tan(32.5), 1.713 at 95.
- **Not scaled:** the space helmet (Ghosts-4) is moved back for 65 only; above that its smeared sides may show.
- The four stored 65.0 in the EXE cannot be tied to `cg_fov`: not used. Scripts that use `cg_fov`: deer hunt, prologue, `nml`, `enemyhq`, `homecoming`, `flood`, `cornered`, `clockwork`, `factory`, `carrier`, `satfarm`, `loki`, `skyway`.

## Code facts
- **`EXTRA`, space helmet:** 8 bytes at `+8` of the model record: bone counts 1 and 1, two surfaces, scale 1.0. Pointer at `+88`: root bone, four floats rotation, three place, one weight. The mod writes the second place number, `+20`, negative.
- **`change_extra`:** 0.849 = half the width of a 16:9 view one unit ahead. The helmet's ring is 2.35 ahead, 2.74 to each side; it moves back until the wider view ends at the ring.
- **`movies/menu.rs`:** numbers are places in the compiled scripts, the instruction there, the new one. `PARTS`: the two list functions of the main menu page; `PAUSE_PARTS`: the ones they replace. `advancedvideo.lua` is loaded only in the main menu, the other only in a level.
- **`movies/fov.rs`:** the mod's own numbers are 4 steps of the last binary digit above the whole number: the menu shows "90" and the mod still tells them from the game's.
- **Tag** `COD-ULTRAWIDE-GHOSTS-MOVIES`: 28 bytes with its zero, then the ratio.
- Records, Bink 2, `scene.rs` traps: `docs/SHARED-CODE.md`, `docs/CUTSCENES.md`.

## Build, test, log
- `games/Ghosts/movies/build.ps1`, then `.\build.ps1 -Game Ghosts`.
- Real EXE: `tests/test-steam.ps1 -Game Ghosts -OriginalFile <stock>` (26), `tests/test-backup.ps1 -Game Ghosts -OriginalFile <stock> -Preview` (19), add `-UseRelease` for the file in `games/Ghosts`. `games/Ghosts/test-ghosts.ps1`: 18 checks on an 8 KiB made-up file.
- `tests/scene64.sh <hid.dll> <scene.bin> <painting> <work folder> <ratio>`: the real file on the game's own effects and painting, 15 checks at 32:9, 21:9, 16:9, one changes the FOV during play (1,076 numbers follow). `private-notes/tools/blob.py` makes `scene.bin`.
- `tests/ghosts64.sh <hid.dll> <page folder> <work folder> <ratio>`: menu line, 82 checks per ratio. The page folder holds the game's scripts and the expected copies: `main.lua`, `pause.lua`, `main_0.lua`, `pause_0.lua`, `main_1.lua`, `pause_1.lua`. The copies came from `build_menu.py`, a scratch script that is not kept: after a change in `menu.rs` make them again (`private-notes/tools/luaedit.py` may help, GUESS).
- `tests/movies64.sh Ghosts <work folder> [ratio]`. `tests/test-fov-kept.ps1` (14, with AW). `experiments/movie-fix-tests/ghosts-stack.ps1 <game folder> <work folder>` (14). `hid.ps1` beside it also covers Ghosts.

Log to expect: `Screen found.`, `Picture background_start made wider. The old one was held ...` (or `frontend_cam_art_1` to `_4`; `unchanged, reason ...` = failed), a line per widened part, `Space helmet moved back by 0.74`; `Setting ui_cg_fov found` or `This campaign has no ui_cg_fov. The menu sets cg_fov.`; `Menu advancedvideo shows the field of view.`, `Menu ingameadvancedvideo shows ...`; `Field of view 65.00, now 66, chosen in the menu.`
