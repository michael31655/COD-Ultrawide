# AW: Advanced Warfare (2014)

Builds, hashes and what the player confirmed: `docs/TODO.md`. Evidence words: `AGENTS.md`.

## Identity
- EXE `s1_sp64_ship.exe`, Steam app 209650, build 24781812, x64, version 2.0.0.1, 13,877,232 bytes, SHA-256 `A30A1100F040FF2A248657784ED9CA7173C446614AB4AE5EA24B31BC4CC1FF56`. Code and data encrypted on disk, so no 16:9 value can be found in the file. Steam can create a full-size file of zeros while downloading: never a baseline.
- Added file: `hid.dll` (the game imports it, ReShade does not use that name; every call goes on to the Windows copy). The EXE is never edited.
- Log `COD-Ultrawide-AW.log`, new at each start; the one before is `COD-Ultrawide-AW-previous.log`. Settings `players2\config.cfg`.
- Multiplayer shares the folder: remove the mod before playing it. By hand: close the game, delete `hid.dll`.

## Method
- **Ratio:** the mod checks EXE name and version, waits until the game has unpacked its data, then changes the 16:9 float only if exactly one exists in `.rdata` (`0x00633E48` from the image base, read by four places). Else nothing. No code, no protection. The game's setting stays on **Auto**: the menu has no 32:9.
- **Movies:** six Bink functions redirected in the import table (`docs/CUTSCENES.md`). **Menus, HUD, pictures:** changed copies of layouts and pictures in memory, only on a full match (`games/AW/ratio/hid.rs`, `shared/scene.rs`). No drawing layer is needed: the earlier belief that AW-3, 5, 6 and 7 need one was wrong.
- **Player's rule for AW-3 to AW-7:** keep the detail, fill our ratio, do not stretch, no 16:9 box in the middle.
- **Settings button "Apply fixes for high vram gpus"** (`games/AW/HighVram.cs`): `r_videoMemoryScale "0"` and the caching of sun and spot shadow maps off, copies the file first, can be undone. Installing the mod does not touch those. `in_mouse "2"` was taken out: the game writes 1 at every start and its import table has no raw input function, so the value most likely does nothing, and the button offered "Apply" again after every start.
- **Fullscreen size:** borderless uses the desktop's size, Fullscreen the saved `r_mode` (was `1024x768`). The installer writes the screen's size when the saved one has another shape.
- SEEN at 5120 x 1440: size recognized, picture and HUD right in play (2026-12-24); cutscenes centered (2026-12-29, 1.3); one start and quit with the quit fix.

## Never
- **Never release patcher 1.1:** its movie fix cut movies in half (AW-1).
- Leave `SHOW_WIDTH` `false` in Ghosts: it shows the whole buffer and its movies are SEEN right without it.
- No global conversion of movies: 211 Bink files (112 at 1920 x 1080, 26 at 1280 x 720), some are screens in the world.
- Leave `fusion_videolog02` (in the helicopter) alone: may be a screen in the world.

## Open issues
Reported 2026-12-26/27 at 5120 x 1440. Screenshots: Steam folder of app 209650. The player is in the middle of the campaign (last seen: Greece). An item leaves only when the player has seen the fix. All fixes below TESTED, not SEEN, unless marked.

| Id | Symptom, picture | Cause | Fix |
| --- | --- | --- | --- |
| AW-1 | **Closed**, SEEN 2026-12-29. Movies: black left half, left half of the movie over the right. `20261226171019`, `171102` | Our bug in 1.1: the game takes the picture's share of the buffer from the movie's own width | `SHOW_WIDTH`: also a matching width, the real one back while the library hands out buffers and closes |
| AW-2 | Main menu: scenes behind it stretched, items not in line with their box | Movies `sp_menus_bg_main_menu`, `sp_menus_bg_campaign`; the box is part of the movie, a blurred panel from 5% to 26% of its width | Real shape at the left edge (`menu_style`), blurred darker mirror image at the right; upgrade background centered; start screen black sides. **GUESS:** that the items stand at the left edge, like the title of the upgrade screen; no picture of the main menu exists |
| AW-3 | Turret, first mission: HUD stretched, blurry. Not back to 16:9; may wait. `20261227202111` | One 1024 x 512 picture (`bls_ui_turret_overlay*`, five) over the whole screen | Wider copy: circle round, lines run to the edges |
| AW-4 | Pop-up feeds ("Incoming message") stretched. `20261227202533`, `220113`, `221803` | Movies, 850 x 478, own frame on see-through black. The game draws them about 1.4 times too wide even at 16:9 | The file's shape (`feed_scale`), so a little narrower than the original. Turret texts ("EMP READY") keep their shape through `chosen_name` |
| AW-5 | Upgrade screen squeezed, mouse does not match. Sprint reacted only below and to the right of it, Reload only far to the left: check these two. `20261227203514`, `203709`, `203738` | `ui/lui/sp_menus/upgrades.lua`: boxes count from the left edge, the soldier stands in the middle | Changed copy moves boxes and points by 640 units at 32:9; mouse areas belong to the boxes |
| AW-6 | Green 16:9 frame, stays on for long (rescue of the president fails). `20261227205657`, `214746` | `vfx/ui/ui_exo_health_overlay_sp`, two sheets 3,393 px wide. **Fault of the original:** `exo_stim_activate` (file 42337 of a public script dump) starts it and never stops it, 1.2 s repeated until the level is loaded again | Twice as wide at 32:9; plays once, fades out over 4 s. Health comes back at once, nothing else depends on it |
| AW-7 | Homing launcher: 16:9 box, game beside it. The player first found 16:9 with black sides fitting here, or 32:9 if that causes conflicts. `20261227231158` | `ui/lui/sp_hud/stingerm7hud.lua` shows `stinger_hud_full` 1280 units wide | Whole width with a wider copy. Only the left and right edge of `StingerOverlayImage` change, no text or lock mark |
| AW-8 | Fullscreen stretches the picture; the frame rate can be changed only there | Saved `r_mode`, above. The refresh entry is grey in borderless by design (`isDisabledFunc` in `advancedvideo.lua`), because borderless follows Windows | Above. **The game puts `r_refreshRate` back to 48 Hz at a start** (why: GUESS, the list of rates is not there yet): if it stands on the lowest, the mod picks the highest not above the desktop's, at most twice a run, so another choice by the player stays. Seen in the settings file: 240 Hz, then 48 after the next starts, on a 240 Hz desktop |
| AW-9 | Stutter; gets worse over time or after Alt+Tab. Better, but not gone, with the settings of the button | **Not known** | Measuring, below |

- **To check in the game:** menus readable in borderless (the player wants to play so; the stock menus zoomed in too far); whether the FOV option shows in the first main menu or only after a mission was loaded (scripts already running before the change are not affected); how long the green edge shows; tilt of the upgrade boxes (may be slightly stronger than in 16:9); the points on the mission complete screen (moved by the same change); whether the `chyron_text_` titles lie over the scene (they have no transparency).
- **FOV slider:** the log shows the setting going from 65 to 90, the player has not said how it looks. Not tried: the edge effect while healing with another FOV.
- If the new build closes or looks wrong: the public 1.5 is in `bin/archive/aw-1.5`, 1.6 in `aw-1.6`.
- **Seen in the files, not reported, not changed:** `s1_pdrone_player_overlay`, `pdrone_2d_visor`, `hud_ar_visor_overlay` are full-screen pictures; whether they end hard at 16:9 is unknown.
- ASSUMPTION (GUESS): the game reads a layout again when a level loads, so the change is in time.

## Slowdown and stutter (AW-9)
One session with the build in the game folder should show the cause; the older logs measured nothing. No fix for Alt+Tab was built, because nothing shows yet what is lost.
- **Compare a good minute with a bad one from the same kind of scene.** First number of a line: milliseconds since the start. Nothing is logged at 16:9.

| Line | When | Content |
| --- | --- | --- |
| `Frames:` | Each minute, 12 hours | Frame rate, long frames, average time outside and inside Present; frames over 250 ms (loading) left out |
| `Memory:` | Each minute and focus line | Game memory, part in RAM, free RAM, video memory used and allowed, video memory moved to RAM, handles; processor time and our own share per minute |
| `The game lost the focus` | Alt+Tab, up to 240 | Frame rate of the 10 s before |
| `10 seconds after coming back` | Each return | Frame rate now and before, where the time goes |
| `Screen:`, `Window:`, `resized`, `switched` | Changes, up to 80 | Size and mode |
| `Long frame at` | Over 40 ms and over 2.5 times the usual frame, 5 a minute, 600 in all | Part inside Present, read from disk |

| In the bad minutes | Points to |
| --- | --- |
| "video" near its limit, or "video in RAM" grows by hundreds of MB | Video memory full: `r_videoMemoryScale "0"` is the first suspect, the button needs another value |
| The limit ("of ... MB") drops after Alt+Tab | Another program took video memory |
| Time inside Present grows | Graphics card or wait for the screen |
| Time outside grows, video memory fine | The game's processor work, or the card if the game waits elsewhere |
| "game" memory or handles grow each minute, never fall after a level | A leak: compare with our share first |
| "free RAM" near 0 | The PC runs out of memory |
| "search", "settings", "in frames" in the thousands (normal: below about 300 each) | Our mod |
| Frame rate stays low after coming back, memory as before | The way Windows shows the window: look for `Screen:` and compare the time inside Present |

- **Our own faults, fixed, none proven to be what the player notices** (stand-in numbers): the full search touched unused memory (41 to 1,341 MB RAM, now 41 to 58; the player's log shows one search of 4,600 MB, how much of it was unused is not known); an old picture stayed in video memory, about 2 MB a load; pictures that cannot be changed were asked for every second; a new screen at the old one's address was missed; the desktop's rate was asked twice a second; the search for a missing setting read 250 MB each time (1,795 to 197 ms of processor time a minute). General rules from this: `docs/SHARED-CODE.md`.
- **Not a cause:** full searches in later levels (the lists stay known); movie buffers (freed on close); 1.5 and 1.6 code (the player's log was from 1.4).
- **ReShade 6.9.1:** seven effects on (Levels, RCAS, LumaSharpen, ZenLC, AmbientLight, Vibrance, MartyMods Sharpen), 100 to 130 MB at 5120 x 1440 (computed from their files, not measured), so they do not fill the card; four of them sharpen or raise local contrast; they cost graphics time in every frame but do not explain single long ones. Textures exist only for effects switched on. `deep-fried-chicken.log`, `dlss5-feed.log`: two add-ons that ran once on 2026-12-24, files gone.

## Movies
- Black sides: all `_load` movies, `chyron_text_` titles, `SHG_Logo`, `attract`, `democracy`, `power`, `fusion_endlogo`, `sp_menus_bg_start_screen`, `seoul_turret_loading_loop`, `seoul_turret_reboot`, `seoul_turret_emp_ready`. Own treatment: menu backgrounds, feeds. Not chosen: `df_baghdad_irons_speech`, everything with "hud" in its name except the feed `ar_hud_demo`. First: `seoul_load`.
- Import slots: RVA `0xF7D40D8` to `0xF7D4170`. 69 of the 112 at 1920 x 1080 are menus or overlays: choose by name.

## FOV in the menu
- The option (65 to 90, `SliderBounds.FOV` in `ui/lui/cod.lua`) is added only when `Engine.IsMultiplayer()`; `pcoptions.lua` copies `ui_cg_fov` to and from `cg_fov` under the same check. Changed copies: `advancedvideo.lua` and `pcoptions.lua` skip the check, `cod.lua` goes to 105.
- The mod remembers the choice, puts it back after each level start, saves it in `COD-Ultrawide-FOV-2014.txt`; the installer shows and keeps it. The campaign has `cg_fov` (LOG); whether it has `ui_cg_fov` the log says, without it the menu is left alone.

## FOV mechanics
`games/AW/ratio/fov.rs`: the search and the 65-only rule as in COD4 (`docs/COD4.md`, FOV). Record, 80 bytes: name 0, flags 8, type 12, modified 13, now 16, waiting 32, own value 48, least 64, most 68; fits in the game (LOG).
- Campaign scripts read and move `cg_fov`; if one ends at exactly 65 the view jumps to ours. A line in `config.cfg` is removed by the game (players' reports).
- **Risk above about 80 (calculated):** we do not scale the green healing edge with the FOV (`near_scale` is 1.0 in AW, while Ghosts scales by tan(FOV / 2) / tan(32.5)), because it is not known whether its sheets follow `cg_fov`. If they do: at 95 its sheets would cover about 3,960 px of 5,120 and stand inside the picture. Fix if SEEN: the same factor on its width.
- Rejected: `cg_fovScale` (a common campaign script holds it with 1, so probably reset, and it would probably change scopes); `cg_fovNonVehAdd` (nothing known about what it does).

## Code facts
- **Layouts:** the campaign's whole menu and HUD layout is plain script data in `patch_code_post_gfx.ff` (107 files, LZ4 blocks), grid of 1280 x 720 units. Pictures and effects are plain in the level files. Record in memory: name, length `+8`, buffer `+16`.

| Script | Bytes | Places |
| --- | --- | --- |
| `upgrades.lua` | 61,966 | 12 new constants at `0x1EB2`, their count at `0xDE0` (244 to 256), 22 places use them, and the 900.0 at `0xD47D` |
| `stingerm7hud.lua` | 1,768 | `0x61A`, `0x643` |
| `advancedvideo.lua` | 39,191 | Jump at `0x41AC` |
| `pcoptions.lua` | 48,078 | Jumps at `0x1AD4`, `0x2688` |
| `cod.lua` | 81,272 | 90.0 at `0xF249` |

- **Constant in a layout:** a type byte, 3 for a number, and a 4-byte float. In `change_extra` an operand is 256 + index of the constant. `SCRIPTS`: `moved` changes a number in place; `new` and `users` add constants where a number is used for other things too.
- **Effect part:** `0x140` bytes, samples 112 bytes with sizes at `+36` and `+40`; interval `+8`, count `+12`, life `+52`, opacity of the last sample `+12` and `+68`. More: `docs/SHARED-CODE.md`. List setting: count `+64`, texts `+72`.
- **`STORED` in `ratio/hid.rs`:** encrypted samples of `.rdata` as in the EXE. The first bytes of `.rdata` are plain on disk: a sample there never changes and the mod would wait until its timeout.
- **`feed_scale` 0.79** = (480 / 640) / (256 / 480) / (850 / 478): the game draws feeds in a box of about 480 x 256 on a 640 x 480 grid stretched over the screen. Times the ratio = how much wider the buffer must be.
- **`PAINTINGS`, `side`:** the strip repeated to both edges. 40 for `stinger_hud_full`, whose grid repeats every 40 dots; another number breaks it.
- **`EARLY`:** the game reads a layout when it opens its menus, so the mod looks for the list four times a second in the first minute, before the slow search.
- **`say`, `LINE`:** worker thread only. Code on the game's threads (movies, `on_frame`) needs its own `Line`.
- `players2\config.cfg`: code page 28591, one byte per character; any other encoding can damage names. While windowed, `r_mode` is not the size in use. `vid_width` and `vid_height` can still hold an old window size. In the first run the window went from 2515 x 1415 to 5120 x 1440 and the game's own stored ratio followed.

## Build, test, log
- `games/AW/ratio/build.ps1`, then `.\build.ps1 -Game AW`. A new mod file needs a new test in the game.
- `tests/test-aw.ps1`: installer, never touches the game folder, any warning box fails it. **It rebuilds the installer: copy `bin/AW` to the game folder again afterwards.**
- `tests/aw64.sh` at 32:9, 21:9, 16:9 (fifth argument: folder with the three FOV menu scripts), `tests/movies64.sh AW` at 32:9 and 21:9 (48 checks each); its line `WRONG SHARE` means AW-1 is back, `experiments/movie-fix-tests/hid.ps1` (third argument: an older `hid.dll`, not an installer), `tests/health64.sh <hid.dll> <work folder>` (2 minutes, 18 checks on a real Direct3D 11 device with a hidden window, also passed with ReShade 6.9.1 beside it), `tests/test-fov-kept.ps1`.
- Log also: `Setting ui_cg_fov`, `Setting r_refreshRate`, `Refresh rate setting stood at`, `fades out`; script lines give the address of the entry, so a later build can go there at once.

## If the picture looks wrong
1. Log: was the ratio changed, which window size.
2. Same standing checkpoint and distant landmark at 2560 x 1440 and 5120 x 1440, all else equal, no photo mode, aiming, sprint or scripted camera. The middle 2560 columns should equal the reference. First confirm that the reference really renders at 16:9. Stretching only toward the outer edges is normal perspective, not a fault.
3. `python shared/compare_view.py reference.png wide.png` (NumPy, Pillow; writes nothing) measures relative X and Y size in several regions. It needs the same camera and uncropped frames and cannot give the absolute FOV; reject weak matches.
   - Both near 1 and extra scenery at the sides: the view is right, leave it alone. X near 2, Y near 1: a stretched 16:9 image, check aspect and scaling before FOV. Both above 1: height is lost, check the view apart from the weapon. Scene matches: isolate HUD, menu or movie. Then repeat while aiming: reticle, scope shape, clipping of weapon and hands; note display mode and whether it survives a restart.
4. Wide angle that keeps the height: `2 * atan(tan(horizontal / 2) * wide_ratio / reference_ratio)`; 90 degrees at 16:9 gives 126.87 at 32:9. First find out how the engine counts.

Reports by others: [WSGF](https://www.wsgf.org/dr/call-duty-advanced-warfare) (wider view, vertical menu cropping, stretched movies; not 5120 x 1440), [32:9 video](https://www.youtube.com/watch?v=Y1IEXR5Ccy8) (Alt+Tab workaround, HUD removed), [missing menu options at 5760 x 1080](https://steamcommunity.com/app/209650/discussions/0/521643320364865967/) (do not delete settings to reproduce it), FOV only in multiplayer ([review](https://primagames.com/featured/call-of-duty-advanced-warfare-pc-port-impressions), [player](https://steamcommunity.com/app/209650/discussions/0/1743355067114810696/)).
