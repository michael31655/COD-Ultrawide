# COD4: Call of Duty 4 Modern Warfare (2007)

Builds, hashes and what the player confirmed: `docs/TODO.md`. Evidence words: `AGENTS.md`.

## Identity
- EXE `iw3sp.exe`, Steam app 7940, build 2737681, 3,035,136 bytes, 32-bit. Its code is encrypted on disk. `iw3mp.exe` has the same engine and is not protected: read engine rules there.
- Stock SHA-256 `7AEC4E2E3FA9ED188809D09FC08149C9024F6208E2F296149FFD0FC90757A2ED`, 32:9 ratio edit alone `5A640E6FA29CAE513941937ABA3BFEA00DD5E872C20335FAF112AD69D6232F2D`, ratio and memory mark together (what the patcher writes) `FE6189F88B50B67778C8DB5164962660ECC74E2DFB5636BF0F718D4DF7325005`.
- Files we change: `iw3sp.exe` (backup `iw3sp.exe.bak`, keep an older `iw3sp.exe.ultrawide.bak`) and an added `ddraw.dll`. Log `COD-Ultrawide-COD4.log`.
- `iw3mp.exe` would load `ddraw.dll` too. It does nothing there, but restore before playing online.

## Method
- **EXE:** ratio at file `0x2C7E14` in `.rdata`, `39 8E E3 3F` to `39 8E 63 40`; and the "large address aware" mark in the header, byte `0x10E` from `03` to `23`, so the game may use 4 GB instead of 2. Steam's wrapper accepts both.
- **`ddraw.dll`:** movies (`shared/movies.h`), F12 (`shared/memory.h`), menu smoke (`smoke.h`), hard lines (`frames.h`), FOV (`fov.h`), borderless. It changes stored numbers, no game code. It never sets the ratio: that is in the EXE, unlike WaW, so its own ratio field is 0.
- SEEN at 5120 x 1440 in short tests: picture right, intro movies and the cutscenes met so far in 16:9 with black sides, missions load, menu smoke, FOV. The player does not recall HUD problems and will check in a full playthrough, planned towards the end of all testing: do not wait for it. (They finished it at 16:9 without the mod the day before the project began; does not count.)

## Never
- **Never release patcher 1.2.** It reserved 64 MB instead of 10 for an F12 fix that never applied and made the 2 GB shortage worse (COD4-1).
- Do not look for the work memory's size near its address: 1.2 searched within 256 bytes, it stands far away.
- Do not add smoke layers of the old size: finer look, but needs new objects in the game's lists.
- Do not put a border on the Javelin frame's own item: with a border the picture moves by the size, so it cannot carry both bars.

## Open issues
Player's screenshots: Steam folder of app 7940. An item leaves only when the player has seen the fix.

| Id | Symptom | Cause and fix | Confirms it |
| --- | --- | --- | --- |
| COD4-2 | F12 inside a mission stops the game: `Hunk_AllocateTempMemory: failed on 22118416 bytes` | Below. TESTED with the multiplayer EXE's code, not SEEN. The released build still crashes | F12 once after a checkpoint in Crew Expendable; "Work memory" log lines |
| COD4-4 | Hard lines where 16:9 ends: gas mask, Javelin sight, dark layer behind options (CODE, never reported by the player) | Below. TESTED, not SEEN | Crew Expendable: mask edge. Aim the Javelin once: dark sides, locks and icons in place. Options screen |
| COD4-1 | **Closed**, SEEN 2026-12-29 ("cod 4 works now"). Crash at mission load: `Create2DTexture( sas_ct_bodies_sp_col, 2048, 1024, 0, 827611204 ) failed: 8007000e = Ran out of memory` | Very likely, not proven: 2 GB address space shared with textures at 5120 x 1440 and 4x antialiasing. `iw3sp.exe` and `CoDWaW.exe` lack the mark that `iw4sp.exe`, `iw5sp.exe`, `BlackOps.exe`, `t6sp.exe` have. Not only 1.2: 1.1 ended with `c0000005` at `0x18E9A4` seconds after an autosave. It came and went: with 1.2 one mission loaded and the next start, minutes later, failed. The mark fixed it: 4095 MB, 2,059 MB free after `killhouse`. TESTED: a stand-in reserved 59 blocks of 32 MB without it, 123 with it | |
| COD4-3 | **Closed**, SEEN 2026-12-29. Black element moving left across the main menu, a faint seam moving right | Below, menu smoke | |

Not checked: later movies, HUD and menus in a full playthrough, the start of the AC-130 mission with another FOV.

## Movies
Kinds and method: `docs/CUTSCENES.md`. 1280 x 720. Launch: `IW_logo`, `atvi`, `cod_intro`. One loading movie per mission, 21 from `killhouse_load`, `cargoship_load` to `jeepride_load`, `airplane_load`. To check: 19 named `_fade` (1 to 5 s, at mission start), `zakhaev_escape` in `launchfacility_b`. Leave alone: `asad_speech_180`, `Killhouse_monitor1`. Live scenes whose scripts lock the view: `cargoship`, `coup`, `hunted`, `scoutsniper`, `sniperescape`, `village_assault`, `ambush`, `icbm`, `jeepride`, `airplane` (where to look, not how long).

## F12 in a mission
F12 is the game's own screenshot key. The crash is the game's own fault, not ours, but the player wants it fixed. A picture needs width x height x 3 + 16 bytes in one piece: 22,118,416 at 5120 x 1440. The work memory is 10 MB.
- **Engine start code** (CODE, `iw3mp.exe` `0x55E060`): stores the size, reserves it with `VirtualAlloc`, stores the address, passes the size to `VirtualFree` with `MEM_DECOMMIT`. `iw3sp.exe` shows the same 10 MB reserve in our log.
- **`shared/memory.h`:** (1) at that reserve take 64 MB instead, 32 MB if only 2 GB are allowed; address space only, RAM is used while a picture is made. (2) Every place in the game's data that holds 10 MB then gets its own slightly different larger number. (3) The size passed to `VirtualFree` tells which place is right; it stays, the others get 10 MB back. (4) Not found: everything stays at 10 MB and F12 crashes as before.
- `watch_alloc` must run in `DllMain`: the game reserves early.

## Menu smoke
`zone/english/ui.ff`, unprotected. `animbg_fogscroll` drifts left, `animbg_fogscrollthin` right. Each layer is 1708 units wide and slides by 854 (the picture holds the smoke twice), so it always covers 854, a 16:9 screen; 32:9 needs 1706.7. Fix: 14 layers (two in each of seven menus) become 3416 x 960, slide 1708 and take twice as long: same speed, smoke twice as large and softer. Found by their numbers in memory, searched again when a menu is loaded anew. Left: the 16:9 painting in the middle has a faint hard edge, because it is 16:9.

## Hard lines beside the middle
Parts in `zone/english/common.ff` and `ui.ff`. `frames.h` runs inside the smoke's memory search, no second one.

| Part | Where | Was | Now |
| --- | --- | --- | --- |
| Gas mask `FacemaskOverlayBG` (soft black edge) | `cargoship` (Crew Expendable), `airplane` (Mile High Club) | 854 x 480, align center | Align 4/4, 640 x 480: whole screen, as the engine's own night vision edge. This one part is stretched |
| Javelin frame `WeaponJavelinBG` in menu `weaponjavelinhud` | `bog_a`, `launchfacility_a`, `launchfacility_b`, `village_assault`, `village_defend` | 854 x 480 | Frame and content stay; two dark panels in its edge color carry it on |
| Dark layer | Options (0.75), pop-ups (0.275) | 880 or 2000 wide | 1000 wider on both sides |

- **Javelin panels:** the menu's window gets border kind 3, two upright bars. A menu with a border moves its parts by the border's size: window x -1427, bars 1000, each part's own x +427, sum unchanged for all 13 parts (lamps, locks, targets, text). Rule read in `iw3mp.exe` (`0x545C70` window paint, `0x5532C0` item placer, called every frame) and the same in `iw5sp.exe` (`0x1402B2270`); not read in `iw3sp.exe`. Other places in `iw3mp.exe`: scope fill to the screen edges `0x42E730`, night vision picture `0x42E8D0`, border bars `0x53D1F0`, item placer also `0x5533A0`, settings created at `0x5667F0` to `0x5669EB` and used at `0x565C80`, view blend while aiming `0x44D180`.
- **Already fine (CODE):** blood edge, fades, white flashes, night vision, AC-130 grain, the hole in the airplane cover the whole screen (stretched, no line). Sniper scopes are round, the engine fills all four sides with black. AC-130 crosshairs, jeep ride smoke, red glow at the compass: no line at 16:9.

## FOV
`fov.h`, own thread, only when an FOV is set. SEEN to work.
- The setting is made at run time by encrypted code. The mod checks the name `cg_fov` at `0x688530` and its description at `0x68850C`, then searches the unstored part of `.data` once a second for the one record that points to both. Record, `0x4C` bytes: name 0, text 4, flags 8, type `0xA` (1 = number), modified `0xB`, now `0xC`, waiting `0x1C`, own value `0x2C`, least `0x3C`, most `0x40`, check `0x44`, next `0x48` (read in `iw3mp.exe`). Anything unexpected: unchanged, numbers in the log.
- Every 5 ms **only exactly 65 is replaced**; other values belong to scripts. The value written is 95.002, not 95: the mark survives in saves, so an old save follows a new choice; a marked value must stand still for 1 s first.
- **Not in `config.cfg`:** the game does not keep the line and scripts set 65.
- **Watch for (CODE):** the AC-130 mission starts at our number instead of 65 until the first weapon switch (`_ac130.gsc` sets 55, 25, 10). `jeepride` and the end of `coup` move the view; after a move back to 65 it jumps to ours.
- After removal a save can keep the wide view until the next mission; to undo it first install 65, load, reach a checkpoint, remove (not tried in the game).
- Aiming blends from `cg_fov` to the weapon's own zoom, so the step gets bigger; mounted guns use a fixed 55 (CODE in `iw3mp.exe`, GUESS for the campaign).

## Code facts
- `first` and `last` in `ddraw.c`: encrypted code bytes as stored at `0x401000` and `0x65C000`. Both must have changed before anything is written, because Steam's startup makes its own checks first. It waits up to two minutes.
- `SLOT_...`: places in the import table (`SLOT_ALLOC` is `VirtualAlloc`, `SLOT_FREE` `VirtualFree`, the others Bink). `VARS`: the part of `.data` not stored in the EXE.
- `forward.h`: each stub jumps to Windows with the caller's stack untouched, so no argument lists. The numbers in `STUB` must follow the order of `names`.
- `IsRatioTable` in `COD4-Ultrawide.cs`: a table of closely spaced ratios can hold 4:3, 16:10 and 16:9 without controlling the picture; refused even when it is the only match.
- Other EXE sizes: `shared/Scanner.cs`, see `docs/SHARED-CODE.md`.

## Build, test, log
- `games/COD4/movies/build.ps1`, then `.\build.ps1 -Game COD4`.
- `tests/test-screenshot.ps1 [-Game <iw3mp.exe>]`: runs the engine's own start and screenshot code from the installed `iw3mp.exe` in a stand-in. Without the fix the exact error above; with it 1920 x 1080, 5120 x 1440 and 7680 x 2160 are saved. Also `tests/memory.c`, 13 cases. The campaign EXE is not part of it.
- `tests/test-smoke.py`: layers from the installed game, real code, every quarter second of 400 s: no gap, no jump, old speed, 140 numbers changed and nothing else.
- `tests/test-frames.py [game] [ddraw.dll] [--borderless]`: parts from the installed game, works out where the engine draws each; second argument loads the finished DLL in a stand-in.
- Real EXE: `tests/test-steam.ps1 -Game COD4 -OriginalFile <stock>`, `tests/test-backup.ps1 -Game COD4 -OriginalFile <stock> -Preview`. Without it: `tests/test-scanner.ps1 -COD4 -Menu`. Add `-UseRelease` for the file in `games/COD4`. The original is the verified `iw3sp.exe.bak` in the game folder. Last, 2026-12-29: 24 real-file checks (build 0.5.1), 19 backup checks (FOV test build), 0 failed. Only the full run in `docs/SHARED-CODE.md` had no `iw3sp.exe`.

Log: `The game may use 4095 MB of address space` = the mark works. `Free: ... MB, largest piece ...` = each new low. `Work memory is now 65536 KB, size kept at ...` or `size found later at ...` = F12 fix on; `Work memory stays at 10 MB: ...` = off, with the reason; `Large piece of work memory: ...` comes with each screenshot (first 10). `Movie ...` per movie. `Menu smoke: 14 layers now cover the screen`. `Gas mask: the edge now follows the whole screen`. `Javelin sight: 13 parts kept in place, the frame goes on to both sides`. `Menu shades: ... more now cover the screen`. `Field of view: setting found ...`, `not the expected structure ... Unchanged.` = FOV off. `The game got no memory: ... bytes` = address space ran out (COD4-1). `The movie library is not where it should be (...)` = movies unchanged. `Field of view x 1000: 65000, now 95002` = FOV works.
