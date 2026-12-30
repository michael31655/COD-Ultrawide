# IW: Infinite Warfare (2016)

Builds, hashes and what the player confirmed: `docs/TODO.md`. Evidence words: `AGENTS.md`.

## Identity
- EXE `iw7_ship.exe`, Steam app 292730, build 2715288, x64, 48,612,264 bytes, SHA-256 `A883EE28EE9F552C63D8ED1E352F60501B2E256D8857CA178C6DD3AAE622723B`. Encrypted on disk, Arxan anti-tamper ([PCGamingWiki](https://www.pcgamingwiki.com/wiki/Call_of_Duty:_Infinite_Warfare)). Campaign, multiplayer and Zombies share it.
- Added file: `dsound.dll` (two functions imported by number; all 12 pass on with the Windows numbers). `hid.dll` is not imported, `dxgi.dll` stays free for ReShade. The mod checks EXE name, base address, time stamp and image size.
- Log `COD-Ultrawide-IW.log`, new at each start; says 1.1, because the mod file is the released one.
- Addresses are offsets from the start of the EXE in memory.

## Method
The game runs at 32:9 by itself; 3D picture and menus are right. Part of the mission HUD is twice as wide, and the mod corrects only that. No borderless box and no FOV slider: the game has both ("FOV Scale").
- **Cause:** the game gives 640 units three quarters of the screen width, right only at 16:9. Of its four screen layouts, 0 and 1 (`0x0525B1A0`, `0x0525B210`) had scale 6 x 3, 2 and 3 (`0x0525B280`, `0x0525B2F0`) 3 x 3.
- **Fix:** five numbers of a right layout (places 0, 4, 12, 20, 26) go into layouts 0 and 1, each only if it holds exactly what the game's formula gives. Nothing at 16:9. No code, no stored value. It looks about once a millisecond; if the game overwrites the layouts 20 times a second or more, all the time (one core busy).
- **SEEN** 2026-12-26 at 5120 x 1440, ReShade beside it: without the mod marker, distance text and crosshair twice as wide (arms 29 px long, 75.5 from the middle, against 15 and 37.5); with it "the hud is fixed", and 1.1 "boots and looks normal". LOG: 4 corrections in the first 20 s, then never again in 10 s of constant reading, so no flicker expected. The fix was never measured in a picture.
- No hot keys: the player does not want them (F9 switched test builds).

## Never
- **Never change the stored 16:9 at `0x014B7478`** (right in AW, wrong here) or `0x01607F10` (a maths table). Build 1 did: main menu twice as large, upper half off the screen. Likely (GUESS): the menu compares the screen with it to choose between width (2.67) and height (1.33). It does not control the HUD layouts either: their numbers were the same with build 1. The menus probably do not use layouts 0 and 1, because they were right while those were stretched.
- Leave the number at `0x0525B35C` alone: changes between 0 and 3 several times a frame, probably selects a layout.
- Never work around the anti-tamper. If the game rejects the DLL or closes itself, stop. (No reaction in two runs of build 1, both under three minutes, and one of build 3, about a minute and a half; 1.1 only "boots and looks normal". No long session is known.)
- **Ban risk of any mod:** [Activision's policy](https://support.activision.com/call-of-duty--infinite-warfare/articles/call-of-duty-infinite-warfare-security-enforcement-policy) bans software that changes game data on disk or in memory (permanent online suspension, account wipe); it does not say whether the campaign is exempt. The mod would also load in multiplayer and Zombies: remove it before playing them.
- Do not use `story_in_memory` for movies here as it is: every movie has 50 or more sound tracks.

## Open issues
- **IW-1:** unknown whether movies are stretched at 32:9. No fix built on purpose: 21:9 players say the opening movie already has black sides and later ones stretch ([2016 report](https://steamcommunity.com/app/292730/discussions/0/276237094313014839/)), and a blind fix would make a right movie half as wide. Live scenes were right in that report. Movies and the mission map are the likeliest places for more problems. **Player looks at, with the mod:** `europa_load` (long movie before the first mission), `campaignmenu` (campaign menu background), the first movie between two missions: stretched, or 16:9 with black sides?
- **Not checked:** full playthrough, menus with the mod, hints, subtitles, mission map ([WSGF](https://www.wsgf.org/dr/call-duty-infinite-warfare): some of its information cannot be read), gun and hands (no separate stretched view found in the game's numbers, never measured in a picture), other sizes.
- **Dark visor frame** `visor_opaque_l`, `_r`, `_border` and `overlay_low_health`, `vfx_ui_player_pain_overlay`: solid up to their edges, would show a hard line or box if drawn 16:9 (GUESS, watch for it; none in the one screenshot with damage). The `.ff` files are plain LZ4 in "IWC" blocks, not encrypted; `visor_opaque_l`, `_r` (128 x 1024) and `_border` (1024 x 1024) are in `common_sp.ff`, no script names them.
- **Something looks wrong:** compare with **Remove mod**. A menu wrong only with the mod: correct the layouts only in missions. Marker or crosshair flickers and the log says `The game overwrites its layouts`: the correction must run at a fixed point in the frame, as in `docs/BO1.md`.
- **Two curved white helmet lines** stand at about 1336 to 1400 and 3720 to 3785 px (y about 205 to 1245), where a 16:9 picture ends. Whole shapes with own hooked ends, not cut off (SEEN in three screenshots): left alone. The mod corrects whole layouts: everything in theirs would move too (probably compass and ammo). Ask the player first whether they bother them. Moving only them is a new method: find how the running game stores single HUD parts (needs a recording test, with anti-tamper), recognize the lines, write positions on every redraw. The gauge `hud_sp_meter_frame` (probably oxygen or temperature) has almost the same bend; if it sits along the lines, they should not move away from it.

## Pictures and 3D view
- No hard line at 16:9 found (2026-12-29; four Steam screenshots, 257 campaign scripts from a public dump, HUD pictures in `common_sp.ff`; the HUD's own menu scripts were not found, so anything not in a screenshot is a GUESS). Compass, ammo, equipment, helmet lines: right shape in the middle 16:9 part; their panels (`hud_sp_frame_...`) fade out on every side. Static and frost (`overlay_static`, `vfx_ui_player_freeze_overlay_02`; Mars base, start of Europa, end of the shipyard mission) fill the screen (GUESS, from the scripts).
- **The world is not stretched,** though the player felt it. Measured in a screenshot, pixels: across about 1346 (1325 to 1380), down about 1289 (1140 to 1400), camera numbers 1294 both; stretched would be 2589 across. Limits: across assumes that the 13 floor bars are square to the corridor, down that the 10 wall holes are round. Camera at `0x09AED730`: 126.4 degrees wide, 58.2 high, ratio 3.5556. The cause of the feeling: any flat picture this wide stretches things toward the sides, about 1.4 times halfway, 2.2 at the edge; a lower Field of View helps a little.

## Movies
Same Bink 2 library and calls as Ghosts and AW (`docs/CUTSCENES.md`); `dsound.dll` can hold the fix.
- **Likely to fix:** 1920 x 1080 without transparency, `_cutscene_` or `_maptrans_` in the name (such as `mars_maptrans_cutscene_crash_site`, `pearl_maptrans_cutscene_admiral_office`, `sc_prisoner_cutscene_new_plan`), and `europa_load` if it stretches. With transparency, over the picture, need their own look: `_hud_`, `_pip_`, `sc_moon_cutscene_take_charge`, `sc_titan_cutscene_omar_convo`, `sc_rogue_maptrans_cutscene_rescued`.
- **Import slots:** BinkOpen `0xB2B3A38`, BinkClose `0xB2B3A20`, BinkGetFrameBuffersInfo `0xB2B3A40`, BinkRegisterFrameBuffers `0xB2B3A48`, BinkDoFrame `0xB2B3A50`, BinkGoto `0xB2B3A70`. Buffers: three frames of four planes of 16 bytes, pointer first: in `shared/movies.rs` `FRAMES` 3, `PLANES` 4, the `Plane` of AW. Files start with `KB2j`.

## FOV
The campaign has its own setting: Options, Video, Advanced Video, "FOV Scale" (`com_fovUserScale`, 0.8 to 1.5, shown as 64 to 120, own value 80). LOG: the campaign picture follows it (126.4 degrees = 1.125, shown as 90, set on the player's PC). Menu number = `cg_fov` x 80 / 65: 117 there is 95 in the other games, 120 is 97.5, 105 is not possible. "Set optimal video" puts it back to 80. Saved in `players2\config_mp.cfg` (the only settings file, names as hashes), probably one value for all modes. Our fix uses no FOV; SEEN only with 90 set. Name hash: start `0xDEADDEAD`, for each lower-case letter multiply by `0x1000193`, then XOR the letter, 32 bits, written signed; `com_fovUserScale` = `-1170286343`.

## Code facts
- **`LAYOUTS`,** 28 numbers (112 bytes) each: 0, 1 scale across and down; 4, 5 one divided by those; 8, 9 screen size; 12, 20 width in HUD units; 26 left edge of the 640-unit area in pixels. `plan` changes 0, 4, 12, 20, 26.
- Code reads `0x014B7478` at `0x006CBA1F`, `0x006CBB7B`, `0x009E4163` (right behind two functions [iw7-mod](https://github.com/auroramod/iw7-mod) names as screen placement), `0x00DD53A1`, `0x00DD55A5`; what they do is unknown. No 21:9 value exists: no limit there.
- **`VIDCONFIG` `0x08B9D7A8`:** renderer sizes and ratios (`0x08B9D7C4` = 3.555556), only logged. Windows scaling does not get in the way.
- **`Logged`** in `IW-Ultrawide.cs` is always 32:9 and only logged, so every install is the exact file that was tested.
- **Export numbers:** `forward!` in `mod/dsound.rs`, `$names` in `mod/build.ps1` and the Windows file must have the same order.

## Build and test
- `games/IW/mod/build.ps1` (Rust), then `.\build.ps1 -Game IW`.
- `games/IW/test/run.ps1 -Stock <original EXE>`: six cases in a stand-in, no game code runs, one overwrites its layouts every frame. `test/installer.ps1 -Stock <original EXE>`: 33 checks on copies, the game closed. **Not both at once:** the stand-in has the game's process name.
- `games/IW/archive` (player's PC only): builds 1 to 3, screenshots, measuring scripts.
