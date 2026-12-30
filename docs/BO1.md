# BO1: Black Ops (2010)

Builds, hashes and what the player confirmed: `docs/TODO.md`. Evidence words: `AGENTS.md`.

## Identity
- EXE `BlackOps.exe`, Steam app 42700, build 87954, 32-bit, 8,101,944 bytes, never changed. Settings `players/config.cfg`.
- Stock SHA-256 `5F7E83FA34090B0162C70EF8689452EAEE7F2225E83DF62703E9202EE3209549`; with the old 32:9 EXE patch `1A3654C75A959D1E30881348CD68952ADEFCAE6DE258DEB1A96DD4B7E3169437`.
- Added file: `XINPUT1_3.dll`. The game imports ordinals 2, 3, 4; it is no KnownDLL, so the game folder comes first. Clashes with other tools of that name, such as x360ce. All 11 XInput functions go to the Windows copy, loaded by full path on first use.
- Log `COD-Ultrawide-BO1.log`, new at each start. `The game closed.` can be missing after a normal exit: use Steam's exit code.
- The DLL checks base address, time stamp and image size of the EXE. In anything else, multiplayer too, it only passes calls on.

## Method
Stored numbers only, no code edits.
- **Ratio:** float at `0xB613CC` (file `0x7603CC`), `39 8E E3 3F` to `39 8E 63 40`, replaced while the DLL loads, before the game's first instruction; the page is made read-only again.
- **HUD:** the 16 edge floats of the placement record at `0xC78DA0` move in by 2.5% of the height, 36 pixels at 1440. The game puts the edges exactly on the screen border and draws the compass 10 units past the right one, so without the margin it is cut off.
- **Start screen, loading movie sides:** below. **FOV:** in the DLL. **Borderless:** the EXE has no `r_noborder`, its window style `0x10C80000` has a title bar, so `shared/borderless.h` takes the frame off.
- SEEN at 5120 x 1440: full campaign finished 2026-12-25 with ratio and HUD margin (sessions of 4 h 34, 4 h 6, 2 h 8 min, exit code 0), whole HUD fine, off-center pop-up text fixed. The settings file of the first run had `r_fullscreen "0"`, `r_aspectRatio "auto"`, `r_mode "5120x1440"`. "Press Any Key" in 16:9 with black sides 2026-12-29.
- Upgrading from the old EXE patcher (Git `fe193b0`, ratio only: compass and skip prompt slightly cut off): **Install mod** recognizes the edit, puts the original bytes back, checks the full hash, then adds the DLL. It needs no `.bak` and leaves one in place.

## Never
- **Never edit code in `BlackOps.exe`.** A HUD margin as an EXE edit made the game close itself at the player's death, exit code `0x8000DEAD`: copy protection. Loading a save, as after a death, runs a check that covers the changed code. With the mod file the player died in the same place and the game kept running. If that code ever appears, stop; do not work around it.
- Never release the HUD patch in `tests/test-bo1.ps1` (`Set-OldPatch -Hud`): it rebuilds that edit only to test that the installer undoes it. `EditedAt`, `EditedStock` in `BO1-Ultrawide.cs` (code in `ScrPlace_SetupViewport`, `0x4B8880`) are only for putting such a file back. Same for `experiments/BO1-HUD-test`: never release or install it.
- Never replace every match of the ratio.
- Do not work on the black characters in the "Victor Charlie" tunnels: an old game bug (Steam reports from 2013, same without ReShade), and the player does not want it.

## Open issues
Reported 2026-12-26/27 at 5120 x 1440. Screenshots: Steam folder of app 42700.

| Id | Symptom | State | Confirms it |
| --- | --- | --- | --- |
| BO1-2 | A couple of movies have blinding white sides | Fix in 0.8.1, TESTED, not SEEN | The loading movies of "WMD" part two, "Payback", "Rebirth" have black sides. Log: `Loading movie: the sides had color FFFFFF, now black.` |
| BO1-1 | **Closed**, SEEN 2026-12-29 (mod 1.3). "Press Any Key" stretched, picture `20261226144823` | Below | If it returns: "Start screen" lines in the log |

- **FOV slider** not SEEN: set one, start a mission; it should still be wider after the next mission starts (a script seems to reset it at level start).
- **Mission movies stretched (CODE, never reported):** nine `mid_` movies are drawn over the full width. Nothing built. First the player looks at one, such as `mid_flashpoint_1` in "Executive Order" (hide the body).
- **Not checked:** pause menu, exclusive fullscreen, controller, Steam overlay, borderless.
- **Other players' copies (GUESS):** the EXE is a Steam CEG build, which can differ per account; all testing used one player's copy; then the hash check would say "unknown version". If reported, compare their EXE before touching the check.
- **Prompts:** see below, Hue City.

## Movies
- **Loading movies** (between missions) follow the ratio the mod sets: right shape.
- **White sides, cause (CODE):** while a level loads the game clears the screen with its setting `cg_defaultFadeScreenColor` and draws the 16:9 movie on top. The scripts of `wmd_sr71`, `wmd`, `pow` set that color to white and leave it, so the next loading movie (`wmd_load`, `pow_load`, `rebirth_load`) has white sides. The player did not remember which missions. An earlier lead, a white layer behind `mid_flashpoint_1`, was wrong. **Fix:** `darken_sides` in `xinput1_3.c` holds a color other than black near black until the next level runs, then puts it back, because the game uses it for its own fades.
- **Mission movies:** `mid_cuba_1`, `mid_cuba_3`, `mid_vorkuta_2`, `mid_vorkuta_3`, `mid_flashpoint_1`, `mid_flashpoint_2`, `mid_hue_city_2`, `mid_river_1`, `mid_rebirth_2`, and the `int_` ones of the interrogations; leave `int_screens` alone. A HUD element of 640 x 480 with material `cinematic`, in a list at `0x1A565A8`: 1024 entries of `0x84` bytes, x `+0x00`, width `+0x54`. Right at 32:9: x 160, width 320. Fades use the same rectangle: check the material. A fix also needs black sides, because the level is still drawn behind the movie.

## "Press Any Key" screen
Menu `main_lockout` in `frontend.ff`, a newer copy with the same layout in `patch.ff`: logo, legal line, fog, text; its own picture fills the screen. The mod makes the menu black with its picture in 16:9; the moving fog is gone.
- **Why three tries:** 1.1 compared the fog's position, but a motion formula rewrites x every frame (`0x8469A0`): now the unmoved copy at `+0x1C` is compared and the formula removed. 1.2 ran only when the game calls `XInputGetState` (`0x434C30`), which without a controller comes too early and then much later: 1.3 checks on its own thread every 50 ms, logs every item, and after 6 s searches memory if the menu is not in the usual list.

## Prompts and text placement
At 5120 x 1440 1 unit = 3 px. The virtual width is 1706.67 units at 32:9 (center 853.33), 853.33 at 16:9.

| `horzAlign` | Starts at (32:9) | Note |
| --- | --- | --- |
| subleft (0), and probably unset | 1600 px, left edge of the centered 4:3 box | x = 320 is the true center |
| left (1) | 0 px | A guessed x drifts 426.67 units (1280 px) further left than at 16:9 |
| center (2), center_safearea (7), user_center (9) | True center | |
| right (3), user_right (10) | 5120 px | |

- Code: `0x5CD7B0`, `0x4B8880`. Script text width (`0x779060`, `0x7795A0`): the key name is expanded first, then measured, half of it subtracted for center, rounded to whole pixels, divided by the pixel shape at `0x2EE7534` (height x ratio / width in full screen with `r_aspectRatio "auto"`: 1.0 with the mod, so centering is right; 0.5 without).
- **Off-center by the files (CODE, never reported as wrong), Hue City only,** alignX and horzAlign left. Error = x + width / 2 - center, in units. Widths: `smallFont`, key "F"; other fonts change them by about 10 at most, a longer key name moves the middle right by half the added width:

| Script : line | String | x, y | Error 32:9 / 16:9 |
| --- | --- | --- | --- |
| `hue_city_event2.gsc:1126` `aagun_fall` | HUE_CITY_C4_PLANT | 300, 200 | -486 / -59 |
| `hue_city_event3.gsc:1356` `get_to_boat_display` | HUE_CITY_GET_TO_BOAT | 312, 30 | -483 / -56 |
| `hue_city_event3.gsc:1358` | countdown number | 356, 55 | -483 / -57 |
| `_chopper_support.gsc:722`, `:735` | HUE_CITY_TARGET_TOO_CLOSE, ..._IS_FRIENDLY | 305, 265 | -508 / -82, -505 / -79 |
| `_chopper_support.gsc:668` | HUE_CITY_TARGET_TOO_CLOSE | 0, 25 | -813 / -387 |

- The analysis read files only and expected no change from the mod. The text the player saw fixed had sat a bit right of center (old EXE patch), so probably none of these, which sit left. Places to look, not known faults.
- Drawn by the engine, group centered but the text left of center because of an icon at its right: mantle hint (`0x77D640`) 20 units, possibly mount; interaction hint with an icon on the same line (`0x77C8F0`) half the icon width. Weapon pickup is centered.
- Fine by the files: all Cuba hints, "LEFT MOUSE skip" of the loading movies (`ui/pregame.menu`), hit marker, shared menu text in `code_post_gfx.ff`. Off by design: mission title lower left, game messages top left (6, 10; "Checkpoint Reached" probably), "sit down" and "Hold SPACE to skip" right and bottom, credits, vehicle icons and buttons, WMD base timer, rts zoom arrow, exit-computer prompt (left, top). `hud_grenadeicon` and `hud_grenadepointer` would be 25 units right, but need `ui_grenade_death "1"`, scripts only set "0". Other off-center prompts in the scripts are commented out or never called (`khe_sanh_event2`, `creek_1_start`, `rebirth_steiners_office`, `wmd_util`, `wmd_sr71_util`, `wmd_rts:6678`, `flamer_util:1598`, `hue_city:1042`). The live prompts of `khe_sanh_event2` and `creek_1_start` use `screen_message_create`. Not checked: 3D waypoint text, friendly names, anything visible only at run time, `terminal.ff` (the extractor got no scripts out of it).

## Pictures over the whole screen
Checked 2026-12-29 (all campaign scripts, menus, pictures, the scope function): no hard line at 16:9, nothing built. The player reported none in the full playthrough, but there is no screenshot of a mission.
- Fades, low health, blood, static, "no signal": `horzAlign "fullscreen"`, reach both edges, twice as wide. Scopes: round, filled to the real edges (`0x774B60`, `0x773B80`). Guided missile and gunship crosshair (`tow_overlay` in Khe Sanh and the underwater base, `ac130_overlay_105mm` in Hue City; centered on purpose): sides transparent. Loading screens: 16:9 in the middle. Binoculars, masks, SR-71 helmet, frost, infrared: screen effects, twice as wide (GUESS).

## FOV
The mod points three pointers of the game at copies of its own and never changes the real settings, so scripts, `config.cfg` and saves keep the game's numbers. (Changing the real number would make `vorkuta`'s motorcycle flicker, CODE.)

| Pointer | Setting | Our copy |
| --- | --- | --- |
| `0x2FF6888` | `cg_fov` (1 to 160, used by the camera) | The script's number, widened |
| `0x2FF669C` | `cg_fov_default` (65 to 80, the game's own slider, kept in `config.cfg`) | The chosen FOV |
| `0x2FF6784` | `cg_fovCompMax` (85) | Chosen FOV + 20: the gun shift divides by the difference (`0x797BE0`), 85 - 85 would be zero by zero |

- **Widening:** up to 45 the script's number, 45 to 65 evenly up to ours, from 65 the larger of both: no jump in slow moves.
- Zombies is the same EXE with the same `config.cfg`: ratio and HUD fix work there too (CODE), the FOV does not. `config.cfg` cannot give more than 80: a larger number is clamped or refused. Each level start registers the settings again and puts the pointers back, so `follow_fov` sets them every 8 ms. The game's own slider is probably undone by `reset_clientdvars` at each level start (GUESS). It is in the menu `options_graphics` (`code_post_gfx.ff`, `patch.ff`), probably shown. `ui_allowFov` is never read by the EXE.
- Only in a campaign level: not with `zombiemode` (`0x243FDD4`) or `zombietron` (`0x247FDE8`), no map name, or one ending in `frontend`.
- Setting record, `0x70` bytes: name 0, flags `0xC`, type `0x10`, now `0x18`, copy for the file `0x28`, default `0x38`, least `0x58`, most `0x5C`. List `0x261CBE8`, count `0x261CBD4`.
- Rejected: `cg_fovScale` (scopes, turrets, mouse). Mounted guns keep 55, aiming the weapon's zoom, mouse speed unchanged. Watch: arms at 105, edges of scripted scenes, uneven speed effects.
- Log: `FOV set to ... in a campaign level.`

## Code facts
- **Placement records:** `HUD` `0xC78DA0`, `FULL` `0xC78E18` (full-screen drawing, never changed), 30 floats: 4, 5 units per pixel; 6 to 13 edges in units, 20 to 27 edges in pixels, each left, top, right, bottom, twice; 16, 17 picture size; 18, 19 never filled. Compass, ammo, menus, waypoint arrows, script text use `HUD`; version text, console, FPS text, sign-in lines use others and stay at the edge.
- **`0x481F70`** fills the record at startup, level load and display change, from renderer flag `0x2B10C98`, size `0x2EE7514`, `0x2EE7518`, ratio `0x2EE752C`, pixel shape `0x2EE7530`. `test/standin.c` calls it.
- **When the mod runs:** the game calls `XInputGetState` once a frame only while its window is in front and a controller answers; else it counts down long between calls. Nothing may depend on it: `watch` runs every 8 ms. After a level load one frame can show the old place.
- **Guard:** nothing is written unless the renderer runs, `0xC78E18` fits the screen size and every field that is not an edge is equal in both records (the game swaps other records in while drawing). Edges are corrected whatever they hold, so a write across a resolution change is put right on the next call. Nothing moved after 10 s: the log lists both records.
- **Precision:** Direct3D 9 sets floating point to 24 bits. Test HUD arithmetic in that mode, as `standin.c` does.
- **`MENUS` `0xC84B8C`:** loaded menus, 850 places of 400 bytes, item list at `+0x188`. `Window` is what the window painter `0x840CE0` reads; `home` is the place from the file, `rect` is rewritten each frame when the item has a `motion` formula.
- **`fix_start_menu`** runs on our thread while the game draws, so every single write must leave something drawable: shift the list from the back, clear `menu->picture` last, swap the formula for an empty one (`no_motion`), never 0, because the game reads that address again after checking it. The game can move the item once more: `rect[0]` is checked on later passes.
- **`ratio/forward.h`:** every wrapper needs the real argument list, else the stack breaks when Windows has no copy of the DLL. **`xinput1_3.def`:** numbers must match the Windows file; number 1 is Windows' own `DllMain`, `Unused1` fills it.
- **`r_aspectRatio`:** Auto picks 16:9 when the derived height for a width of 16 is below 10; Wide 16:9 goes there directly; both load at file `0x2B5D95`. Standard and Wide 16:10 have own values.

## Build, test, log
- `games/BO1/ratio/build.ps1` (DLL, MSYS2 `mingw64` GCC; repeat builds are identical), then `.\build.ps1 -Game BO1`. A changed DLL needs a new test in the game.
- `tests/test-bo1.ps1 -OriginalFile <stock> [-UseRelease]`: 51 installer checks. `games/BO1/test/test-mod.ps1 -Stock <stock>`: 39 checks of the DLL in the main case, 5 more in three others, in a stand-in with the game's real HUD function (GCC, Python). `games/BO1/test/test-sides.ps1`: 14 checks with the game's own clear function. `experiments/movie-fix-tests/lock.sh <work folder>`: start screen with both files' menu data. The `.ps1` tests run in PowerShell 5.1 and show no window.
- Log: ratio set, HUD edges moved and moved again after each reset, "watch" or "frame" for what triggered it, "Start screen" lines, "Loading movie" line.
